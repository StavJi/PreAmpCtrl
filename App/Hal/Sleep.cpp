#include "Sleep.hpp"

#include "Inputs.hpp"
#include "main.h"

extern "C" void SystemClock_Config(void);  // generated in main.c

namespace power {

namespace {

// The encoder timers do not run in STOP, so an edge on one phase of each encoder wakes
// the processor. PA6/PB6 share EXTI line 6 and PA7/PB7 share line 7, so only one phase
// of each can be watched: PA6 (TIM3 CH1) and PB7 (TIM4 CH2). CubeMX cannot assign EXTI
// to a timer pin, hence the register setup here. The lines are enabled only while
// stopped and with interrupts masked, so they never reach an interrupt handler.
constexpr uint32_t kEncoderLines = ENC1_A_Pin | ENC2_A_Pin;

struct Phases {
    bool ch1;
    bool ch2;
};

bool isHigh(GPIO_TypeDef* port, uint32_t pin) { return (port->IDR & pin) != 0; }

Phases inputEncoder() {
    return {isHigh(ENC1_A_GPIO_Port, ENC1_A_Pin), isHigh(ENC1_B_GPIO_Port, ENC1_B_Pin)};
}

Phases volumeEncoder() {
    return {isHigh(ENC2_B_GPIO_Port, ENC2_B_Pin), isHigh(ENC2_A_GPIO_Port, ENC2_A_Pin)};
}

void addSteps(TIM_TypeDef* timer, Phases before, Phases after, bool wokeOnCh1) {
    const int steps =
        preamp::quadratureSteps(before.ch1, before.ch2, after.ch1, after.ch2, wokeOnCh1);
    timer->CNT = static_cast<uint16_t>(timer->CNT + steps);
}

void settleInputs() {
    // Longer than the digital filter of the encoder timers (16 us).
    const uint32_t start = DWT->CYCCNT;
    while (DWT->CYCCNT - start < 50 * (SystemCoreClock / 1000000U)) {
    }
}

}  // namespace

void init() {
    // Line 6 = port A, line 7 = port B, both edges.
    AFIO->EXTICR[1] = (AFIO->EXTICR[1] & ~(AFIO_EXTICR2_EXTI6 | AFIO_EXTICR2_EXTI7)) |
                      AFIO_EXTICR2_EXTI6_PA | AFIO_EXTICR2_EXTI7_PB;
    EXTI->IMR &= ~kEncoderLines;
    EXTI->RTSR |= kEncoderLines;
    EXTI->FTSR |= kEncoderLines;
#ifdef DEBUG
    HAL_DBGMCU_EnableDBGStopMode();  // keep the debugger connected
#endif
}

void stop(const volatile bool& cancel) {
    // With interrupts masked a wake-up event still ends WFI, but its handler runs only
    // after the clocks are restored.
    __disable_irq();
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

    // The timers are paused so that they do not misread the edges missed while stopped.
    TIM3->CR1 &= ~TIM_CR1_CEN;
    TIM4->CR1 &= ~TIM_CR1_CEN;

    // ENC1_BUTTON has no interrupt handler; its pending flag would prevent STOP.
    EXTI->PR = kEncoderLines | ENC1_BUTTON_Pin;
    EXTI->IMR |= kEncoderLines;
    const Phases inputBefore = inputEncoder();
    const Phases volumeBefore = volumeEncoder();

    if (!cancel && (EXTI->PR & EXTI->IMR) == 0) {
        HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
        SystemClock_Config();  // STOP leaves the processor on the 8 MHz HSI
    }

    settleInputs();
    addSteps(TIM3, inputBefore, inputEncoder(), true);
    addSteps(TIM4, volumeBefore, volumeEncoder(), false);
    TIM3->CR1 |= TIM_CR1_CEN;
    TIM4->CR1 |= TIM_CR1_CEN;

    EXTI->IMR &= ~kEncoderLines;
    EXTI->PR = kEncoderLines;
    if ((EXTI->PR & REMOTE_IN_Pin) == 0) HAL_NVIC_ClearPendingIRQ(EXTI9_5_IRQn);

    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
    __enable_irq();
}

}  // namespace power
