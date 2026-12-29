#pragma once

#include <cstddef>
#include <cstdint>

// M95M01 SPI EEPROM on SPI2.
namespace eeprom {

void init();
bool read(uint32_t address, uint8_t* data, size_t size);
// The data must not cross a 256-byte page. Returns before the internal write cycle
// ends; the next access waits for it.
bool write(uint32_t address, const uint8_t* data, size_t size);

}  // namespace eeprom
