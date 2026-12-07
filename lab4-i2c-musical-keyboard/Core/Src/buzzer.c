#include "buzzer.h"

#include "custom_gpio.h"
#include "stm32f4xx_hal.h"

static uint32_t timer_clock_hz;

bool buzzer_init(void)
{
    const CustomGpioConfig output = {
        .mode = CUSTOM_GPIO_MODE_ALTERNATE,
        .output_type = CUSTOM_GPIO_PUSH_PULL,
        .speed = CUSTOM_GPIO_SPEED_LOW,
        .pull = CUSTOM_GPIO_NO_PULL,
        .alternate_function = 1U,
        .output_high = false
    };

    /* This clock tree uses APB2 /2 and TIMPRE = 0. */
    timer_clock_hz = 2U * HAL_RCC_GetPCLK2Freq();
    __HAL_RCC_TIM1_CLK_ENABLE();
    __HAL_RCC_TIM1_FORCE_RESET();
    __HAL_RCC_TIM1_RELEASE_RESET();

    TIM1->CR1 = TIM_CR1_ARPE;
    /* OC1M = 110 (PWM mode 1); preload ARR and CCR1. */
    TIM1->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE;
    TIM1->PSC = 0U;
    TIM1->ARR = 999U;
    TIM1->CCR1 = 0U;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CCER = TIM_CCER_CC1E;
    TIM1->BDTR = TIM_BDTR_MOE;
    TIM1->CR1 |= TIM_CR1_CEN;

    return custom_gpio_init(GPIOE, (uint16_t)(1U << 9U), &output);
}

void buzzer_play(uint32_t base_centihz, uint8_t octave)
{
    /* f = base_centihz * 2^(octave - 1) / 1600 Hz. */
    const uint64_t scaled_clock = (uint64_t)timer_clock_hz * 1600U;
    const uint64_t scaled_frequency = (uint64_t)base_centihz << (octave - 1U);
    const uint64_t max_period_scale = scaled_frequency * 65536U;
    const uint32_t divider = (uint32_t)(
        (scaled_clock + max_period_scale - 1U) / max_period_scale);
    const uint64_t period_scale = scaled_frequency * divider;
    const uint32_t period = (uint32_t)((scaled_clock + period_scale / 2U) / period_scale);

    /* Suppress natural updates until all three preload registers are ready. */
    TIM1->CR1 |= TIM_CR1_UDIS;
    TIM1->PSC = divider - 1U;
    TIM1->ARR = period - 1U;
    TIM1->CCR1 = period / 2U;
    TIM1->CR1 &= ~TIM_CR1_UDIS;
    TIM1->EGR = TIM_EGR_UG;
}

void buzzer_stop(void)
{
    TIM1->CCR1 = 0U;
    TIM1->EGR = TIM_EGR_UG;
}
