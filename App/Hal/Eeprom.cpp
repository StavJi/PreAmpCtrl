#include "Eeprom.hpp"

#include <cstring>

#include "main.h"

extern "C" SPI_HandleTypeDef hspi2;

namespace eeprom {

namespace {

constexpr uint8_t kWriteStatus = 0x01;
constexpr uint8_t kWrite = 0x02;
constexpr uint8_t kRead = 0x03;
constexpr uint8_t kReadStatus = 0x05;
constexpr uint8_t kWriteEnable = 0x06;
constexpr uint8_t kStatusBusy = 0x01;
constexpr uint8_t kStatusProtectMask = 0x0C;

constexpr size_t kHeaderSize = 4;
constexpr size_t kMaxData = 16;
constexpr uint32_t kSpiTimeoutMs = 10;
constexpr uint32_t kReadyTimeoutMs = 20;  // a write cycle takes about 5 ms

uint8_t tx[kHeaderSize + kMaxData];
uint8_t rx[kHeaderSize + kMaxData];

bool transfer(size_t size) {
    HAL_GPIO_WritePin(EEP_NSS_GPIO_Port, EEP_NSS_Pin, GPIO_PIN_RESET);
    const bool ok = HAL_SPI_TransmitReceive(&hspi2, tx, rx, static_cast<uint16_t>(size),
                                            kSpiTimeoutMs) == HAL_OK;
    HAL_GPIO_WritePin(EEP_NSS_GPIO_Port, EEP_NSS_Pin, GPIO_PIN_SET);
    return ok;
}

bool readStatus(uint8_t& status) {
    tx[0] = kReadStatus;
    tx[1] = 0;
    if (!transfer(2)) return false;
    status = rx[1];
    return true;
}

bool waitReady() {
    const uint32_t start = HAL_GetTick();
    uint8_t status;
    do {
        if (readStatus(status) && !(status & kStatusBusy)) return true;
    } while (HAL_GetTick() - start < kReadyTimeoutMs);
    return false;
}

bool writeEnable() {
    tx[0] = kWriteEnable;
    return transfer(1);
}

void putHeader(uint8_t command, uint32_t address) {
    tx[0] = command;
    tx[1] = static_cast<uint8_t>((address >> 16) & 0x01);
    tx[2] = static_cast<uint8_t>(address >> 8);
    tx[3] = static_cast<uint8_t>(address);
}

}  // namespace

void init() {
    uint8_t status;
    if (waitReady() && readStatus(status) && (status & kStatusProtectMask)) {
        writeEnable();
        tx[0] = kWriteStatus;
        tx[1] = 0;
        transfer(2);
    }
}

bool read(uint32_t address, uint8_t* data, size_t size) {
    if (size > kMaxData || !waitReady()) return false;
    putHeader(kRead, address);
    std::memset(tx + kHeaderSize, 0, size);
    if (!transfer(kHeaderSize + size)) return false;
    std::memcpy(data, rx + kHeaderSize, size);
    return true;
}

bool write(uint32_t address, const uint8_t* data, size_t size) {
    if (size > kMaxData || !waitReady() || !writeEnable()) return false;
    putHeader(kWrite, address);
    std::memcpy(tx + kHeaderSize, data, size);
    return transfer(kHeaderSize + size);
}

}  // namespace eeprom
