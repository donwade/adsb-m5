#include "AircraftManager.h"

constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);

#include <ArduinoJson.h>

// set defaults without going thru webconfig page.

#ifdef xLONGITUDE
	#define DEFAULT_LONG xLONGITUDE
#else
	#define DEFAULT_LONG ""
#endif

#ifdef xLATITUDE
	#define DEFAULT_LAT xLONGITUDE
#else
	#define DEFAULT_LAT ""
#endif


void AircraftManager::Initialise()
{
    // get centre point + radius
    lat = configServer.GetStoredString("latitude", xLATITUDE).toDouble();
    lon = configServer.GetStoredString("longitude", xLONGITUDE).toDouble();
    rad = configServer.GetStoredString("radius",".1").toDouble();

    // configuration
    const String renderText = configServer.GetStoredString("infotext", "true");
    const String renderTris = configServer.GetStoredString("triangle", "false");
    if (!renderText.isEmpty()) displayInfoText = renderText == "true" ? true : false;
    if (!renderTris.isEmpty()) displayTriangles = renderTris == "true" ? true : false;

    // calculate how often we can call OpenSky API before being rate limited
    constexpr int MS_PER_DAY = 24 * 60 * 60 * 1000;
    constexpr int ANONYMOUS_TOKENS_PER_DAY = 400;
    constexpr int AUTHED_TOKENS_PER_DAY = 4000;
    constexpr int TOKEN_BUFFER = 3;
    int dailyRequestBudget = ANONYMOUS_TOKENS_PER_DAY - TOKEN_BUFFER; // non-authed tokens minus buffer

    const String token = authHandler.GetValidToken(configServer.GetStoredString("opensky-id", OPENSKY_CLIENTID), configServer.GetStoredString("opensky-secret", OPENSKY_SECRET));
    if (!token.isEmpty())
        dailyRequestBudget = AUTHED_TOKENS_PER_DAY - TOKEN_BUFFER; // authed tokens minus buffer

    fetchInterval = MS_PER_DAY / dailyRequestBudget;
}

void AircraftManager::Update()
{
    unsigned long now = millis();

    // fetch cycle
    if (now - lastFetch >= fetchInterval) {
        lastFetch = now;

        // auth
        const String token = authHandler.GetValidToken(
            configServer.GetStoredString("opensky-id", OPENSKY_CLIENTID),
            configServer.GetStoredString("opensky-secret", OPENSKY_SECRET)
        );

        std::vector<std::pair<String, String>> headers = {};
        if (!token.isEmpty()) headers.push_back({ "Authorization", "Bearer " + token });

        // request
        HttpResult result = http.Get(
            "https://opensky-network.org/api/states/all",
            {
              {"lamin", String(lat - rad)},
              {"lamax", String(lat + rad)},
              {"lomin", String(lon - rad)},
              {"lomax", String(lon + rad)}
            },
            headers
        );

        // If request failed, skip this update
        if (!result.success) {
            Serial.print("[WARN] OpenSky API request failed: ");
            Serial.println(result.errorMessage);
            return;
        }

        // track
        JsonDocument doc;
        deserializeJson(doc, result.response);
        auto aircraft = JsonParser::ParseArray<Aircraft>(doc["states"]);
        now = millis(); // override with post-parse timestamp

        for (auto& ac : aircraft) {
            auto it = trackedAircraft.find(ac.icao24);
            if (it == trackedAircraft.end())
                trackedAircraft.emplace(ac.icao24, TrackedAircraft{ ac, now });
            else
                it->second.Update(ac, now);
        }

        // remove any planes that disappeared from the feed
        for (auto it = trackedAircraft.begin(); it != trackedAircraft.end(); ) {
            bool aircraftPresent = std::any_of(aircraft.begin(), aircraft.end(), [&](const Aircraft& ac) { return ac.icao24 == it->first; });
            if (!aircraftPresent)
                it = trackedAircraft.erase(it);
            else
                ++it;
        }
    }
}

void AircraftManager::Draw(LGFX_Sprite& backbuffer)
{
    DrawRadarCircles(backbuffer);

	uint16_t active = 0;

//	float homeLatitude = std::stof(prefs.getString("latitude", DEFAULT_LAT));/
//	float homeLongitude = std::stof(prefs.getString("longitude", DEFAULT_LONG));
	
    for (auto& [icao, tracked] : trackedAircraft) {
        if (tracked.state.onGround) continue;

		active++;
        tracked.Tick();
        auto [predLat, predLon] = tracked.GetDisplayPosition();
        auto [x, y] = ProjectCoordinateToScreen(predLat, predLon);

        if (displayInfoText)
            DrawAircraftInfo(backbuffer, x, y, tracked);

        if (displayTriangles)
            DrawAircraftIcon(backbuffer, x, y, tracked);
        else
            backbuffer.fillCircle(x, y, 3, lgfx::color888(0, 255, 0));
    }
    activePlaneCnt = active;
    
}

void AircraftManager::DrawRadarCircles(LGFX_Sprite& backbuffer) const
{
    constexpr int CENTRE = SCREEN_SIZE_DIV_2 - 1;
    constexpr int OUTER = SCREEN_SIZE_DIV_2 - 1;
    constexpr int RING_THICKNESS = 1; // px, increase for thicker range rings

    auto drawRing = [&](int radius, uint32_t color) {
        const int inner = std::max(0, radius - RING_THICKNESS);
        backbuffer.fillArc(CENTRE, CENTRE, inner, radius, 0, 360, color);
    };

    drawRing(OUTER, lgfx::color888(0, 200, 0));
    drawRing((OUTER / 3) * 2, lgfx::color888(0, 64, 0));
    drawRing(OUTER / 3, lgfx::color888(0, 32, 0));
}

std::pair<int, int> AircraftManager::ProjectCoordinateToScreen(float predLat, float predLon) const
{
    const float dLon = predLon - lon;
    const float dLat = predLat - lat;

    const float normLon = (dLon + rad) / (2.0f * rad);
    const float normLat = (dLat + rad) / (2.0f * rad);

    const int x = static_cast<int>(normLon * SCREEN_SIZE);
    const int y = static_cast<int>(SCREEN_SIZE - (normLat * SCREEN_SIZE));

    return { x, y };
}

void AircraftManager::DrawAircraftInfo(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const
{
    const int lineHeight = tft.fontHeight() + 1;

    backbuffer.setTextSize(1);
    backbuffer.setTextColor(lgfx::color888(0, 128, 0));
    backbuffer.drawString(tracked.state.callsign, x + 5, y + 5);
    backbuffer.drawString(String((int)(tracked.state.velocity * 2.23694)) + " mph", x + 5, y + 5 + lineHeight);
    float altFeet = tracked.state.baroAltitude * 3.281;
    if (altFeet < 10000)
		backbuffer.setTextColor(lgfx::color888(0, 128, 128));
	else if (altFeet < 25000)
		backbuffer.setTextColor(lgfx::color888(0, 128, 0));
	else 	
		backbuffer.setTextColor(lgfx::color888(128, 0, 0));
    backbuffer.drawString(String((int)altFeet) + " ft", x + 5, y + 5 + lineHeight * 2);
}

void AircraftManager::DrawAircraftIcon(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const
{
    // normalise heading into [0, 360)
    float heading = fmodf(tracked.state.trueTrack, 360.0f);
    if (heading < 0) heading += 360.0f;

    // bucket into one of 4 cardinal directions (90 degree quadrants, centred on N/E/S/W)
    const uint16_t* icon;
    if (heading >= 315.0f || heading < 45.0f)
        icon = planeUp;
    else if (heading < 135.0f)
        icon = planeRight;
    else if (heading < 225.0f)
        icon = planeDown;
    else
        icon = planeLeft;

    constexpr int HALF = PLANE_ICON_SIZE / 2;

    backbuffer.setSwapBytes(true);
    backbuffer.pushImage(x - HALF, y - HALF, PLANE_ICON_SIZE, PLANE_ICON_SIZE, icon, PLANE_ICON_TRANSPARENT);
    backbuffer.setSwapBytes(false);
}
