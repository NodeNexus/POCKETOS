#pragma once
#include <FS.h>
#include <SPI.h>

enum sdcard_type_t { CARD_NONE, CARD_MMC, CARD_SD, CARD_SDHC, CARD_UNKNOWN };

class SDClass : public fs::FS {
public:
    bool          begin(uint8_t cs, SPIClass& spi = SPI);
    void          end();
    sdcard_type_t cardType();
    uint64_t      cardSize()   { return 8ULL << 30; }
    uint64_t      totalBytes() { return 7900ULL << 20; }
    uint64_t      usedBytes();
};
extern SDClass SD;
