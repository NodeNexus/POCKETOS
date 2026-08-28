#include "src/core/HttpFetch.h"
#include "src/debug.h"
#include "src/system_config.h"
#include <HTTPClient.h>
#include <WiFi.h>

bool HttpFetch::start(const String& url) {
    if (busy()) return false;
    _url   = url;
    status = 0;
    body   = "";
    _state = RUNNING;
    if (xTaskCreate(task, "fetch", 8192, this, 1, nullptr) != pdPASS) {
        status = -1;
        _state = DONE;
    }
    return true;
}

bool HttpFetch::finished() {
    if (_state != DONE) return false;
    _state = FREE;
    return true;
}

void HttpFetch::task(void* self) {
    static_cast<HttpFetch*>(self)->run();
    vTaskDelete(nullptr);
}

void HttpFetch::run() {
    {
        WiFiClient client;
        HTTPClient http;
        http.setConnectTimeout(HTTP_TIMEOUT_MS);
        http.setTimeout(HTTP_TIMEOUT_MS);
        if (http.begin(client, _url)) {
            status = http.GET();
            if (status == HTTP_CODE_OK) body = http.getString();
            http.end();
        } else {
            status = -1;
        }
    }
    LOG_INFO("GET %s: %d", _url.c_str(), status);
    _state = DONE;
}
