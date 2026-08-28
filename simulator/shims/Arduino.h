#pragma once
// Arduino.h of the simulator: the part of the ESP32 Arduino core that PocketOS and its libraries use.
// The emulated hardware behind these calls is in ../board.cpp.

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <algorithm>
#include <functional>
#include <string>

using std::abs;
using std::max;
using std::min;

typedef uint8_t byte;
typedef bool    boolean;

#define LOW            0
#define HIGH           1
#define INPUT          0x01
#define OUTPUT         0x03
#define INPUT_PULLUP   0x05
#define INPUT_PULLDOWN 0x09
#define PROGMEM
#define F(text) (text)
#define memcpy_P memcpy
#define pgm_read_byte(address)  (*(const uint8_t*)(address))
#define pgm_read_word(address)  (*(const uint16_t*)(address))
#define pgm_read_dword(address) (*(const uint32_t*)(address))
#define constrain(value, low, high) ((value) < (low) ? (low) : ((value) > (high) ? (high) : (value)))

unsigned long millis();
unsigned long micros();
void delay(uint32_t ms);
inline void yield() {}
inline void delayMicroseconds(uint32_t) {}

void pinMode(uint8_t pin, uint8_t mode);
int  digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t level);
inline uint32_t digitalPinToBitMask(uint8_t pin) { return 1UL << (pin & 31); }
bool ledcAttach(uint8_t pin, uint32_t frequency, uint8_t bits);
bool ledcWrite(uint8_t pin, uint32_t duty);

uint32_t esp_random();
long random(long high);
long random(long low, long high);
long map(long value, long fromLow, long fromHigh, long toLow, long toHigh);
char* ltoa(long value, char* out, int base);

// ---- Text ------------------------------------------------------------------

class String {
public:
    String(const char* text = "") : _text(text ? text : "") {}
    String(const std::string& text) : _text(text) {}
    explicit String(char c) : _text(1, c) {}
    explicit String(int value)           : _text(std::to_string(value)) {}
    explicit String(unsigned value)      : _text(std::to_string(value)) {}
    explicit String(long value)          : _text(std::to_string(value)) {}
    explicit String(unsigned long value) : _text(std::to_string(value)) {}
    explicit String(double value, unsigned decimals = 2) {
        char out[48];
        snprintf(out, sizeof(out), "%.*f", (int)decimals, value);
        _text = out;
    }

    const char* c_str() const { return _text.c_str(); }
    unsigned    length() const { return _text.size(); }
    bool        isEmpty() const { return _text.empty(); }
    bool        reserve(unsigned size) { _text.reserve(size); return true; }
    char        charAt(unsigned i) const { return i < _text.size() ? _text[i] : 0; }
    char        operator[](unsigned i) const { return charAt(i); }
    char&       operator[](unsigned i) { return _text[i]; }

    bool concat(const char* text, unsigned size) { _text.append(text, size); return true; }
    bool concat(const char* text) { _text += text; return true; }
    String& operator+=(const String& other) { _text += other._text; return *this; }
    String& operator+=(const char* other) { _text += other; return *this; }
    String& operator+=(char other) { _text += other; return *this; }
    String& operator+=(int other) { _text += std::to_string(other); return *this; }

    bool operator==(const String& other) const { return _text == other._text; }
    bool operator!=(const String& other) const { return _text != other._text; }
    bool operator==(const char* other) const { return _text == other; }
    bool operator!=(const char* other) const { return _text != other; }
    bool operator<(const String& other) const { return _text < other._text; }

    int    indexOf(char c, unsigned from = 0) const { return (int)_text.find(c, from); }
    int    indexOf(const String& text, unsigned from = 0) const { return (int)_text.find(text._text, from); }
    int    lastIndexOf(char c) const { return (int)_text.rfind(c); }
    bool   startsWith(const String& start) const { return _text.compare(0, start.length(), start._text) == 0; }
    bool   endsWith(const String& end) const {
        return length() >= end.length() && _text.compare(length() - end.length(), end.length(), end._text) == 0;
    }
    String substring(unsigned from) const { return substring(from, length()); }
    String substring(unsigned from, unsigned to) const {
        if (from > to) std::swap(from, to);
        return from < length() ? String(_text.substr(from, to - from)) : String();
    }
    void toLowerCase() { for (char& c : _text) c = tolower(c); }
    void toUpperCase() { for (char& c : _text) c = toupper(c); }
    void trim() {
        const size_t first = _text.find_first_not_of(" \t\r\n"), last = _text.find_last_not_of(" \t\r\n");
        _text = first == std::string::npos ? "" : _text.substr(first, last - first + 1);
    }
    long  toInt() const { return atol(c_str()); }
    float toFloat() const { return (float)atof(c_str()); }
    void  toCharArray(char* out, unsigned size, unsigned from = 0) const { strlcpy(out, c_str() + from, size); }

    friend String operator+(const String& a, const String& b) { return String(a._text + b._text); }
    friend String operator+(const String& a, const char* b) { return String(a._text + b); }
    friend String operator+(const char* a, const String& b) { return String(a + b._text); }
    friend String operator+(const String& a, char b) { return String(a._text + b); }
    friend String operator+(const String& a, int b) { return String(a._text + std::to_string(b)); }

private:
    std::string _text;
};

class Print {
public:
    virtual ~Print() = default;
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t* data, size_t size) {
        size_t written = 0;
        while (size--) written += write(*data++);
        return written;
    }
    virtual void flush() {}
    size_t print(const char* text) { return write((const uint8_t*)text, strlen(text)); }
    size_t print(const String& text) { return write((const uint8_t*)text.c_str(), text.length()); }
    size_t print(int value) { return print(String(value)); }
    size_t println(const char* text = "") { return print(text) + print("\n"); }
    size_t println(const String& text) { return print(text) + print("\n"); }
    size_t println(int value) { return print(value) + print("\n"); }
    size_t printf(const char* format, ...) __attribute__((format(printf, 2, 3)));
};

class Stream : public Print {
public:
    virtual int available() = 0;
    virtual int read() = 0;
    virtual int peek() = 0;
};

// ---- Serial and chip -------------------------------------------------------

class SerialPort : public Print {
public:
    void   begin(unsigned long) {}
    size_t write(uint8_t c) override;
    using Print::write;
private:
    std::string _line;
};
extern SerialPort Serial;

struct Chip {
    uint32_t    getFreeHeap() const { return 187 * 1024; }
    uint32_t    getFlashChipSize() const { return 4 * 1024 * 1024; }
    uint32_t    getCpuFreqMHz() const { return 240; }
    const char* getChipModel() const { return "Simulator"; }
};
extern Chip ESP;

void configTime(long offset, int summer, const char* server1, const char* server2 = nullptr);

// ---- Tasks -----------------------------------------------------------------
// A task starts a moment later and then runs to its end in one go.

typedef void (*TaskFunction_t)(void*);
typedef void* TaskHandle_t;
#define pdPASS 1
int  xTaskCreate(TaskFunction_t task, const char* name, uint32_t stack, void* argument, int priority, TaskHandle_t* handle);
inline void vTaskDelete(TaskHandle_t) {}
