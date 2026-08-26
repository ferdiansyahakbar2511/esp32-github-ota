/**
 * GithubOTA.h
 *
 * A lightweight ESP32 library for checking and applying firmware updates
 * hosted on GitHub via raw.githubusercontent.com URLs.
 *
 * Extracted and generalized from the OTA update mechanism originally built
 * for the SiJaga fall-detection wearable project:
 * https://github.com/ferdiansyahakbar2511/fall_detection_sijaga
 *
 * How it works:
 *   1. Your firmware repository publishes two files on a branch (e.g. `main`):
 *        - version.txt   a single line containing the latest firmware version
 *        - firmware.bin  the compiled binary for that version
 *   2. The device periodically fetches version.txt and compares it against
 *      the version baked into the currently running firmware.
 *   3. If the versions differ, the device downloads firmware.bin and flashes
 *      it via the ESP32 Update API, then reboots into the new firmware.
 *
 * See .github/workflows/build-and-publish.yml for a reference CI pipeline
 * that automates step 1 (compile + publish) whenever a new version tag is
 * pushed to this repository.
 *
 * License: MIT
 */
#pragma once

#include <Arduino.h>

class GithubOTA {
  public:
    /**
     * @param versionUrl      Raw URL to the version.txt file in your firmware repo.
     * @param firmwareUrl     Raw URL to the firmware.bin file in your firmware repo.
     * @param currentVersion  Version string baked into the current build.
     */
    GithubOTA(const char* versionUrl, const char* firmwareUrl, const char* currentVersion);

    /**
     * Fetches version.txt and compares it against currentVersion. If a newer
     * version is published, downloads and flashes firmware.bin, then reboots
     * the device on success.
     *
     * Safe to call repeatedly (e.g. from a heartbeat loop) - it is a no-op
     * whenever the device is already up to date.
     *
     * @return true if an update was found and successfully written.
     *         Note: on success the device reboots via ESP.restart(), so in
     *         practice this call does not return in that case.
     */
    bool checkAndUpdate();

    /**
     * Fetches version.txt only, without downloading or flashing firmware.
     * Useful if you want custom logic before deciding to update.
     *
     * @param latestVersion  Out parameter, filled with the fetched version string.
     * @return true if the version check request succeeded.
     */
    bool checkForUpdate(String& latestVersion);

  private:
    const char* _versionUrl;
    const char* _firmwareUrl;
    const char* _currentVersion;

    bool performUpdate(const String& firmwareUrl);
};
