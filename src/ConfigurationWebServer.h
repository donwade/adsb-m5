#pragma once

#include <ESPAsyncWebServer.h>
#include <NewPreferences.h>

class ConfigurationWebServer {
private:
    AsyncWebServer server;
    NewPreferences prefs;

public:
    ConfigurationWebServer() : server(80), prefs() {}
    ConfigurationWebServer(int port) : server(port), prefs() {}
    float homeLatitude;
    float homeLongitude;

    void Initialise();
    [[nodiscard]] const String GetStoredString(const char* key, const char* backup = NULL);
};
