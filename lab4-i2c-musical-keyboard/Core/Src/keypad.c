#include "keypad.h"

#include "custom_gpio.h"
#include "stm32f4xx_hal.h"

enum {
    PCA9538_ADDRESS = 0x71U << 1U,
    PCA9538_INPUT = 0x00U,
    PCA9538_OUTPUT = 0x01U,
    PCA9538_INVERSION = 0x02U,
    PCA9538_CONFIG = 0x03U,
    ROW_COUNT = 4U,
    COLUMN_COUNT = 3U,
    ROW_INTERVAL_MS = 2U,
    DEBOUNCE_MS = 30U,
    I2C_TIMEOUT_MS = 5U,
    RETRY_INTERVAL_MS = 250U,
    MULTIPLE_KEYS = 0xFFU
};

typedef enum {
    LINK_STARTING,
    LINK_ONLINE,
    LINK_OFFLINE
} LinkState;

static I2C_HandleTypeDef bus;
static LinkState link;
static uint32_t last_io_ms;
static uint8_t row;
static uint8_t scan_code;
static uint8_t candidate;
static uint32_t candidate_since_ms;
static uint8_t reported_key;
static bool wait_for_release;

static bool write_register(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&bus, PCA9538_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT,
        &value, 1U, I2C_TIMEOUT_MS) == HAL_OK;
}

bool keypad_init(void)
{
    const CustomGpioConfig i2c_pins = {
        .mode = CUSTOM_GPIO_MODE_ALTERNATE,
        .output_type = CUSTOM_GPIO_OPEN_DRAIN,
        .speed = CUSTOM_GPIO_SPEED_HIGH,
        .pull = CUSTOM_GPIO_NO_PULL,
        .alternate_function = 4U,
        .output_high = true
    };
    return custom_gpio_init(GPIOB, (uint16_t)((1U << 8U) | (1U << 9U)), &i2c_pins);
}

static bool start_bus(void)
{
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_I2C1_FORCE_RESET();
    __HAL_RCC_I2C1_RELEASE_RESET();
    bus = (I2C_HandleTypeDef){0};
    bus.Instance = I2C1;
    bus.Init.ClockSpeed = 100000U;
    bus.Init.DutyCycle = I2C_DUTYCYCLE_2;
    bus.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    bus.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    bus.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    bus.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    /* Release every row before setting the output latch and scanning. */
    return HAL_I2C_Init(&bus) == HAL_OK
        && write_register(PCA9538_CONFIG, 0xFFU)
        && write_register(PCA9538_OUTPUT, 0x00U)
        && write_register(PCA9538_INVERSION, 0x00U);
}

static bool scan_row(void)
{
    /* Only this row drives low. The other rows and all columns are inputs. */
    const uint8_t config = (uint8_t)~(1U << row);
    uint8_t pins;
    if (!write_register(PCA9538_CONFIG, config)
        || HAL_I2C_Mem_Read(&bus, PCA9538_ADDRESS, PCA9538_INPUT,
            I2C_MEMADD_SIZE_8BIT, &pins, 1U, I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }

    for (uint8_t col = 0U; col < COLUMN_COUNT; ++col) {
        if ((pins & (1U << (ROW_COUNT + col))) == 0U) {
            /* Fig. 21: P0 crosses SB1, SB5, SB9; P1 crosses SB2, SB6, SB10. */
            scan_code = scan_code == 0U
                ? (uint8_t)(1U + col * ROW_COUNT + row) : MULTIPLE_KEYS;
        }
    }
    return true;
}

static KeypadEvent filter_scan(uint8_t code, uint32_t now_ms)
{
    if (code != candidate) {
        candidate = code;
        candidate_since_ms = now_ms;
        return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
    }
    if (now_ms - candidate_since_ms >= DEBOUNCE_MS) {
        if (code == MULTIPLE_KEYS) {
            /* One scan can straddle the transition between two single keys. */
            wait_for_release = true;
        } else if (code == 0U) {
            wait_for_release = false;
            reported_key = 0U;
        } else if (!wait_for_release && code != reported_key) {
            reported_key = code;
            return (KeypadEvent){KEYPAD_EVENT_PRESSED, code};
        }
    }
    return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
}

KeypadEvent keypad_update(uint32_t now_ms)
{
    if (link != LINK_ONLINE) {
        if (link == LINK_OFFLINE && now_ms - last_io_ms < RETRY_INTERVAL_MS) {
            return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
        }
        last_io_ms = now_ms;
        if (start_bus()) {
            row = 0U;
            scan_code = 0U;
            candidate = MULTIPLE_KEYS;
            reported_key = 0U;
            wait_for_release = link == LINK_OFFLINE;
            link = LINK_ONLINE;
            return (KeypadEvent){KEYPAD_EVENT_ONLINE, 0U};
        }
        if (link == LINK_STARTING) {
            link = LINK_OFFLINE;
            return (KeypadEvent){KEYPAD_EVENT_OFFLINE, 0U};
        }
        return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
    }

    if (now_ms - last_io_ms < ROW_INTERVAL_MS) {
        return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
    }
    last_io_ms = now_ms;
    if (!scan_row()) {
        link = LINK_OFFLINE;
        return (KeypadEvent){KEYPAD_EVENT_OFFLINE, 0U};
    }
    if (++row < ROW_COUNT) {
        return (KeypadEvent){KEYPAD_EVENT_NONE, 0U};
    }

    const KeypadEvent event = filter_scan(scan_code, HAL_GetTick());
    row = 0U;
    scan_code = 0U;
    return event;
}
