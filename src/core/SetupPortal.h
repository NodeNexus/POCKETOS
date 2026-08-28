#pragma once
// SetupPortal.h: lets a phone set up PocketOS.
//
// The board opens its own Wi-Fi with a new password each time. A phone that joins gets one page with
// the networks around, a field for the password, the place for weather and clock, and the address of
// a Raspberry Pi to watch. Only a phone that can see the PocketOS screen knows the password.

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>

class SetupPortal {
public:
    static SetupPortal& instance();

    void start();
    void stop();
    void update();                      // call in every loop while the setup screen is open

    const char* getPassword() const { return _password; }
    bool        isPhoneConnected() const;
    bool        isDone() const;         // the page was saved and the phone has got its answer

private:
    SetupPortal() = default;
    void sendState();
    void save();

    WebServer _server { 80 };
    DNSServer _dns;
    bool      _routesReady = false;
    char      _password[9] = "";
    uint32_t  _savedAt     = 0;
};
