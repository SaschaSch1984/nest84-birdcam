# BirdCam roadmap
## Prototype baseline
- [x] Local password-protected AP and manual JPEG snapshot firmware preview.
- [x] Optional PIR motion counter; no automatic recording.

## Next validation milestone
- [x] Compile on AI Thinker using Arduino CLI 1.6.1 and Arduino-ESP32 3.3.13 (default and PIR variants).
- [ ] Flash and test an OV3660 on the real board (sensor PID, power, orientation and JPEG stability).
- [ ] Verify password-required startup and optional 3.3 V PIR input using safe wiring.

## Later
- [ ] Design a ventilated, weather-safe printable enclosure and assembly guide.
- [ ] Add authenticated local-network mode and a deliberate setup/reset control.
- [ ] Consider optional NEST84 integration without exposing a camera publicly.

Do not upload credentials, identifying footage or private network configuration.
