/*
 * ESP32-S3 Hello World with HTTP OTA (GitHub Release .bin URL).
 * Board: ESP32S3 Dev Module (or compatible).
 * Partition: pick a scheme with OTA (e.g. "Default 4MB with spiffs" or S3 default with OTA).
 *
 * After flashing v1, upload v2 .bin to a GitHub Release and set UPDATE_URL below (or edit before build).
 */

#include <string.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

// --------- WiFi ----------
static const char *WIFI_SSID = "CAT-2.4G";
static const char *WIFI_PASSWORD = "qwertyuiop";
// static const char* WIFI_SSID = "BzLv15ProMax";
// static const char* WIFI_PASSWORD = "12341234";


// --------- Firmware meta ----------
static const char *FIRMWARE_VERSION = "1.0.0";
// v1 prints "hello world". For v2 OTA demo, bump version and change greeting to "hello earth".
static const char *GREETING = "helloCloud";

// GitHub: use the asset link from the Release page, or
//   latest: .../releases/latest/download/<filename>.bin
//   tag:    .../releases/download/<tag>/<filename>.bin
// (Release links return HTTP 302; setFollowRedirects below is required.)
static const char *UPDATE_URL =
    "https://github.com/JasonWong08/serial-cpu-freqs/releases/download/v1.1.0/serial-cpu-freqs.ino.bin";
    // "https://github.com/borntoleave/tryOTA/releases/latest/download/ESP32S3_OTA_Hello.ino.bin";
    // https://github.com/borntoleave/tryOTA/releases/<latest>/download/ESP32S3_OTA_Hello.ino.bin";
    // https://github.com/borntoleave/tryOTA/releases/download/1.0.0/ESP32S3_OTA_Hello.ino.bin";

static WiFiClientSecure secureClient;

static void wifiConnect() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000UL) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("WiFi failed (timeout). OTA unavailable until connected.");
  }
}

// For a public Hello-World demo only. Production: use bundle / pinned roots.
static void setupSecureClientInsecureDemo() {
  secureClient.setInsecure();
}

static void httpUpdateProgress(int current, int total) {
  if (total > 0) {
    Serial.printf("OTA progress: %d / %d\n", current, total);
  }
}

static void tryOtaFromUrl() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("OTA: connect WiFi first.");
    return;
  }
  if (strstr(UPDATE_URL, "YOUR_USER") != nullptr) {
    Serial.println("OTA: edit UPDATE_URL to your GitHub Release .bin asset URL.");
    return;
  }

  Serial.printf("OTA: fetching %s\n", UPDATE_URL);
  setupSecureClientInsecureDemo();
  httpUpdate.onProgress(httpUpdateProgress);
  httpUpdate.rebootOnUpdate(true);
  // GitHub Release URLs respond with 302 to objects.githubusercontent.com; must follow redirects.
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

  // ESP32 Arduino 3.x: update(WiFiClient &client, const String &url, ...)
  t_httpUpdate_return ret = httpUpdate.update(secureClient, UPDATE_URL);
  switch (ret) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("OTA failed: %s\n", httpUpdate.getLastErrorString().c_str());
      break;
    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("OTA: no update (HTTP 304 or same).");
      break;
    case HTTP_UPDATE_OK:
      Serial.println("OTA OK, rebooting...");
      break;
    default:
      Serial.println("OTA: unknown result.");
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.printf("Firmware %s | %s\n", FIRMWARE_VERSION, GREETING);

  wifiConnect();

  Serial.println("Serial: type 'ota' + Enter to download firmware from UPDATE_URL (GitHub Release).");
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.equalsIgnoreCase("ota")) {
      tryOtaFromUrl();
    } else if (line.equalsIgnoreCase("ip")) {
      if (WiFi.status() == WL_CONNECTED) {
        Serial.println(WiFi.localIP());
      } else {
        Serial.println("WiFi not connected.");
      }
    } else if (line.length() > 0) {
      Serial.println("Commands: ota | ip");
    }
  }
  delay(20);
}
