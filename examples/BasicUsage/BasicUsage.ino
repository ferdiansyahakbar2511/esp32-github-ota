/**
 * BasicUsage.ino
 *
 * Minimal example: connect to WiFi, then periodically check GitHub for a
 * newer firmware version and apply it automatically over OTA.
 *
 * Companion auto-deployment pipeline:
 *   See ../../.github/workflows/build-and-publish.yml - pushing a version
 *   tag (e.g. v1.0.1) to this repository compiles this sketch and publishes
 *   dist/firmware.bin + dist/version.txt to the `main` branch automatically.
 *   Any device running GithubOTA then picks up the new build on its next
 *   check, with no manual flashing required.
 */
#include <WiFi.h>
#include "GithubOTA.h"

#define WIFI_SSID     "your-ssid"
#define WIFI_PASSWORD "your-password"

#define CURRENT_VERSION "1.0.0"
#define VERSION_URL  "https://raw.githubusercontent.com/<your-username>/<your-firmware-repo>/main/dist/version.txt"
#define FIRMWARE_URL "https://raw.githubusercontent.com/<your-username>/<your-firmware-repo>/main/dist/firmware.bin"

GithubOTA ota(VERSION_URL, FIRMWARE_URL, CURRENT_VERSION);

unsigned long lastCheck = 0;
const unsigned long CHECK_INTERVAL_MS = 2UL * 60UL * 60UL * 1000UL; // 2 hours

void setup() {
  Serial.begin(115200);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected.");

  // Check for a firmware update once at startup.
  ota.checkAndUpdate();
}

void loop() {
  if (millis() - lastCheck >= CHECK_INTERVAL_MS) {
    lastCheck = millis();
    ota.checkAndUpdate();
  }

  // ... rest of your application logic ...
}
