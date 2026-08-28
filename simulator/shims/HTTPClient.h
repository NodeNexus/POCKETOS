#pragma once
#include <Arduino.h>

#define HTTP_CODE_OK 200

class WiFiClient;

class HTTPClient {
public:
    void   setConnectTimeout(int32_t) {}
    void   setTimeout(uint16_t) {}
    bool   begin(WiFiClient&, const String& url) { _url = url; return url.startsWith("http://"); }
    int    GET();
    String getString();
    void   end() {}
private:
    String _url;
};
