/*
 * ESP32-S3 Hello World with HTTP OTA.
 * Board: ESP32S3 Dev Module (or compatible).
 * Partition: pick a scheme with OTA (e.g. "Default 4MB with spiffs" or S3 default with OTA).
 *
 * After WiFi connects, egress IP is classified via ip-api.com (HTTP). If countryCode is CN,
 * OTA uses Gitee; otherwise GitHub. Local LAN IP cannot indicate region — only public egress IP can.
 */

#include <string.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

// --------- WiFi ----------
static const char* WIFI_SSID = "BzLv15ProMax";
static const char* WIFI_PASSWORD = "12341234";
// static const char *WIFI_SSID = "CAT-2.4G";
// static const char *WIFI_PASSWORD = "qwertyuiop";


// --------- Firmware meta ----------
static const char *FIRMWARE_VERSION = "1.0.0";
// v1 prints "hello world". For v2 OTA demo, bump version and change greeting to "hello earth".
static const char *GREETING = "helloCloud";

// OTA mirrors (chosen after GeoIP when WiFi is up).
static const char *const OTA_URL_GITHUB =
    "https://github.com/JasonWong08/ESP32S3_OTA_Hello/releases/latest/download/ESP32S3_OTA_Hello.ino.bin";
static const char *const OTA_URL_GITEE =
    "https://gitee.com/simple-forever/ESP32S3_OTA_Hello/releases/download/latest/ESP32S3_OTA_Hello.ino.bin";

// Default until resolveOtaUrlByGeo() runs; safe fallback is GitHub.
static const char *otaDownloadUrl = OTA_URL_GITHUB;

static WiFiClientSecure secureClient;

static bool jsonCountryCodeIsCn(const String &json) {
  // ip-api.com uses "countryCode":"CN". HK/MO/TW are HK/MO/TW, not CN.
  return json.indexOf("\"countryCode\":\"CN\"") >= 0;
}

// Uses outbound HTTP (demo). Production: HTTPS geo API + cert bundle, and respect provider ToS.
static void resolveOtaUrlByGeo() {
  otaDownloadUrl = OTA_URL_GITHUB;
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(12000);
  http.setConnectTimeout(8000);

  if (!http.begin(plain, "http://ip-api.com/json/")) {
    Serial.println(F("GeoIP: begin failed -> OTA fallback GitHub."));
    return;
  }

  const int code = http.GET();
  const String body = http.getString();
  http.end();

  if (code != HTTP_CODE_OK) {
    Serial.printf("GeoIP: HTTP %d -> OTA fallback GitHub.\n", code);
    return;
  }

  if (jsonCountryCodeIsCn(body)) {
    Serial.println(F("GeoIP: CN -> OTA URL Gitee."));
    otaDownloadUrl = OTA_URL_GITEE;
  } else {
    Serial.println(F("GeoIP: non-CN -> OTA URL GitHub."));
    otaDownloadUrl = OTA_URL_GITHUB;
  }
}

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

  Serial.printf("OTA: fetching %s\n", otaDownloadUrl);
  setupSecureClientInsecureDemo();
  httpUpdate.onProgress(httpUpdateProgress);
  httpUpdate.rebootOnUpdate(true);
  // GitHub Release URLs respond with 302 to objects.githubusercontent.com; must follow redirects.
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);

  // ESP32 Arduino 3.x: update(WiFiClient &client, const String &url, ...)
  // 在 URL 后面带上当前固件版本参数
  // String workerUrl = "https://ota-handler.jarodwang1981.workers.dev/?current_ver=" + String(FIRMWARE_VERSION);
  // t_httpUpdate_return ret = httpUpdate.update(secureClient, workerUrl);
  t_httpUpdate_return ret = httpUpdate.update(secureClient, otaDownloadUrl);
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
  resolveOtaUrlByGeo();

  Serial.println(F("Serial: ota | ip | geo (re-resolve mirror)"));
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
    } else if (line.equalsIgnoreCase("geo")) {
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected.");
      } else {
        resolveOtaUrlByGeo();
        Serial.printf("OTA base URL now: %s\n", otaDownloadUrl);
      }
    } else if (line.length() > 0) {
      Serial.println("Commands: ota | ip | geo");
    }
  }
  delay(20);
}
