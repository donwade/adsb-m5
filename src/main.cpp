#define LGFX_USE_V1
#include <M5Unified.h>

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>

//#include "LGFX.h"
#include "M5GFX.h"

#include "WiFiManagerHelpers.h"
#include "ConfigurationWebServer.h"
#include "HttpRequestManager.h"
#include "OpenSkyAuthTokenHandler.h"
#include "AircraftManager.h"
#include "DrawHelpers.h"
#include "models/Aircraft.h"
#include "models/TrackedAircraft.h"


constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);

M5GFX tft;
LGFX_Sprite backbuffer(&tft);

WiFiManager wm;
ConfigurationWebServer configServer;
HttpRequestManager http;
OpenSkyAuthTokenHandler authHandler(http);

AircraftManager aircraftManager(configServer, authHandler, http, tft);


void setup()
{
  M5.begin();
  M5.Lcd.getRotation();
  
  Serial.begin(115200);
  delay(1000); // avoids immediate serial output being cut off - uncomment if needed

  esp_log_level_set("wifi", ESP_LOG_WARN);


  // initialise LGFX + screen
  tft.init();
  tft.setRotation(2); // portrait, flipped 180
  
  backbuffer.setColorDepth(8);
  backbuffer.createSprite(SCREEN_SIZE, SCREEN_SIZE);

  // establish WiFi connection
  tft.fillScreen(lgfx::color888(0, 0, 0));
  tft.setTextColor(lgfx::color888(0, 255, 0));
  tft.drawCentreString("Connecting to WiFi...", tft.width() / 2, tft.height() / 2);

  WiFiManagerHelpers::ConfigureWiFiManager(wm, tft);
  wm.autoConnect(WiFiManagerHelpers::WiFiManagerName);

  // begin background server for configuration
  configServer.Initialise();

  // initialise aircraft manager
  aircraftManager.Initialise();

  // static chrome: drawn once, the radar square repaints on top of it each frame
  tft.fillScreen(lgfx::color888(0, 0, 0));
  tft.setTextColor(lgfx::color888(0, 255, 0));
  tft.setTextSize(2);
  tft.drawCentreString("Flight Tracker", tft.width() / 2, 8);

  tft.setTextColor(lgfx::color888(255, 255, 0));
  tft.setTextSize(2);
   //tft.drawCentreString("Credit: Anthony Sturdy", tft.width() / 2, tft.height() - 14);
  tft.drawCentreString(DEFAULT_NAME, tft.width() / 2, tft.height() - 14);

  tft.setTextSize(1);
}

void loop()
{
  aircraftManager.Update();

  // draw cycle
  backbuffer.fillScreen(lgfx::color888(0, 0, 0));

  String renderScanlines = configServer.GetStoredString("scanline","true");
  if (renderScanlines.isEmpty() || renderScanlines == "true") {
        DrawScanLines(backbuffer,
      SCREEN_SIZE_DIV_2 - 1,
      SCREEN_SIZE_DIV_2 - 1,
      SCREEN_SIZE_DIV_2 - 1 + (std::cos(millis() / 3000.0f) * SCREEN_SIZE_DIV_2),
      SCREEN_SIZE_DIV_2 - 1 + (std::sin(millis() / 3000.0f) * SCREEN_SIZE_DIV_2),
      20, 128, 5, 1, SCREEN_SIZE_DIV_2 - 1 // last arg clamps the trail to the outer ring's radius
    );
  }

  aircraftManager.Draw(backbuffer);

  // radar square is centred horizontally; sits below the title (Flight Tracker / Credit
  // text are drawn once in setup() and live outside this sprite, so they aren't overwritten)
  const int xOffset = (tft.width() - SCREEN_SIZE) / 2;
  const int yOffset = 34;
  backbuffer.pushSprite(xOffset, yOffset);
}

