/*
 * NEST84 BirdCam - public development preview 0.1.0
 * AI Thinker ESP32-CAM, OV3660; local, on-demand JPEG snapshots.
 * No cloud service, external Wi-Fi connection, SD card, or automatic capture.
 */
#include <Arduino.h>
#include <cstring>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef BIRDCAM_AP_PASSWORD
#define BIRDCAM_AP_PASSWORD ""
#endif
#ifndef BIRDCAM_ENABLE_PIR
#define BIRDCAM_ENABLE_PIR 0
#endif

constexpr char VERSION[] = "0.1.0";
constexpr char AP_NAME[] = "NEST84-BirdCam";
constexpr uint8_t PIR_PIN = 14;  // Optional; no microSD use.
constexpr uint32_t SNAP_INTERVAL_MS = 1000;
WebServer server(80);
bool online = false;
bool tookSnapshot = false;
uint32_t lastSnapshot = 0;
uint32_t movementCount = 0;
bool previousMovement = false;

bool cameraBegin() {
  // AI Thinker pin mapping; this must match the actual camera board.
  camera_config_t cfg = {};
  cfg.pin_pwdn = 32;
  cfg.pin_reset = -1;
  cfg.pin_xclk = 0;
  cfg.pin_sccb_sda = 26;
  cfg.pin_sccb_scl = 27;
  cfg.pin_d7 = 35;
  cfg.pin_d6 = 34;
  cfg.pin_d5 = 39;
  cfg.pin_d4 = 36;
  cfg.pin_d3 = 21;
  cfg.pin_d2 = 19;
  cfg.pin_d1 = 18;
  cfg.pin_d0 = 5;
  cfg.pin_vsync = 25;
  cfg.pin_href = 23;
  cfg.pin_pclk = 22;
  cfg.xclk_freq_hz = 20000000;
  cfg.ledc_timer = LEDC_TIMER_0;
  cfg.ledc_channel = LEDC_CHANNEL_0;
  cfg.pixel_format = PIXFORMAT_JPEG;
  cfg.frame_size = FRAMESIZE_QVGA;
  cfg.jpeg_quality = 12;
  cfg.fb_count = 1;
  cfg.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  cfg.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  if (esp_camera_init(&cfg) != ESP_OK) {
    Serial.println("Camera initialization failed. Check camera ribbon and board.");
    return false;
  }
  sensor_t *sensor = esp_camera_sensor_get();
  if (sensor != nullptr) {
    Serial.printf("Camera sensor PID: 0x%04x\n", sensor->id.PID);
  }
  return true;
}

void page() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8",
    "<!doctype html><html lang='en'><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>NEST84 BirdCam</title>"
    "<style>body{background:#15171c;color:#eee;font:18px system-ui;"
    "max-width:640px;margin:auto;padding:28px}h1{color:#e6b800}"
    "a{display:inline-block;margin:12px 12px 0 0;padding:14px;"
    "border:1px solid #e6b800;border-radius:8px;color:#e6b800}</style>"
    "<h1>NEST84 BirdCam</h1><p>Local camera preview. No automatic recording.</p>"
    "<a href='/snapshot.jpg'>Take snapshot</a><a href='/status'>Device status</a>"
    "<p>Return to this page to capture again.</p></html>");
}

void statusPage() {
  String body = "{\"version\":\"";
  body += VERSION;
  body += "\",\"camera\":true,\"pir_enabled\":";
  body += BIRDCAM_ENABLE_PIR ? "true" : "false";
  body += ",\"motion_count\":";
  body += String(movementCount);
  body += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

void snapshot() {
  uint32_t now = millis();
  if (tookSnapshot && (uint32_t)(now - lastSnapshot) < SNAP_INTERVAL_MS) {
    server.sendHeader("Retry-After", "1");
    server.send(429, "text/plain", "Please wait a second.");
    return;
  }
  lastSnapshot = now;
  tookSnapshot = true;
  // Discard the queued frame (single buffer), then request another.
  camera_fb_t *frame = esp_camera_fb_get();
  if (frame == nullptr) {
    server.send(503, "text/plain", "Camera unavailable.");
    return;
  }
  esp_camera_fb_return(frame);
  frame = esp_camera_fb_get();
  if (frame == nullptr) {
    server.send(503, "text/plain", "Camera unavailable.");
    return;
  }
  if (frame->format != PIXFORMAT_JPEG || frame->len == 0) {
    esp_camera_fb_return(frame);
    server.send(503, "text/plain", "No JPEG frame.");
    return;
  }
  // The framebuffer remains owned until the synchronous transfer returns.
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(frame->len);
  server.send(200, "image/jpeg", "");
  // sendContent uses explicit length, so embedded zero bytes are safe.
  server.sendContent(reinterpret_cast<const char *>(frame->buf), frame->len);
  esp_camera_fb_return(frame);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  const char *password = BIRDCAM_AP_PASSWORD;
  size_t len = strlen(password);
  if (len < 12 || len > 63 || strcmp(password, "REPLACE_WITH_YOUR_UNIQUE_PASSWORD") == 0) {
    Serial.println("Set a unique 12-63 character AP password in local secrets.h. Network disabled.");
    return;
  }
  if (!cameraBegin()) return;
  if (BIRDCAM_ENABLE_PIR) {
    pinMode(PIR_PIN, INPUT);
    previousMovement = digitalRead(PIR_PIN);
  }
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_NAME, password, 1, false, 2)) {
    Serial.println("Access point startup failed.");
    esp_camera_deinit();
    WiFi.mode(WIFI_OFF);
    return;
  }
  server.on("/", HTTP_GET, page);
  server.on("/status", HTTP_GET, statusPage);
  server.on("/snapshot.jpg", HTTP_GET, snapshot);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });
  server.begin();
  online = true;
  Serial.print("BirdCam AP ready: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  if (!online) {
    delay(1000);
    return;
  }
  if (BIRDCAM_ENABLE_PIR) {
    bool movement = digitalRead(PIR_PIN) == HIGH;
    if (movement && !previousMovement) ++movementCount;
    previousMovement = movement;
  }
  server.handleClient();
  delay(10);
}
