#pragma once
// Preferences.h of the simulator: small values that survive a restart.
#include <Arduino.h>

class Preferences {
public:
    bool begin(const char* space, bool readOnly = false);
    void end() { _space.clear(); }
    bool clear();
    bool isKey(const char* key);

    size_t putBytes(const char* key, const void* data, size_t size);
    size_t getBytes(const char* key, void* out, size_t size);
    size_t getBytesLength(const char* key);
    size_t putString(const char* key, const String& value) { return putBytes(key, value.c_str(), value.length() + 1); }
    String getString(const char* key, const String& fallback = String());

#define SIMPLE_VALUE(Name, Type) \
    size_t put##Name(const char* key, Type value) { return putBytes(key, &value, sizeof(value)); } \
    Type   get##Name(const char* key, Type fallback = 0) { getBytes(key, &fallback, sizeof(fallback)); return fallback; }
    SIMPLE_VALUE(UChar, uint8_t)
    SIMPLE_VALUE(Bool, bool)
    SIMPLE_VALUE(Int, int32_t)
    SIMPLE_VALUE(UInt, uint32_t)
    SIMPLE_VALUE(Long, int32_t)
    SIMPLE_VALUE(ULong, uint32_t)
    SIMPLE_VALUE(Float, float)
#undef SIMPLE_VALUE

private:
    std::string _space;
};
