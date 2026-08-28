// board.cpp: an emulated PocketOS board.
//
// It stands in for the ESP32-S3, the display, the buttons, the SD card, Wi-Fi and the clock. Everything
// above it is the real thing: this firmware and the display, JPEG and JSON libraries it uses.
//
// Time is counted, not measured. It moves on when the firmware waits and while bytes travel to the
// display, so a slow screen is slow here too. device.js loads the result and plays the outside world.

#include <Arduino.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include <WebServer.h>
#include <WiFi.h>
#include <map>
#include <vector>
#include "../src/board_config.h"

void setup();
void loop();

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
#define IMPORT(name) extern "C" __attribute__((import_module("host"), import_name(#name)))

IMPORT(frame) void hostFrame();                             // the picture or the backlight has changed
IMPORT(log) void hostLog(const char* text, size_t size);
IMPORT(get) int hostGet(const char* url, size_t size);      // answers with board_result_write()

static constexpr uint64_t MS = 1000000;                     // time is counted in nanoseconds

// ---- Clock -----------------------------------------------------------------

static uint64_t now        = 0;
static uint64_t realTime   = 0;                             // what a time server would have said at the start
static uint64_t syncReady  = UINT64_MAX;
static bool     synced     = false;

unsigned long millis() { return (unsigned long)(now / MS); }
unsigned long micros() { return (unsigned long)(now / 1000); }

void configTime(long, int, const char*, const char*) { syncReady = now + 700 * MS; }

EXPORT(board_clock) uint64_t boardClock() {                 // nanoseconds since 1970, behind time()
    if (!synced && now >= syncReady && WiFi.status() == WL_CONNECTED) synced = true;
    return synced ? realTime + now : now;
}
EXPORT(board_real_time) void boardRealTime(double ms) { realTime = (uint64_t)(ms * 1e6); }

// ---- Display: an ST7735S with the glass of the 1.44" module ------------------

struct Panel {
    static constexpr int SIZE = 132;                        // the chip's memory in the mode for square panels

    uint16_t memory[SIZE * SIZE];
    uint8_t  command = 0, order = 0, bytes[4] = {};
    int      count = 0, x0 = 0, x1 = SIZE - 1, y0 = 0, y1 = SIZE - 1, x = 0, y = 0;
    bool     awake = false, on = false, inverted = false, changed = true;

    Panel() {                                               // without power the memory forgets everything
        uint32_t noise = 0x1234567;
        for (uint16_t& pixel : memory) { noise = noise * 1664525 + 1013904223; pixel = noise >> 16; }
    }

    void reset() { awake = on = inverted = false; order = 0; x0 = y0 = 0; x1 = y1 = SIZE - 1; changed = true; }

    void receive(uint8_t value, bool isData) {
        if (!isData) {
            command = value;
            count   = 0;
            switch (value) {
                case 0x01: reset(); break;
                case 0x10: awake = false; break;
                case 0x11: awake = true; break;
                case 0x20: inverted = false; break;
                case 0x21: inverted = true; break;
                case 0x28: on = false; break;
                case 0x29: on = true; break;
                case 0x2C: x = x0; y = y0; break;
                default: return;
            }
            changed = true;
            return;
        }
        bytes[count & 3] = value;
        count++;
        if (command == 0x36) { order = value; changed = true; }
        if (command == 0x2A && count == 4) { x0 = bytes[0] << 8 | bytes[1]; x1 = bytes[2] << 8 | bytes[3]; }
        if (command == 0x2B && count == 4) { y0 = bytes[0] << 8 | bytes[1]; y1 = bytes[2] << 8 | bytes[3]; }
        if (command == 0x2C && count % 2 == 0) store(bytes[(count - 2) & 3] << 8 | value);
    }

    void store(uint16_t color) {
        int row = y, column = x;
        if (order & 0x20) std::swap(row, column);
        if (order & 0x40) column = SIZE - 1 - column;
        if (order & 0x80) row = SIZE - 1 - row;
        if (row >= 0 && row < SIZE && column >= 0 && column < SIZE) memory[row * SIZE + column] = color;
        changed = true;
        if (++x > x1) { x = x0; if (++y > y1) y = y0; }
    }

    // The glass covers memory columns 2 to 129 and rows 1 to 128. In the first of the four directions
    // the module is held upside down compared with the memory.
    uint32_t look(int across, int down) const {
        if (!on || !awake) return 0xFFFFFFFF;               // this kind of glass is white without a picture
        uint16_t c = memory[(128 - down) * SIZE + 129 - across];
        if (inverted) c = ~c;
        uint32_t first = c >> 11, green = c >> 5 & 63, last = c & 31;
        if (!(order & 0x08)) std::swap(first, last);        // the glass has its colours in the order blue, green, red
        return 0xFF000000 | (last << 3 | last >> 2) << 16 | (green << 2 | green >> 4) << 8 | (first << 3 | first >> 2);
    }
};

static Panel    panel;
static uint32_t backlight = 0;

EXPORT(board_backlight) uint32_t boardBacklight() { return backlight; }
EXPORT(board_screen) const uint32_t* boardScreen() {
    static uint32_t picture[SCREEN_WIDTH * SCREEN_HEIGHT];
    for (int y = 0; y < SCREEN_HEIGHT; y++)
        for (int x = 0; x < SCREEN_WIDTH; x++) picture[y * SCREEN_WIDTH + x] = panel.look(x, y);
    return picture;
}

// ---- Pins ------------------------------------------------------------------

struct Pin { uint8_t mode = 0, level = LOW; bool pressed = false; };
static Pin pins[49];

void pinMode(uint8_t pin, uint8_t mode) { pins[pin].mode = mode; }

int digitalRead(uint8_t pin) {
    if (pins[pin].mode == OUTPUT) return pins[pin].level;
    if (pins[pin].pressed) return LOW;                      // the button connects the pin to GND
    return pins[pin].mode == INPUT_PULLUP ? HIGH : LOW;
}

void digitalWrite(uint8_t pin, uint8_t level) {
    pins[pin].level = level;
    if (pin == TFT_RST && !level) panel.reset();
}

bool ledcAttach(uint8_t pin, uint32_t, uint8_t) { pins[pin].mode = OUTPUT; return true; }
bool ledcWrite(uint8_t pin, uint32_t duty) {
    if (pin != PIN_BACKLIGHT || pins[pin].mode != OUTPUT) return false;
    if (backlight != duty) panel.changed = true;
    backlight = duty;
    return true;
}

EXPORT(board_button) void boardButton(int pin, bool pressed) { pins[pin].pressed = pressed; }

SPIClass SPI;
static double nsPerBit = 1000;

void SPIClass::begin(int8_t, int8_t, int8_t, int8_t) {}
void SPIClass::beginTransaction(SPISettings settings) { nsPerBit = 1e9 / settings.clock; }
uint8_t SPIClass::transfer(uint8_t value) {
    now += (uint64_t)(8 * nsPerBit);
    if (pins[TFT_CS].level == LOW) panel.receive(value, pins[TFT_DC].level == HIGH);
    return 0;
}
uint16_t SPIClass::transfer16(uint16_t value) {
    transfer(value >> 8);
    transfer(value);
    return 0;
}

// ---- Chip, tasks and serial port ---------------------------------------------

Chip       ESP;
SerialPort Serial;

static uint32_t randomState = 1;
uint32_t esp_random() {                                     // xorshift: good enough, and the same in every test
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    return randomState ^= randomState << 5;
}
long random(long high) { return high > 0 ? esp_random() % high : 0; }
long random(long low, long high) { return low < high ? low + random(high - low) : low; }
long map(long value, long fromLow, long fromHigh, long toLow, long toHigh) {
    return (value - fromLow) * (toHigh - toLow) / (fromHigh - fromLow) + toLow;
}
char* ltoa(long value, char* out, int) { sprintf(out, "%ld", value); return out; }
EXPORT(board_seed) void boardSeed(uint32_t seed) { randomState = seed ? seed : 1; }

size_t SerialPort::write(uint8_t c) {
    if (c == '\n') { hostLog(_line.data(), _line.size()); _line.clear(); }
    else if (c != '\r') _line += (char)c;
    return 1;
}
size_t Print::printf(const char* format, ...) {
    char    out[256];
    va_list list;
    va_start(list, format);
    vsnprintf(out, sizeof(out), format, list);
    va_end(list);
    return print(out);
}

struct Task { TaskFunction_t run; void* argument; uint64_t at; };
static std::vector<Task> tasks;
static uint32_t          latency = 450;                     // how long the internet takes for an answer

int xTaskCreate(TaskFunction_t run, const char*, uint32_t, void* argument, int, TaskHandle_t*) {
    tasks.push_back({ run, argument, now + latency * MS });
    return pdPASS;
}
EXPORT(board_latency) void boardLatency(uint32_t ms) { latency = ms; }

void delay(uint32_t ms) {
    now += ms * MS;
    if (panel.changed) { panel.changed = false; hostFrame(); }
    for (size_t i = 0; i < tasks.size(); i++) {
        if (tasks[i].at > now) continue;
        const Task task = tasks[i];
        tasks.erase(tasks.begin() + i--);
        task.run(task.argument);
    }
}

EXPORT(board_start) void boardStart() { setup(); }
EXPORT(board_run) void boardRun(double untilMs) { while (now < untilMs * 1e6) loop(); }
EXPORT(board_now) double boardNow() { return now / 1e6; }

// ---- Data to and from device.js ------------------------------------------------

static std::string result;
EXPORT(board_alloc) void* boardAlloc(size_t size) { return malloc(size); }
EXPORT(board_free) void boardFree(void* memory) { free(memory); }
EXPORT(board_result) const char* boardResult() { return result.data(); }
EXPORT(board_result_size) size_t boardResultSize() { return result.size(); }
EXPORT(board_result_write) void boardResultWrite(const char* data, size_t size) { result.assign(data, size); }

// ---- SD card -----------------------------------------------------------------

namespace fs {

struct Node {
    bool                                                         folder = false;
    std::vector<uint8_t>                                         data;
    std::vector<std::pair<std::string, std::shared_ptr<Node>>>   children;     // in the order they were made

    std::shared_ptr<Node> child(const std::string& name) const {
        for (const auto& entry : children) if (!strcasecmp(entry.first.c_str(), name.c_str())) return entry.second;
        return nullptr;
    }
    size_t weight() const {
        size_t sum = data.size();
        for (const auto& entry : children) sum += entry.second->weight();
        return sum;
    }
};

static std::shared_ptr<Node> root = [] { auto node = std::make_shared<Node>(); node->folder = true; return node; }();

static std::shared_ptr<Node> find(const std::string& path, bool make = false, bool folder = false) {
    std::shared_ptr<Node> node = root;
    for (size_t from = 1; node && from < path.size();) {
        size_t to = path.find('/', from);
        if (to == std::string::npos) to = path.size();
        const std::string name = path.substr(from, to - from);
        std::shared_ptr<Node> next = node->child(name);
        if (!next && make) {
            next = std::make_shared<Node>();
            next->folder = to < path.size() || folder;
            node->children.push_back({ name, next });
        }
        node = next;
        from = to + 1;
    }
    return node;
}

const char* File::name() const {
    const size_t slash = _path.rfind('/');
    return _path.c_str() + (slash == std::string::npos ? 0 : slash + 1);
}
bool   File::isDirectory() const { return _node && _node->folder; }
size_t File::size() const { return _node ? _node->data.size() : 0; }
bool   File::seek(uint32_t position) { if (position > size()) return false; _position = position; return true; }
int    File::peek() { return available() > 0 ? _node->data[_position] : -1; }
int    File::read() { uint8_t c; return read(&c, 1) ? c : -1; }
size_t File::read(uint8_t* out, size_t count) {
    if (!_node) return 0;
    count = std::min(count, size() - _position);
    memcpy(out, _node->data.data() + _position, count);
    _position += count;
    return count;
}
String File::readString() {
    std::string text(size() - _position, 0);
    read((uint8_t*)text.data(), text.size());
    return String(text);
}
size_t File::write(const uint8_t* data, size_t count) {
    if (!_node || !_writable) return 0;
    _node->data.insert(_node->data.end(), data, data + count);
    return count;
}
File File::openNextFile() {
    if (!isDirectory() || _child >= _node->children.size()) return File();
    const auto& entry = _node->children[_child++];
    return File(_path == "/" ? "/" + entry.first : _path + "/" + entry.first, entry.second, false);
}

File FS::open(const char* path, const char* mode) {
    const bool writing = mode[0] != 'r';
    std::shared_ptr<Node> node = find(path, writing);
    if (node && mode[0] == 'w') node->data.clear();
    return File(path, node, writing);
}
bool FS::exists(const char* path) { return find(path) != nullptr; }
bool FS::mkdir(const char* path) { return find(path, true, true) != nullptr; }

}  // namespace fs

SDClass     SD;
static bool cardThere = true, cardOpen = false;

bool          SDClass::begin(uint8_t cs, SPIClass&) { return cardOpen = cardThere && cs == PIN_SD_CS; }
void          SDClass::end() { cardOpen = false; }
sdcard_type_t SDClass::cardType() { return cardOpen ? CARD_SDHC : CARD_NONE; }
uint64_t      SDClass::usedBytes() { return (1ULL << 20) + fs::root->weight(); }

EXPORT(board_card) void boardCard(bool there) { cardThere = there; }
EXPORT(board_file_write) void boardFileWrite(const char* path, const uint8_t* data, size_t size) {
    fs::find(path, true)->data.assign(data, data + size);
}
EXPORT(board_file_read) bool boardFileRead(const char* path) {
    const auto node = fs::find(path);
    if (!node || node->folder) return false;
    result.assign((const char*)node->data.data(), node->data.size());
    return true;
}

// ---- Settings in flash ---------------------------------------------------------

static std::map<std::string, std::string> flash;

static std::string flashKey(const std::string& space, const char* key) {
    if (strlen(key) > 15) Serial.printf("[ERR] The key %s is longer than 15 characters\n", key);
    return space + "/" + key;
}
bool Preferences::begin(const char* space, bool) { _space = space; return true; }
bool Preferences::isKey(const char* key) { return flash.count(flashKey(_space, key)) > 0; }
bool Preferences::clear() {
    for (auto entry = flash.begin(); entry != flash.end();)
        entry = entry->first.compare(0, _space.size() + 1, _space + "/") == 0 ? flash.erase(entry) : ++entry;
    return true;
}
size_t Preferences::putBytes(const char* key, const void* data, size_t size) {
    if (_space.empty()) return 0;                           // begin() was forgotten
    flash[flashKey(_space, key)].assign((const char*)data, size);
    return size;
}
size_t Preferences::getBytesLength(const char* key) { return isKey(key) ? flash[flashKey(_space, key)].size() : 0; }
size_t Preferences::getBytes(const char* key, void* out, size_t size) {
    const size_t length = getBytesLength(key);
    if (!length || length > size) return 0;
    memcpy(out, flash[flashKey(_space, key)].data(), length);
    return length;
}
String Preferences::getString(const char* key, const String& fallback) {
    return isKey(key) ? String(flash[flashKey(_space, key)].c_str()) : fallback;
}

// Kept by device.js for the next start: key, zero, length, value, and so on.
EXPORT(board_flash_read) void boardFlashRead() {
    result.clear();
    for (const auto& entry : flash) {
        const uint32_t size = entry.second.size();
        result += entry.first;
        result += '\0';
        result.append((const char*)&size, 4);
        result += entry.second;
    }
}
EXPORT(board_flash_write) void boardFlashWrite(const char* data, size_t size) {
    for (const char* end = data + size; data < end;) {
        const std::string key = data;
        uint32_t length;
        memcpy(&length, data += key.size() + 1, 4);
        flash[key].assign(data += 4, length);
        data += length;
    }
}

// ---- Wi-Fi ---------------------------------------------------------------------

struct Network { std::string name, password; int signal; };

static std::vector<Network> around, found;
static wifi_mode_t radioMode = WIFI_OFF;
static std::string joinName, joinPassword, hotspotPassword;
static uint64_t    joinReady = 0, scanReady = 0;
static bool        scanning = false, scanned = false, hotspot = false;
static uint8_t     phones = 0;

EXPORT(board_network) void boardNetwork(const char* name, const char* password, int signal) { around.push_back({ name, password, signal }); }
EXPORT(board_networks_clear) void boardNetworksClear() { around.clear(); }

static const Network* joined() {
    if (radioMode != WIFI_STA && radioMode != WIFI_AP_STA) return nullptr;
    if (joinName.empty() || now < joinReady) return nullptr;
    for (const Network& network : around) if (network.name == joinName && network.password == joinPassword) return &network;
    return nullptr;
}

WiFiClass WiFi;
bool WiFiClass::mode(wifi_mode_t mode) {
    radioMode = mode;
    if (mode == WIFI_OFF) scanning = scanned = false;
    return true;
}
void WiFiClass::begin(const char* ssid, const char* password) { joinName = ssid; joinPassword = password ? password : ""; joinReady = now + 1300 * MS; }
bool WiFiClass::disconnect(bool, bool) { joinName.clear(); return true; }
wl_status_t WiFiClass::status() { return joined() ? WL_CONNECTED : WL_DISCONNECTED; }
IPAddress   WiFiClass::localIP() { return joined() ? IPAddress { { 192, 168, 1, 73 } } : IPAddress { { 0, 0, 0, 0 } }; }
String      WiFiClass::SSID() { return joined() ? String(joinName) : String(); }
int32_t     WiFiClass::RSSI() { return joined() ? joined()->signal + (int)lround(3 * sin(now / 4e9)) : 0; }

int16_t WiFiClass::scanNetworks(bool background) {
    if (radioMode != WIFI_STA && radioMode != WIFI_AP_STA) return WIFI_SCAN_FAILED;
    scanning  = true;
    scanned   = false;
    scanReady = now + 2200 * MS;
    if (!background) delay(2200);
    return scanComplete();
}
int16_t WiFiClass::scanComplete() {
    if (scanning && now >= scanReady) {
        scanning = false;
        scanned  = true;
        found    = around;
        std::sort(found.begin(), found.end(), [](const Network& a, const Network& b) { return a.signal > b.signal; });
    }
    return scanning ? WIFI_SCAN_RUNNING : scanned ? (int16_t)found.size() : WIFI_SCAN_FAILED;
}
void             WiFiClass::scanDelete() { scanned = false; found.clear(); }
String           WiFiClass::SSID(uint8_t i) { return i < found.size() ? String(found[i].name) : String(); }
int32_t          WiFiClass::RSSI(uint8_t i) { return i < found.size() ? found[i].signal : 0; }
wifi_auth_mode_t WiFiClass::encryptionType(uint8_t i) { return i < found.size() && found[i].password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK; }

bool WiFiClass::softAP(const char*, const char* password) { hotspot = true; hotspotPassword = password; phones = 0; return strlen(password) >= 8; }
bool WiFiClass::softAPdisconnect(bool) { hotspot = false; phones = 0; return true; }
uint8_t WiFiClass::softAPgetStationNum() { return hotspot ? phones : 0; }

EXPORT(board_phone_join) bool boardPhoneJoin(const char* password) {
    if (!hotspot || hotspotPassword != password) return false;
    phones = 1;
    return true;
}
EXPORT(board_hotspot) bool boardHotspot() {                  // the password lands in the result
    if (hotspot) result = hotspotPassword;
    return hotspot;
}

// ---- Web, both directions --------------------------------------------------------

int    HTTPClient::GET() { result.clear(); return joined() ? hostGet(_url.c_str(), _url.length()) : -1; }
String HTTPClient::getString() { return String(result); }

static WebServer*  openServer = nullptr;
static bool        requestWaits = false;
static std::string requestPath, requestBody, answerHeaders;
static HTTPMethod  requestMethod;
static int         answerStatus = 0;

void WebServer::begin() { openServer = this; }
void WebServer::stop() { openServer = nullptr; requestWaits = false; }
void WebServer::sendHeader(const char* name, const String& value) { answerHeaders += std::string(name) + ": " + value.c_str() + "\n"; }
void WebServer::send(int status, const char* type, const char* body) {
    sendHeader("Content-Type", type);
    answerStatus = status;
    result       = answerHeaders + "\n" + body;
}

static std::string decode(const std::string& text) {
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '+') out += ' ';
        else if (text[i] == '%' && i + 2 < text.size()) { out += (char)strtol(text.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
        else out += text[i];
    }
    return out;
}

void WebServer::handleClient() {
    if (!requestWaits || openServer != this) return;
    requestWaits = false;
    answerHeaders.clear();
    _arguments.clear();
    for (size_t from = 0; from < requestBody.size();) {
        const size_t end = std::min(requestBody.find('&', from), requestBody.size());
        const std::string pair = requestBody.substr(from, end - from);
        const size_t sign = pair.find('=');
        if (sign != std::string::npos) _arguments[decode(pair.substr(0, sign))] = decode(pair.substr(sign + 1));
        from = end + 1;
    }
    for (const Route& route : _routes) if (route.path == requestPath && route.method == requestMethod) return route.handler();
    if (_notFound) _notFound();
}

// Only a phone that has joined the hotspot reaches the web server. The answer comes with a later board_run().
EXPORT(board_request) bool boardRequest(bool post, const char* path, const char* body) {
    if (!openServer || !hotspot || !phones) return false;
    requestMethod = post ? HTTP_POST : HTTP_GET;
    requestPath   = path;
    requestBody   = body;
    requestWaits  = true;
    answerStatus  = 0;
    return true;
}
EXPORT(board_answer) int boardAnswer() { return answerStatus; }

// ---- For tests -------------------------------------------------------------------
// Draws a text with the firmware's own fonts, so that a test can look for it on the screen.
// The result is the width, the height and one byte per pixel.

EXPORT(board_text) void boardText(const char* text, int font) {
    static TFT_eSPI tft;
    TFT_eSprite     canvas(&tft);
    const int       width = tft.textWidth(text, font), height = tft.fontHeight(font);
    canvas.setColorDepth(8);
    canvas.createSprite(width, height);
    canvas.setTextColor(TFT_WHITE);
    canvas.drawString(text, 0, 0, font);
    result.assign({ (char)width, (char)height });
    for (int i = 0; i < width * height; i++) result += (char)(canvas.readPixel(i % width, i / width) ? 1 : 0);
}
