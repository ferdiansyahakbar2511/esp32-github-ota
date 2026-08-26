# Auto-Deployment Guide

This document explains how the two halves of this project fit together:
the **device-side OTA client** (`src/GithubOTA.h`) and the **CI publishing
pipeline** (`.github/workflows/build-and-publish.yml`).

## The deployment model

```
 developer            GitHub Actions              GitHub (main branch)         ESP32 device
 ---------            --------------              ---------------------        ------------
 git push v1.0.1  -->  compile sketch        -->   dist/firmware.bin      <--   periodic GET
   (tag)                write dist/*.*             dist/version.txt            version.txt
                                                                                       |
                                                                                 version changed?
                                                                                       |
                                                                                 GET firmware.bin
                                                                                       |
                                                                                 flash + reboot
```

1. You push a tag such as `v1.0.1` (or trigger the workflow manually).
2. GitHub Actions compiles the firmware with `arduino-cli` and writes
   `dist/firmware.bin` and `dist/version.txt` back to the `main` branch.
3. Every device in the field, running `GithubOTA::checkAndUpdate()`, fetches
   `dist/version.txt` on its own schedule (e.g. a periodic heartbeat).
4. If the fetched version differs from the version compiled into the running
   firmware, the device downloads `dist/firmware.bin` and flashes it via the
   ESP32 `Update` API, then reboots.

No manual `esptool` flashing and no server infrastructure beyond GitHub
itself are required.

## Setting it up for your own firmware

This workflow file lives in this repository because it is what compiles
and publishes **this repo's own example** (`examples/BasicUsage`) - forking
this repo and pushing a tag reproduces the whole pipeline with no other
setup, which is the point of keeping it self-contained.

To reuse the pattern for a *different* firmware project, don't edit the
copy that ends up in your Arduino `libraries/` folder when you install
this as a library - GitHub Actions only runs against a repo you push tags
to, so an installed library copy sitting on your disk does nothing.
Instead:

1. Copy `.github/workflows/build-and-publish.yml` into the root of your
   *own firmware project's repository* (the one containing your actual
   `.ino` sketch).
2. In that copy, replace the `examples/BasicUsage` path in the "Compile
   firmware" step with the path to your actual sketch.
3. In your sketch, set `VERSION_URL` and `FIRMWARE_URL` to the raw GitHub
   URLs of `dist/version.txt` and `dist/firmware.bin` **in that same
   project repo** - not this one.
4. Bump `CURRENT_VERSION` in your sketch to match the tag you are about to
   push (this is what the device compares itself against after each
   update).
5. Push a version tag from your firmware project's repo - the workflow
   builds and publishes automatically, there.

## Security notes

- The workflow uses the default `GITHUB_TOKEN` that Actions provides
  automatically; you do not need a personal access token for the publish
  step itself.
- `dist/firmware.bin` is served unauthenticated over HTTPS from
  `raw.githubusercontent.com`. This is acceptable for many hobby/IoT
  projects, but it means anyone with the URL can download your compiled
  firmware. If that's a concern, host the binary somewhere access-controlled
  instead and only keep the polling logic here.
- If you ever use a personal access token for scripting against this repo
  (e.g. to automate repo creation, as opposed to the Actions workflow
  above), scope it as narrowly as possible, store it as an encrypted
  secret rather than in plaintext, and rotate it if it is ever exposed
  (for example, pasted into a chat, log, or commit).
