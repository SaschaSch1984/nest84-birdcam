# NEST84 BirdCam

**A low-cost, local-first camera for observing a birdhouse using ESP32-CAM.**

This is a new public firmware preview inspired by the established NEST84 hobby project. An earlier private prototype recognized the OV3660 and successfully returned a JPEG; the public sketch is a clean new implementation, not that exact previously tested firmware. The public sketch now compiles successfully in GitHub Actions with Arduino CLI 1.6.1 and Arduino-ESP32 3.3.13 for AI Thinker ESP32-CAM (both the default and optional PIR variants). It has not yet been flashed to real hardware. Feedback and reproducible hardware reports are welcome.

## What this preview includes

- AI Thinker ESP32-CAM camera configuration, QVGA JPEG snapshots on demand.
- A password-protected, isolated Wi-Fi access point; no connection to a home network.
- A browser page, a JPEG route and a JSON status route.
- Optional PIR motion counter (not automatic image capture).
- No cloud account, audio recording, SD writes, streaming or public camera access.

## Hardware / parts list

| Part | Notes |
|---|---|
| AI Thinker ESP32-CAM | Classic ESP32 camera board with correct camera connector/pin mapping |
| OV3660 camera module | Target from the existing project; verify ribbon and orientation |
| ESP32-CAM-MB USB programmer | For flashing and a bench test |
| Stable regulated 5 V USB supply | Use a supply rated for 1 A or higher; follow board labeling; no bare mains work |
| PIR motion sensor (optional) | Output must be 3.3 V logic compatible; confirm datasheet |
| Jumper wires | Optional PIR wiring only |
| Ventilated, weather-safe birdhouse enclosure | Planned; do not obstruct nest, ventilation, or animal welfare |

Only the camera and development board are required for the initial firmware. Connect/disconnect the camera ribbon with power off. Enable PSRAM if the board supports it. The optional PIR output uses GPIO14, which conflicts with microSD operation; no SD card is used here. Connect sensor and board GND together and use the sensor's specified supply voltage. Never apply 5 V to an ESP32 GPIO. If the sensor's output is not 3.3 V compatible, use appropriate level shifting.

## Development setup

Install Arduino IDE and the Espressif ESP32 board package. Select **AI Thinker ESP32-CAM** (Arduino-ESP32 3.x target). The camera, WiFi and WebServer headers are supplied by the board core. Clone the repository and copy the sketch into a folder named `BirdCam` (Arduino requires the folder and sketch base names to match).

Create a local `secrets.h` next to `BirdCam.ino`:

```cpp
#define BIRDCAM_AP_PASSWORD "REPLACE_WITH_YOUR_UNIQUE_PASSWORD"
#define BIRDCAM_ENABLE_PIR 0
```

Choose your own random 12–63 character Wi-Fi password; never publish that file. Do not leave the example value unchanged. Set the PIR switch to 1 only after verified safe wiring. If the password macro is missing or too short, the board intentionally does not open a network.

Compile/flash with the programmer. After upload, release boot mode if applicable and reset. Open the serial monitor at 115200 baud. Join the board's protected Wi-Fi access point and use the URL shown in the serial monitor.

| Endpoint | Function |
|---|---|
| / | Local control page |
| /snapshot.jpg | On-demand JPEG; limited to one request per second |
| /status | Firmware version, camera status and optional motion count |

The HTTP traffic is not individually encrypted by TLS. Only connect trusted clients to the isolated password-protected AP. Do not bridge, forward ports, or expose the device publicly. The AP password is the access boundary; anyone with it can access the camera. Aim the camera only at the birdhouse, not neighboring property or people. No flash LED is activated.

## Test checklist (compile check passed; hardware testing pending)

- [x] Compile using Arduino-ESP32 3.3.13 and AI Thinker board in GitHub Actions; both PIR configurations.
- [ ] Boot with OV3660; verify sensor PID and serial output.
- [ ] Join a uniquely protected AP and open the local page.
- [ ] Capture several JPEGs; verify correct orientation and rate limit.
- [ ] Reboot and confirm no automatic image recording.
- [ ] Optional PIR: check 3.3 V signal and motion counter.

## Roadmap

- [ ] Hardware validation and documented core version.
- [ ] Configurable camera options and safe local-network mode with authentication.
- [ ] Optional setup portal with local-only credential storage.
- [ ] Physical setup/reset button (planned GPIO13, without microSD).
- [ ] Print-ready housing and documented assembly.
- [ ] Optional opt-in NEST84 integration; no default public video feed.

Please report reproducible issues with board type, sensor PID, core version and sanitized serial logs. Do not attach Wi-Fi passwords, private IP addresses or sensitive images.

Pin mapping reference: [Espressif Arduino-ESP32 camera board definitions](https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Camera/CameraWebServer/camera_pins.h).

## Deutsch

BirdCam ist ein DIY-Vogelhaus-Kameraprojekt mit ESP32-CAM und OV3660. Der neue öffentliche Prototyp arbeitet ausschließlich im eigenen, passwortgeschützten lokalen WLAN. Ein Bild entsteht nur auf manuellen Abruf. Gehäuse, echte Hardwaretests und die vollständige NEST84-Anbindung stehen noch aus.

## License

MIT for this repository's original code. Espressif's board core and libraries use their own licenses.

## Development tracking

See [ROADMAP.md](ROADMAP.md) for milestones and [GitHub Actions](https://github.com/SaschaSch1984/nest84-birdcam/actions) for automated checks. The workflow compiles the preview against Arduino-ESP32 3.3.13 without real credentials; real-camera validation remains separate.
