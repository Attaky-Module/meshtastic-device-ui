<div align="center">

  <a href="https://attaky.com">
    <img alt="Attaky" src="./.github/attaky-logo-horizontal.png" width="32%" />
  </a>

  <h2>Meshtastic device-ui for the Attaky Mesh series</h2>

  <p>
    <img src="https://img.shields.io/badge/board-ATK--MeshCombo--V1-C0252B?style=flat-square" alt="ATK-MeshCombo-V1" />
    <a href="./LICENSE"><img src="https://img.shields.io/badge/license-GPL_3.0-blue?style=flat-square" alt="License" /></a>
    <a href="https://discord.attaky.com"><img src="https://img.shields.io/badge/Discord-attaky-5865F2?style=flat-square&logo=discord&logoColor=white" alt="Discord" /></a>
  </p>

  <a href="https://attaky.com">Attaky home</a>
  &nbsp;·&nbsp;
  <a href="https://discord.attaky.com">Discord</a>

</div>

> This repository is a fork of [Meshtastic device-ui](https://github.com/meshtastic/device-ui),
> released alongside **Meshtastic for Attaky `2.7.26-A005`**.
> Inherits Meshtastic's **GPL-3.0** license.
>
> This library is consumed by [`Attaky-Module/meshtastic-firmware`](https://github.com/Attaky-Module/meshtastic-firmware) via PlatformIO `lib_deps`.

## Compatible devices

This library targets the **Attaky Mesh series** bundles:

- **Junior** — Mesh Pocket Junior, Mesh Deck Junior, Mesh Station Junior
- **Pager** — the Pocket, Deck, Portrait, Station and T9 Pager builds, including the 1W versions

## What this fork adds on top of `meshtastic/device-ui`

- **ATK-MeshCombo-V1 input drivers** — two `I2CKeyboardInputDriver` subclasses added on top of the upstream polymorphic architecture:
  - `ATKMeshComboHostInputDriver` — host I/O for the D-pad (5 directions) and shoulder buttons (`BTN_L1` / `BTN_R2`), always polled regardless of focus. Shoulder keys map to `LV_KEY_PREV` / `LV_KEY_NEXT` for tab-style focus navigation. A short press of POWER sleeps or wakes the display.
  - `ATKMeshComboKeyboardInputDriver` — detachable 5×5 matrix keyboard, only instantiated when the keyboard module is attached. Matrix scan is focus-gated to LVGL textareas and uses an adaptive presence-test to keep the I²C bus near-idle on long pauses.
- **`I2CKeyboardScanner` extension** — adds the ATK board's address probe and an ATK-only I²C bus reset before scanning, which recovers the peripheral from the hung state that the boot-time bus scan can leave it in.
- **On-device settings** — choose screen orientation and set the date, time and UTC offset. The directional pad can reach the orientation control.
- **TX power by radio module** — the radio module is detected at startup; on a Pager the user picks the standard or 1W version on first start (changeable under TX Power). TX Power shows the measured output in dBm, and the output stays within the selected region's power limit, judged by the module's real output.
- **Region chosen on first start** — the setup page has no default region; the user picks one before continuing.
- **Read-only screen with a phone connected** — built with `MUI_BT_READONLY`, messages, nodes and the map stay on the screen while Bluetooth is on. Sending and changing settings is left to the phone app. Bluetooth and its PIN are in the first row of Settings.

## How this fork is built and consumed

The [`2.7.26-A005` firmware tag](https://github.com/Attaky-Module/meshtastic-firmware/tree/2.7.26-A005) pins this library's exact source revision in the `atk_meshcombo_v1_tft` PlatformIO environment. Follow the build steps in the paired firmware repository to produce an installable image.

## Support

- **Mesh series / this fork** — Attaky [Discord](https://discord.attaky.com)
- **device-ui core / upstream issues** — file at [`meshtastic/device-ui`](https://github.com/meshtastic/device-ui/issues)

---

# ↓ Upstream Meshtastic device-ui README ↓

#

<div align="center">

<img alt="meshtastic" src="https://avatars.githubusercontent.com/u/61627050?s=200&v=4" width="80" height="80">

  <h1 align="center"> Meshtastic device-ui library</h1>
  <p style="font-size:20px;" align="center">A versatile UI library for the <a href="https://meshtastic.org">meshtastic® project</a> </p>
</div>

<!--Project specific badges here-->

<p align="center">
<a href="">
    <img alt="GitHub last commit" src="https://img.shields.io/github/last-commit/meshtastic/device-ui"></a>
    <a href="https://github.com/meshtastic/device-ui/issues">
    <img alt="GitHub issues" src="https://img.shields.io/github/issues/meshtastic/device-ui"></a>
  <a href="https://opencollective.com/meshtastic">
    <img alt="Open Collective backers" src="https://img.shields.io/opencollective/backers/meshtastic?label=support%20meshtastic">
  </a>
</p>
<div style="text-align: center;">

</div>

## :wave: Introduction

### Meshtastic device-ui library for TFT and OLED screens

This C++ library is intended to support the following scenarios with enhanced screen UI:

- Integrated with meshtastic firmware for LoRa devices with TFT display (or potentially also OLED +PSRAM)
- Stand-alone TFT+MCU devices such as WT32-SC01, CYD or T-HMI connected with meshtastic LoRa devices
- Linux based devices with LoRa shield, e.g Raspberry Pi, Meshstick, Milk-V Duo/Mars with TFT display (hat or diy)
- Native Linux X11 application with SimRadio e.g. for tests, GUI simulation & debugging (MQTT only application)

<img src="docs/T-Deck.jpg" alt="scenario 1" width="205" height="150"><img src="docs/CYD.png" alt="scenario 2" width="220" height="150"><img src="docs/Pi400-TFT.jpg" alt="scenario 3" width="170" height="150"><img src="docs/X11.png" alt="scenario 4" width="230" height="150">

<p align="center">
Vectors and icons by <a href="https://www.svgrepo.com/" target="_blank">SVG Repo</a><br>
Graphics using <a href="https://lvgl.io/" target="_blank">LVGL</a> library
</p>

## :pencil: TODOs

### General Architecture

    - [ ] Overall design (MVC approach)
      - [x] DisplayDriver inheritance hierarchy
      - [x] DisplayDriver factory
      - [x] TFT Driver
      - [ ] OLED Driver
      - [ ] E-Ink Driver
      - [x] View hierarchy
      - [x] View factory
      - [x] Controller design and interface implementation
      - [x] Controller <-> model interface
        - [x] Packet based thread safe interface
        - [x] serial communication interface
        - [x] protobuf encoding/decoding
      - [x] Logging interface
      - [x] Add lvgl compatible input driver interface
      - [x] Add interface for persistency
        - [x] Screen calibration data
        - [x] Device settings (General)
        - [x] Message storage
        - [ ] Serial connection config
    - [x] Dynamic behavior
      - [x] Startup config
      - [x] Restart behavior
      - [x] Display sleep
      - [x] Heartbeat timer based on device input actions
    - [x] Localisation support
      - [x] Danish translation
      - [x] Dutch translation
      - [x] Finnish translation
      - [x] French translation
      - [x] German translation
      - [x] Greek translation
      - [x] Italian translation
      - [x] Netherlands translation
      - [x] Norwegian translation
      - [x] Polish translation
      - [x] Portuguese translation
      - [x] Portuguese translation
      - [x] Russian translation
      - [x] Slovenian translation
      - [x] Spanish translation
      - [x] Swedish translation
      - [x] Turkish translation
      - [x] Ukrainian translation
    - [ ] Support dynamic OLED / Color(TFT) selection
    - [x] Add support for UI scaling and try eliminate fixed positioning (lvgl v9)
    - [x] Allow co-existence of generated files/views by different eez-studio projects
    - [ ] Fix PSRAM draw buffer issue and do buffer size optimization
    - [ ] Native lvgl driver support
      - [ ] TFT drivers
      - [ ] OLED drivers
    - [ ] lvgl native driver DMA double-buffering
    - [ ] E-Ink support
    - [ ] RP2040 support

### Meshtastic UI (general)

    - [x] Boot screen
    - [x] Customizable boot screen
    - [x] Home Screen
      - [x] Messages info
      - [x] Nodes info
      - [x] GPS info
      - [x] WiFi info
      - [x] Time and Data
      - [x] MQTT info
      - [x] SD card info
      - [x] Free memory info
    - [ ] Nodes panel
      - [x] Scroll display and sorting
      - [x] Node details
      - [x] Position data
      - [x] Telemetry data display
      - [ ] Repeater support (manual insertion)
      - [ ] LastHeard & time source handling improvements
      - [ ] Remote Node configuration
      - [x] Filter (offline, unknown, channel, public key, position, hops away, by name)
      - [x] Highlight (position, telemetry, IAQ, by name)
    - [x] Group channel panel
    - [x] Chat panel
      - [x] Scroll container and messages display
      - [x] Virtual keyboard
      - [x] Message acknowledgement
      - [x] Delete chat
    - [x] Map
      - [x] Tiles dynamic loading
        - [x] SD card
        - [x] WLAN
      - [x] Pan & Zoom
      - [x] Node locations
      - [ ] Location precision
    - [ ] Settings
      - [ ] Basic Settings
        - [x] User name
        - [x] Region
        - [x] Modem Preset
        - [x] Channel
        - [x] Device Role
        - [x] Screen Timeout
        - [x] Screen Calibration
        - [x] Screen Lock
        - [x] Brightness
        - [x] Input Control
        - [x] Message Alert / Ringtones
        - [x] Language
        - [ ] Timezone
        - [x] Maps
        - [ ] Audio
        - [x] NodeDB / Factory Reset
        - [x] Reboot / Shutdown
      - [ ] Advanced Settings
        - [ ] General Settings
        - [ ] Radio Settings
        - [ ] Module Settings
    - [x] Status bar with battery symbol
    - [x] UI Keyboard navigation & control
    - [x] Latin supplemental fonts
    - [X] Cyrillic font glyphs

### :pager: T-Deck (also covered: unPhone)

    - [x] Firmware project integration
    - [x] T-Deck UI
      - [x] 320x240 scalable view
      - [x] GPS position
      - [x] Radio frequency display
      - [x] Offline map display
    - [x] I2C keyboard input handling
    - [x] Trackball support (e.g. fast scrolling list views)
    - [x] SD card support, mainly for offline maps or import/export (keys and channels)
    - [ ] load custom fonts from SD card
    - [x] disable screen to temporarily allow other connection (USB serial, BT) to the device
    - [x] allow bluetooth connection via 'Programming Mode'
    - [ ] I2S Audio support

### :pager: DIY Mesh-Tab (see <a href="[https://github.com/valzzu/Mesh-Tab]" target="_blank">https://github.com/valzzu/Mesh-Tab</a>)

    - [x] Mesh-Tab firmware support (320x240 and 320x480)
      - [x] Generic LGFX Display driver
      - [x] platformio.ini integration
    - [x] XPT2046 touch driver
    - [x] FT6236 touch driver
    - [x] 320x240 landscape view
      - [x] 3.2" TN TFT ST7789 display + XPT2046 touch driver (resistive)
      - [x] 3.2" IPS TFT ILI9341 display + XPT2046 touch driver (resistive)
      - [x] 3.2" IPS TFT ILI9341 display + FT6236 touch driver (capacitive)
    - [x] 240x480 portrait view (scaled)
      - [x] 3.5" TN TFT ST7789 display + XPT2046 touch driver (resistive)
      - [x] 3.5" IPS TFT ILI9341 display + XPT2046 touch driver (resistive)
      - [x] 3.5" IPS TFT ILI9488 display + FT6236 touch driver (capacitive)
      - [x] 4.0" IPS TFT ILI9488 display + FT6236 touch driver (capacitive)
    - [x] PWM buzzer
    - [ ] SD card support (resistive displays)
    - [ ] SD card support (capacitive displays)

### :watch: T-Watch

    - [ ] T-Watch UI
      - [ ] 240x240 View
      - [ ] Clock screen
    - [ ] Firmware project integration
    - [ ] Continue work on eez-studio UI screens
    - [ ] Refactoring of common code with 320x240 view into base class

### OLED

    - [ ] Provide demo for OLED 128x64 screen
    - [ ] Space and RAM requirements analysis

### :penguin: Portduino (Raspberry / native linux)

    - [x] Project integration into firmware
    - [x] Display driver run-time configuration interface
    - [x] Add missing settingsMap entries for DisplayDriverConfig
    - [x] Integrate lvgl keyboard input driver
    - [x] Add support for several SPI devices
    - [ ] Add pwm brightness control
    - [ ] IP address display (eth/wlan)
    - [x] Target environment cleanup

### :iphone: Stand-alone Device

    - [x] Dedicated device-ui project
    - [ ] Sunton/EstarDyn CYD support (320x240) Note: no longer working due to insufficient memory
    - [x] LilyGo T-HMI support (320x240)
    - [x] Replicator support (esp32 + nrf52 radio)
      - [x] Display driver
      - [X] 480x480 view -> scaled 320x240
    - [x] WT32-SC01 (Plus) support (480x320)
      - [x] Display driver
      - [x] 480x320 view -> scaled 320x240
    - [ ] image size reduction
    - [ ] Fix/Workaround serial light sleep UART reading issue (-> firmware)
    - [ ] Heartbeat timer improvements
    - [x] Serial data send/receive
      - [x] UART connection support
      - [ ] WLAN connection support
      - [ ] Bluetooth connection support
    - [ ] Serial Interface configuration UI screen
    - [ ] Allow serial connection initialisation at runtime

## Architecture Overview device-ui library (Class Diagram)

<img src="docs/class-diagram.png" alt="class diagram">

## Stats

![Alt](https://repobeats.axiom.co/api/embed/13969b386b951b28cd1eb19ec1bbcf364318ddf7.svg 'Repobeats analytics image')
