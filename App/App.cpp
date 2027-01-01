#include "App.h"

#include "Eeprom.hpp"
#include "Inputs.hpp"
#include "IrReceiver.hpp"
#include "Preamp.hpp"
#include "Sleep.hpp"
#include "main.h"

extern "C" {
extern SPI_HandleTypeDef hspi1;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
}

namespace {

constexpr uint32_t kConfigAddress = 0;
constexpr uint32_t kButtonSampleMs = 10;
// Time awake after the last event. Must exceed the debounce history (80 ms) and every
// interval measured by Preamp between events (300 ms), because time stops in STOP mode.
constexpr uint32_t kAwakeMs = 400;

// EEPROM layout, unchanged from the original C firmware.
struct StoredConfig {
    uint16_t volume;
    uint8_t input;
    uint8_t checksum;
};
static_assert(sizeof(StoredConfig) == 4);

uint8_t checksum(const StoredConfig& c) {
    return static_cast<uint8_t>((c.volume & 0xFF) + (c.volume >> 8) + c.input);
}

preamp::Settings loadSettings() {
    StoredConfig stored;
    if (!eeprom::read(kConfigAddress, reinterpret_cast<uint8_t*>(&stored), sizeof(stored)) ||
        checksum(stored) != stored.checksum || stored.volume > preamp::kVolumeMax) {
        return {};
    }
    return {static_cast<uint8_t>(stored.volume), stored.input};
}

void saveSettings(const preamp::Settings& settings) {
    StoredConfig stored{settings.volume, settings.input, 0};
    stored.checksum = checksum(stored);
    eeprom::write(kConfigAddress, reinterpret_cast<const uint8_t*>(&stored), sizeof(stored));
}

void delayUs(uint32_t us) {
    const uint32_t start = DWT->CYCCNT;
    const uint32_t cycles = us * (SystemCoreClock / 1000000U);
    while (DWT->CYCCNT - start < cycles) {
    }
}

void writeRelayWord(uint16_t word) {
    HAL_SPI_Transmit(&hspi1, reinterpret_cast<uint8_t*>(&word), 1, 10);
    HAL_GPIO_WritePin(STROBE_GPIO_Port, STROBE_Pin, GPIO_PIN_SET);
    delayUs(50);
    HAL_GPIO_WritePin(STROBE_GPIO_Port, STROBE_Pin, GPIO_PIN_RESET);
}

void writePin(GPIO_TypeDef* port, uint16_t pin, bool high) {
    HAL_GPIO_WritePin(port, pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void writeOutputs(const preamp::Outputs& out) {
    writePin(PWR_LED_GPIO_Port, PWR_LED_Pin, out.powerLed);
    writePin(PSU_ON_GPIO_Port, PSU_ON_Pin, !out.powerSupply);  // active low
    writePin(REMOTE_OUT_GPIO_Port, REMOTE_OUT_Pin, out.remoteOut);
    writePin(LED_CH1_GPIO_Port, LED_CH1_Pin, out.inputLed == 0);
    writePin(LED_CH2_GPIO_Port, LED_CH2_Pin, out.inputLed == 1);
    writePin(LED_CH3_GPIO_Port, LED_CH3_Pin, out.inputLed == 2);
    writePin(LED_CH4_GPIO_Port, LED_CH4_Pin, false);  // there is no fourth input relay
}

bool isHigh(GPIO_TypeDef* port, uint16_t pin) {
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET;
}

preamp::Preamp controller(writeRelayWord);
preamp::DetentCounter inputEncoder;
preamp::DetentCounter volumeEncoder;
preamp::PressDetector powerButton(0xF0);
preamp::PressDetector remoteIn(0xFC);
preamp::PressDetector inputEncoderButton(0xF0);
preamp::PressDetector volumeEncoderButton(0xF0);
uint32_t lastTick = 0;
uint32_t lastButtonSample = 0;
uint32_t lastActivity = 0;
uint16_t lastInputCount = 0;
uint16_t lastVolumeCount = 0;
volatile bool pinActivity = false;  // set by the EXTI interrupts

}  // namespace

// Called by the CubeMX-generated EXTI handlers.
extern "C" void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    pinActivity = true;
    if (pin == IR_CONTROL_Pin) ir::onEdge();
}

void App_Init(void) {
    ir::init();  // also starts the cycle counter used by delayUs()
    power::init();
    eeprom::init();
    controller.begin(loadSettings());
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
}

// Runs the controller once per millisecond. Nothing in here may block for long.
void App_Loop(void) {
    const uint32_t now = HAL_GetTick();
    if (now == lastTick) return;
    lastTick = now;

    preamp::Events events;
    if (now - lastButtonSample >= kButtonSampleMs) {
        lastButtonSample = now;
        const bool button = powerButton.sample(isHigh(PWR_BUTTON_GPIO_Port, PWR_BUTTON_Pin));
        const bool remote = remoteIn.sample(isHigh(REMOTE_IN_GPIO_Port, REMOTE_IN_Pin));
        events.powerToggle = button || remote;
        const bool mute1 =
            inputEncoderButton.sample(isHigh(ENC1_BUTTON_GPIO_Port, ENC1_BUTTON_Pin));
        const bool mute2 =
            volumeEncoderButton.sample(isHigh(ENC2_BUTTON_GPIO_Port, ENC2_BUTTON_Pin));
        events.muteToggle = mute1 || mute2;
    }
    const auto inputCount = static_cast<uint16_t>(__HAL_TIM_GET_COUNTER(&htim3));
    const auto volumeCount = static_cast<uint16_t>(__HAL_TIM_GET_COUNTER(&htim4));
    events.inputDetents = inputEncoder.update(inputCount);
    events.volumeDetents = volumeEncoder.update(volumeCount);
    events.remote = ir::poll();

    controller.tick(events, now);
    writeOutputs(controller.outputs());
    if (controller.takeSaveRequest()) saveSettings(controller.settings());

    if (pinActivity || inputCount != lastInputCount || volumeCount != lastVolumeCount) {
        pinActivity = false;
        lastInputCount = inputCount;
        lastVolumeCount = volumeCount;
        lastActivity = now;
    }
    if (now - lastActivity >= kAwakeMs && controller.canSleep() && powerButton.stable() &&
        remoteIn.stable() && inputEncoderButton.stable() && volumeEncoderButton.stable()) {
        power::stop(pinActivity);
        lastActivity = HAL_GetTick();
    }
}
