#pragma once
#include <M5Unified.h>

#include <map>

#include "models/TrackedAircraft.h"
#include "ConfigurationWebServer.h"
#include "OpenSkyAuthTokenHandler.h"
//#include "LGFX.h"
#include "PlaneIcons.h"

class AircraftManager
{
private:
    double lat = 0.0;
    double lon = 0.0;
    double rad = 0.2;

    std::map<String, TrackedAircraft> trackedAircraft;

    bool displayInfoText = true;
    bool displayTriangles = true;

    unsigned long fetchInterval = 0;
    unsigned long lastFetch = 999999;

    ConfigurationWebServer& configServer;
    OpenSkyAuthTokenHandler& authHandler;
    HttpRequestManager& http;
    M5GFX& tft;

    void DrawRadarCircles(LGFX_Sprite& backbuffer) const;
    std::pair<int, int> ProjectCoordinateToScreen(float predLat, float predLon) const;
    void DrawAircraftInfo(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;
    void DrawAircraftIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;

public:
    AircraftManager(ConfigurationWebServer& config, OpenSkyAuthTokenHandler& auth, HttpRequestManager& httpManager, M5GFX& tftGfx)
        : configServer(config), authHandler(auth), http(httpManager), tft(tftGfx)
    {
    }
    ~AircraftManager() = default;

    uint16_t activePlaneCnt = 0;

    void Initialise();
    void Update();
    void Draw(LGFX_Sprite& backbuffer);
};

//------------------------------------------------------------------------------
// set defaults without going thru webconfig page.

#ifdef GPS_LNG
	#define DEFAULT_LONG GPS_LNG
#else
	#define DEFAULT_LONG ""
#endif

#ifdef GPS_LAT
	#define DEFAULT_LAT GPS_LNG
#else
	#define DEFAULT_LAT ""
#endif

#ifdef GPS_NAME
	#define DEFAULT_NAME GPS_NAME
#else
	#define DEFAULT_NAME "unknown"
#endif


