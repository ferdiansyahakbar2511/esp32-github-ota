# esp32-github-ota

[![Build and Publish Firmware](https://github.com/ferdiansyahakbar2511/esp32-github-ota/actions/workflows/build-and-publish.yml/badge.svg)](https://github.com/ferdiansyahakbar2511/esp32-github-ota/actions/workflows/build-and-publish.yml)

A self-contained, working reference for automating ESP32 firmware
deployment through GitHub: a device-side library that checks GitHub for a
newer firmware build and updates itself over the air (OTA), paired with a
GitHub Actions pipeline that builds and publishes each release
automatically.

This repository is meant to be read end-to-end as a fundamental example of
"firmware CI/CD over GitHub" - fork it, push a version tag, and watch the
Actions tab compile a real `.bin` and publish it, exactly as a fleet of
real devices would consume it. See [How this repository works](#how-this-repository-works)
below, and [`docs/deployment-guide.md`](docs/deployment-guide.md) for the
full pipeline diagram.

Extracted and generalized from the OTA mechanism originally built for the
[SiJaga fall-detection wearable](https://github.com/ferdiansyahakbar2511/fall_detection_sijaga)
project.

## Two ways to use this repository

**1. As a self-contained demo (what this repo does to itself)**

Everything needed to see the full loop working lives right here:
`examples/BasicUsage` is the "firmware" this repo builds, and
`.github/workflows/build-and-publish.yml` compiles and publishes it to
`dist/` in this same repository on every version tag. No external project
or second repo is required to see the pipeline run end-to-end - that's
intentional, so anyone opening this repo can understand the mechanism by
reading it, not by assembling multiple repos first.

**2. Reusing `GithubOTA` in your own firmware project**

The `GithubOTA` class in `src/` has no dependency on the example or the
workflow - it's a plain Arduino library. To use it in a real project:

1. Install this repo as a library in your Arduino `libraries/` folder
   (see [Installation](#installation)) and `#include <GithubOTA.h>` in
   your own sketch.
2. **Copy** `.github/workflows/build-and-publish.yml` into *your firmware
   project's own repository* (not the installed library copy - editing the
   file inside your `libraries/` folder does nothing, since GitHub Actions
   only runs against a repo you push tags to). Point the compile step at
   your sketch's path instead of `examples/BasicUsage`.
3. Point `VERSION_URL` / `FIRMWARE_URL` in your sketch at *your own
   repo's* `dist/version.txt` and `dist/firmware.bin`, not this repo's.

In short: the library (`src/`) travels with your project via install; the
workflow (`.github/workflows/`) is a template you copy and adapt per
project, because each firmware project has its own sketch, its own repo,
and its own devices polling it.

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

See [`examples/BasicUsage`](examples/BasicUsage) for a complete sketch -
this is the exact sketch that `build-and-publish.yml` compiles and
publishes for this repository's own demo pipeline.

## How this repository works

```
 you                  GitHub Actions (this repo)      dist/ (this repo)         a device running
 ---                  ---------------------------      -----------------         examples/BasicUsage
 git tag v1.0.1  -->   compile examples/BasicUsage -->  firmware.bin        <--  periodic GET
   push tag             write dist/*.*                  version.txt              version.txt
                                                                                        |
                                                                                  version changed?
                                                                                        |
                                                                                  GET firmware.bin,
                                                                                  flash, reboot
```

Try it yourself: fork this repo, push a tag like `v1.0.1`, and check the
**Actions** tab - you'll see `build-and-publish.yml` run, and
`dist/firmware.bin` / `dist/version.txt` appear in the repo afterward.
That's the entire mechanism a real device polls.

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
