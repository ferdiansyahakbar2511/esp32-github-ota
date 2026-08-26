/**
 * GithubOTA.cpp
 *
 * Implementation of the GithubOTA class. See GithubOTA.h for usage notes.
 */
#include "GithubOTA.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>

GithubOTA::GithubOTA(const char* versionUrl, const char* firmwareUrl, const char* currentVersion)
  : _versionUrl(versionUrl), _firmwareUrl(firmwareUrl), _currentVersion(currentVersion) {}

bool GithubOTA::checkForUpdate(String& latestVersion) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[GithubOTA] WiFi not connected, skipping version check.");
    return false;
  }

  HTTPClient http;
  http.begin(_versionUrl);
  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[GithubOTA] Failed to fetch version.txt (HTTP %d): %s\n",
                  httpCode, http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }

  latestVersion = http.getString();
  latestVersion.trim();
  http.end();
  return true;
}

bool GithubOTA::performUpdate(const String& firmwareUrl) {
  Serial.print("[GithubOTA] Downloading firmware from: ");
  Serial.println(firmwareUrl);

  HTTPClient http;
  http.begin(firmwareUrl);
  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[GithubOTA] Download failed (HTTP %d): %s\n",
                  httpCode, http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }

  int contentLength = http.getSize();
  if (!Update.begin(contentLength)) {
    Serial.println("[GithubOTA] Not enough space to begin OTA update.");
    Update.printError(Serial);
    http.end();
    return false;
  }

  WiFiClient& stream = http.getStream();
  size_t written = Update.writeStream(stream);

  if (written != (size_t)contentLength) {
    Serial.printf("[GithubOTA] Incomplete write: %u/%d bytes.\n", (unsigned)written, contentLength);
    http.end();
    return false;
  }

  if (!Update.end()) {
    Serial.println("[GithubOTA] Update.end() failed.");
    Update.printError(Serial);
    http.end();
    return false;
  }

  http.end();

  if (Update.isFinished()) {
    Serial.println("[GithubOTA] Update successful. Rebooting...");
    ESP.restart();
    return true; // unreachable after restart, kept here for clarity
  }

  Serial.println("[GithubOTA] Update did not finish cleanly.");
  return false;
}

bool GithubOTA::checkAndUpdate() {
  String latestVersion;
  if (!checkForUpdate(latestVersion)) {
    return false;
  }

  Serial.printf("[GithubOTA] Current version: %s | Latest version: %s\n",
                _currentVersion, latestVersion.c_str());

  if (latestVersion.equals(_currentVersion)) {
    Serial.println("[GithubOTA] Firmware is already up to date.");
    return false;
  }

  Serial.println("[GithubOTA] New version available. Starting update...");
  return performUpdate(_firmwareUrl);
}
