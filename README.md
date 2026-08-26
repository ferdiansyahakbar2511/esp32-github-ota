# esp32-github-ota

A lightweight ESP32 library that lets a device check GitHub for a newer
firmware build and update itself over the air (OTA) - paired with a
reference GitHub Actions pipeline that automates the "publish" side of
that flow.

Extracted and generalized from the OTA mechanism originally built for the
[SiJaga fall-detection wearable](https://github.com/ferdiansyahakbar2511/fall_detection_sijaga)
project, so it can be reused in any ESP32 project without pulling in
SiJaga's sensors, ML model, or Firebase integration.

## How it works

Your firmware repository publishes two files on a branch (`main` by
default):

| File               | Contents                                    |
|--------------------|----------------------------------------------|
| `dist/version.txt` | A single line with the latest firmware version |
| `dist/firmware.bin`| The compiled binary for that version          |

Each device periodically fetches `version.txt` and compares it against the
version compiled into its currently running firmware. If they differ, the
device downloads `firmware.bin` and flashes it using the ESP32 `Update`
API, then reboots into the new build.

The included [`build-and-publish.yml`](.github/workflows/build-and-publish.yml)
workflow automates the publishing side: pushing a version tag compiles the
firmware and commits the two files above automatically, so a normal
`git push` is all it takes to roll out an update fleet-wide. See
[`docs/deployment-guide.md`](docs/deployment-guide.md) for the full
pipeline diagram and setup steps.

## Installation

**Arduino IDE**

1. Download this repository as a ZIP (`Code` -> `Download ZIP`).
2. In the Arduino IDE: `Sketch` -> `Include Library` -> `Add .ZIP Library...`
   and select the downloaded file.

**Manual**

Clone or copy this repository into your Arduino `libraries/` folder:

```bash
cd ~/Documents/Arduino/libraries
git clone https://github.com/ferdiansyahakbar2511/esp32-github-ota.git
```

## Usage

```cpp
#include <WiFi.h>
#include "GithubOTA.h"

#define CURRENT_VERSION "1.0.0"
#define VERSION_URL  "https://raw.githubusercontent.com/<user>/<repo>/main/dist/version.txt"
#define FIRMWARE_URL "https://raw.githubusercontent.com/<user>/<repo>/main/dist/firmware.bin"

GithubOTA ota(VERSION_URL, FIRMWARE_URL, CURRENT_VERSION);

void setup() {
  Serial.begin(115200);
  WiFi.begin("your-ssid", "your-password");
  while (WiFi.status() != WL_CONNECTED) delay(500);

  ota.checkAndUpdate(); // check once at startup
}

void loop() {
  // call ota.checkAndUpdate() again on whatever schedule fits your
  // application - e.g. from a periodic heartbeat
}
```

See [`examples/BasicUsage`](examples/BasicUsage) for a complete sketch.

## API

```cpp
GithubOTA(const char* versionUrl, const char* firmwareUrl, const char* currentVersion);

bool checkAndUpdate();
bool checkForUpdate(String& latestVersion);
```

- `checkAndUpdate()` - fetches `version.txt`, and if it differs from
  `currentVersion`, downloads and flashes `firmware.bin`, then reboots on
  success. Safe to call repeatedly; it's a no-op when already up to date.
- `checkForUpdate(latestVersion)` - fetches `version.txt` only, without
  downloading or flashing anything. Useful if you want custom logic (e.g.
  prompting the user, or scheduling the update for a maintenance window)
  before deciding to update.

## Project structure

```
esp32-github-ota/
├── src/
│   ├── GithubOTA.h          # Library interface
│   └── GithubOTA.cpp        # Library implementation
├── examples/
│   └── BasicUsage/
│       └── BasicUsage.ino   # Minimal usage example
├── docs/
│   └── deployment-guide.md  # Full auto-deployment pipeline explanation
├── .github/
│   └── workflows/
│       └── build-and-publish.yml  # CI: compile + publish on tag push
├── library.properties        # Arduino library manifest
├── LICENSE
└── README.md
```

## Origin

This library is a focused extraction of the OTA update logic
(`perform_ota_check` / `perform_update`) from the SiJaga fall-detection
wearable's main sketch, generalized into a standalone, reusable class with
no dependency on SiJaga's sensors, ML inference, or Firebase integration.

## License

MIT - see [LICENSE](LICENSE).
