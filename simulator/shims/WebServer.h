#pragma once
// WebServer.h of the simulator: requests come from the page or test that runs the board.
#include <WiFi.h>
#include <map>
#include <vector>

enum HTTPMethod { HTTP_GET, HTTP_POST };

class WebServer {
public:
    typedef std::function<void()> Handler;
    explicit WebServer(int = 80) {}
    void   on(const char* path, HTTPMethod method, Handler handler) { _routes.push_back({ path, method, handler }); }
    void   onNotFound(Handler handler) { _notFound = handler; }
    void   begin();
    void   stop();
    void   handleClient();
    String arg(const char* name) { return _arguments[name].c_str(); }
    void   sendHeader(const char* name, const String& value);
    void   send(int status, const char* type, const char* body);
    void   send(int status, const char* type, const String& body) { send(status, type, body.c_str()); }
private:
    struct Route { std::string path; HTTPMethod method; Handler handler; };
    std::vector<Route>                 _routes;
    std::map<std::string, std::string> _arguments;
    Handler                            _notFound;
};
