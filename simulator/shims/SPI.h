#pragma once
// SPI.h of the simulator: every byte goes to the emulated display in ../board.cpp.
#include <Arduino.h>

#define SPI_HAS_TRANSACTION 1
#define SPI_MODE0 0
#define SPI_MODE3 3
#define MSBFIRST  1

struct SPISettings {
    uint32_t clock;
    SPISettings(uint32_t clock = 1000000, uint8_t = MSBFIRST, uint8_t = SPI_MODE0) : clock(clock) {}
};

class SPIClass {
public:
    void     begin(int8_t sclk = -1, int8_t miso = -1, int8_t mosi = -1, int8_t cs = -1);
    void     end() {}
    void     beginTransaction(SPISettings settings);
    void     endTransaction() {}
    void     setFrequency(uint32_t clock) { beginTransaction(SPISettings(clock)); }
    uint8_t  transfer(uint8_t value);
    uint16_t transfer16(uint16_t value);
};
extern SPIClass SPI;
