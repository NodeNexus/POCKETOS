#pragma once
// HttpFetch.h: reads one web address in the background, so the buttons and the picture keep going.
//
//   fetch.start("http://…");
//   if (fetch.finished()) { use fetch.status and fetch.body }      // in every loop
//
// The object has to stay in memory while a request runs. PocketOS only uses static ones.

#include <Arduino.h>
#include <atomic>

class HttpFetch {
public:
    bool start(const String& url);      // false while an older request is still running
    bool busy() const { return _state == RUNNING; }
    bool finished();                    // true once per request

    int    status = 0;                  // 200 is good; negative means there was no answer
    String body;

private:
    enum : uint8_t { FREE, RUNNING, DONE };
    static void task(void* self);
    void run();

    String               _url;
    std::atomic<uint8_t> _state { FREE };
};
