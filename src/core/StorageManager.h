#ifndef POCKETOS_STORAGE_MANAGER_H
#define POCKETOS_STORAGE_MANAGER_H
// StorageManager.h: the SD card. Everything here simply fails when there is no card.
//
// The card uses the same SPI wires as the display. That is safe because PocketOS does one thing at a
// time: a file is read between two pictures, never during one.

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include "src/board_config.h"

struct FileInfo {
    char     name[64];
    uint32_t size;
    bool     isDirectory;
};

class StorageManager {
public:
    static StorageManager& instance();

    bool init();                        // looks for a card and creates the PocketOS folders
    bool remount();                     // after a card was put in
    bool isAvailable() const { return _available; }

    bool readFile(const char* path, String& out);
    bool writeFile(const char* path, const String& content);
    bool fileExists(const char* path);
    File openFile(const char* path);

    // Fills `out` with up to `maxItems` entries, folders first, then by name.
    uint16_t listDir(const char* path, FileInfo* out, uint16_t maxItems);

    uint32_t cardSizeMB() const;
    uint32_t usedMB() const;
    uint32_t freeMB() const;

private:
    StorageManager() = default;
    bool _available = false;
};

#endif
