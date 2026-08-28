#include "src/core/StorageManager.h"
#include "src/debug.h"
#include "src/system_config.h"
#include <TFT_eSPI.h>
#include <algorithm>

static constexpr uint64_t MB = 1024ULL * 1024ULL;

StorageManager& StorageManager::instance() {
    static StorageManager inst;
    return inst;
}

bool StorageManager::init() {
    // The display library has already started the SPI bus with the pins from tft_setup.h.
    _available = SD.begin(PIN_SD_CS, TFT_eSPI::getSPIinstance()) && SD.cardType() != CARD_NONE;
    if (!_available) {
        LOG_WARN("No SD card");
        return false;
    }
    for (const char* folder : { SD_POCKETOS_DIR, SD_PHOTOS_DIR, SD_SAVES_DIR }) {
        if (!SD.exists(folder)) SD.mkdir(folder);
    }
    LOG_INFO("SD card, %lu MB", (unsigned long)cardSizeMB());
    return true;
}

bool StorageManager::remount() {
    SD.end();
    return init();
}

bool StorageManager::readFile(const char* path, String& out) {
    File file = openFile(path);
    if (!file || file.isDirectory()) return false;
    out = file.readString();
    file.close();
    return true;
}

bool StorageManager::writeFile(const char* path, const String& content) {
    if (!_available) return false;
    File file = SD.open(path, FILE_WRITE);
    if (!file) { LOG_WARN("Cannot write %s", path); return false; }
    const bool complete = file.print(content) == content.length();
    file.close();
    return complete;
}

bool StorageManager::fileExists(const char* path) {
    return _available && SD.exists(path);
}

File StorageManager::openFile(const char* path) {
    if (!fileExists(path)) return File();
    return SD.open(path, FILE_READ);
}

uint16_t StorageManager::listDir(const char* path, FileInfo* out, uint16_t maxItems) {
    if (!_available) return 0;
    File dir = SD.open(path);
    if (!dir || !dir.isDirectory()) return 0;

    uint16_t count = 0;
    for (File file = dir.openNextFile(); file && count < maxItems; file = dir.openNextFile()) {
        const char* name  = file.name();
        const char* slash = strrchr(name, '/');
        if (slash) name = slash + 1;
        if (name[0] == '.') continue;                       // hidden files of other systems
        FileInfo& info = out[count++];
        strlcpy(info.name, name, sizeof(info.name));
        info.isDirectory = file.isDirectory();
        info.size        = file.size();
    }
    dir.close();

    std::sort(out, out + count, [](const FileInfo& a, const FileInfo& b) {
        if (a.isDirectory != b.isDirectory) return a.isDirectory;
        return strcasecmp(a.name, b.name) < 0;
    });
    return count;
}

uint32_t StorageManager::cardSizeMB() const { return _available ? SD.cardSize() / MB : 0; }
uint32_t StorageManager::usedMB()     const { return _available ? SD.usedBytes() / MB : 0; }
uint32_t StorageManager::freeMB()     const { return _available ? (SD.totalBytes() - SD.usedBytes()) / MB : 0; }
