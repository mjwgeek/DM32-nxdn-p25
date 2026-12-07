/* SPDX-License-Identifier: MIT
 * Experimental MD-380 PC3 discriminator probe. Not a digital decoder.
 * ADC2 + DMA2 stream 2/channel 1 + TIM2 TRGO, independent of ADC1 scan.
 * Do not enable in a production image. No RF, PTT or flash writes.
 */
#include "md380.h"
#include "pins.h"
#include "hal_time.h"

#ifdef MD380_PC3_PROBE
#define RATE 24000u
#define N 2048u
static volatile uint16_t capture[N];
static bool active;

void md380_pc3_probe_init(void)
{
    uint32_t pclk = HAL_RCC_GetPCLK1Freq();
    uint32_t timclk = (RCC->CFGR & RCC_CFGR_PPRE1_2) ? pclk * 2u : pclk;
    /* Refuse a conflicting allocation, or a clock that cannot give the exact rate. */
    if ((RCC->APB1ENR & RCC_APB1ENR_TIM2EN) ||
        (RCC->APB2ENR & RCC_APB2ENR_ADC2EN) ||
        (DMA2_Stream2->CR & DMA_SxCR_EN) ||
        !timclk || timclk % RATE || ((uintptr_t)capture >> 24) != 0x20u)
        return;
    /* ADC1 has already initialized DMA2 and the shared ADC prescaler. */
    if (!(RCC->AHB1ENR & RCC_AHB1ENR_DMA2EN) ||
        (ADC->CCR & ADC_CCR_MULTI))
        return;
    stm32_pin_analog(PIN_PORT(PIN_AF_ADC), PIN_MASK(PIN_AF_ADC));
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC2EN;
    (void)RCC->APB2ENR;
    (void)RCC->APB1ENR;
    TIM2->CR1 = 0;
    TIM2->CR2 = 0;
    TIM2->PSC = 0;
    TIM2->ARR = timclk / RATE - 1u;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0;
    TIM2->CR2 = TIM_CR2_MMS_1; /* update event -> TRGO */
    DMA2_Stream2->CR = 0;
    DMA2->LIFCR = DMA_LIFCR_CTCIF2 | DMA_LIFCR_CHTIF2 |
                   DMA_LIFCR_CTEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CFEIF2;
    DMA2_Stream2->PAR = (uint32_t)(uintptr_t)&ADC2->DR;
    DMA2_Stream2->M0AR = (uint32_t)(uintptr_t)capture;
    DMA2_Stream2->NDTR = N;
    DMA2_Stream2->FCR = 0;
    DMA2_Stream2->CR = DMA_SxCR_CHSEL_0 | DMA_SxCR_MSIZE_0 |
                       DMA_SxCR_PSIZE_0 | DMA_SxCR_MINC | DMA_SxCR_CIRC;
    ADC2->CR1 = 0;
    ADC2->CR2 = 0;
    ADC2->SR = 0;
    ADC2->SMPR1 = 4u << 9; /* channel 13, 84 ADC clocks */
    ADC2->SQR1 = 0;
    ADC2->SQR2 = 0;
    ADC2->SQR3 = 13u;
    DMA2_Stream2->CR |= DMA_SxCR_EN;
    /* STM32F405 regular EXTSEL 0110: TIM2_TRGO. Rising edge. */
    ADC2->CR2 = ADC_CR2_DMA | ADC_CR2_DDS | ADC_CR2_ADON |
                (6u << 24) | ADC_CR2_EXTEN_0;
    hal_delay_us(5);
    TIM2->CR1 = TIM_CR1_CEN;
    active = true;
}

/* DC mean, peak-to-peak, AC variance (counts squared) and clipped samples.
 * Only consume the DMA half not being written. A changing half, rollover,
 * DMA error or ADC overrun invalidates the measurement. No ISR required.
 */
bool md380_pc3_probe_stats(uint32_t out[4])
{
    const uint32_t errors = DMA_LISR_TEIF2 | DMA_LISR_DMEIF2 | DMA_LISR_FEIF2;
    if (!active || (ADC2->SR & ADC_SR_OVR) || (DMA2->LISR & errors) ||
        !(DMA2->LISR & DMA_LISR_TCIF2))
        return false;
    uint32_t before = DMA2_Stream2->NDTR;
    if (!before || before > N) return false;
    uint32_t start = before > N/2u ? N/2u : 0;
    uint32_t lo = 4095u, hi = 0, sum = 0, clips = 0;
    uint64_t sum2 = 0;
    uint32_t t0 = hal_micros();
    for (uint32_t i = start; i < start + N/2u; ++i) {
        uint32_t x = capture[i];
        if (x > 4095u) return false;
        if (x < lo) lo = x;
        if (x > hi) hi = x;
        sum += x;
        sum2 += x*x;
        if (x <= 2u || x >= 4093u) ++clips;
    }
    uint32_t after = DMA2_Stream2->NDTR;
    if (!after || after > before || (before > N/2u) != (after > N/2u) ||
        (uint32_t)(hal_micros() - t0) > 10000u ||
        (ADC2->SR & ADC_SR_OVR) || (DMA2->LISR & errors))
        return false;
    uint64_t count = N/2u;
    out[0] = sum / count;
    out[1] = hi - lo;
    out[2] = (uint32_t)((sum2*count - (uint64_t)sum*sum)/(count*count));
    out[3] = clips;
    return true;
}
#endif
