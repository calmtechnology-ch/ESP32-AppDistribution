#include "WifiPortal.h"

#include <Preferences.h>
#include <WiFi.h>
#include <esp_system.h>

#include "app_config.h"

namespace {
constexpr uint16_t kDnsPort = 53;
constexpr uint32_t kReconnectIntervalMs = 20000U;
constexpr uint32_t kPortalCloseDelayMs = 1500U;
}  // namespace

void WifiPortal::begin() {
  apSsid_ = app_config::kPortalApSsid;
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  loadCredentials();

  if (hasSavedCredentials()) {
    beginStaConnect();
  } else {
    WiFi.mode(WIFI_OFF);
    state_ = WifiPortalState::DISCONNECTED;
    Serial.println("[WiFi] No saved credentials in NVS. Tap Wi-Fi to configure.");
  }
}

void WifiPortal::loadCredentials() {
  Preferences prefs;
  if (prefs.begin(app_config::kNvsNamespace, true)) {
    savedSsid_ = prefs.getString("ssid", "");
    savedPassword_ = prefs.getString("pass", "");
    prefs.end();
  }
}

void WifiPortal::saveCredentials(const String& ssid, const String& password) {
  Preferences prefs;
  if (prefs.begin(app_config::kNvsNamespace, false)) {
    prefs.putString("ssid", ssid);
    prefs.putString("pass", password);
    prefs.end();
  }
  savedSsid_ = ssid;
  savedPassword_ = password;
}

void WifiPortal::beginStaConnect() {
  if (savedSsid_.isEmpty()) {
    state_ = WifiPortalState::DISCONNECTED;
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSsid_.c_str(), savedPassword_.c_str());
  connectStartedMs_ = millis();
  lastReconnectAttemptMs_ = connectStartedMs_;
  state_ = WifiPortalState::CONNECTING;
  Serial.printf("[WiFi] Connecting to SSID '%s'...\n", savedSsid_.c_str());
}

String WifiPortal::generateApPassword() {
  // Unambiguous uppercase + digits (no O/0/I/1) for easy reading on 320x240 screen.
  static const char kAlphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  constexpr size_t kLen = 8U;
  String pwd;
  pwd.reserve(kLen);
  for (size_t i = 0; i < kLen; ++i) {
    const uint32_t rnd = esp_random();
    pwd += kAlphabet[rnd % (sizeof(kAlphabet) - 1U)];
  }
  return pwd;
}

String WifiPortal::escapeHtml(const String& raw) {
  String out;
  out.reserve(raw.length() + 16U);
  for (size_t i = 0; i < raw.length(); ++i) {
    const char c = raw[i];
    switch (c) {
      case '&':
        out += "&amp;";
        break;
      case '<':
        out += "&lt;";
        break;
      case '>':
        out += "&gt;";
        break;
      case '"':
        out += "&quot;";
        break;
      default:
        out += c;
        break;
    }
  }
  return out;
}

bool WifiPortal::startPortal() {
  if (portalRunning_) {
    return true;
  }

  apPassword_ = generateApPassword();
  pendingReconnectFromPortal_ = false;

  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_AP);
  const bool ok = WiFi.softAP(apSsid_.c_str(), apPassword_.c_str());
  if (!ok) {
    Serial.println("[WiFi] Failed to start SoftAP portal");
    return false;
  }

  dnsServer_.start(kDnsPort, "*", WiFi.softAPIP());
  webServer_.on("/", HTTP_GET, [this]() { handleRoot(); });
  webServer_.on("/save", HTTP_POST, [this]() { handleSave(); });
  webServer_.onNotFound([this]() { handleNotFound(); });
  webServer_.begin();

  portalRunning_ = true;
  state_ = WifiPortalState::PORTAL_ACTIVE;
  Serial.printf("[WiFi] Portal active: SSID='%s' PASS='%s' IP=%s\n",
                apSsid_.c_str(),
                apPassword_.c_str(),
                WiFi.softAPIP().toString().c_str());
  return true;
}

void WifiPortal::stopPortal(bool reconnectSta) {
  if (!portalRunning_) {
    return;
  }

  webServer_.stop();
  dnsServer_.stop();
  WiFi.softAPdisconnect(true);
  portalRunning_ = false;
  pendingReconnectFromPortal_ = false;

  if (reconnectSta && hasSavedCredentials()) {
    beginStaConnect();
  } else {
    WiFi.mode(WIFI_OFF);
    state_ = WifiPortalState::DISCONNECTED;
  }
}

void WifiPortal::loop() {
  if (portalRunning_) {
    dnsServer_.processNextRequest();
    webServer_.handleClient();

    if (pendingReconnectFromPortal_ && (millis() - portalSavedAtMs_) >= kPortalCloseDelayMs) {
      stopPortal(true);
    }
    return;
  }

  if (!hasSavedCredentials()) {
    state_ = WifiPortalState::DISCONNECTED;
    return;
  }

  const wl_status_t wl = WiFi.status();
  if (wl == WL_CONNECTED) {
    if (state_ != WifiPortalState::CONNECTED) {
      state_ = WifiPortalState::CONNECTED;
      Serial.printf("[WiFi] Connected! IP=%s RSSI=%d dBm\n",
                    WiFi.localIP().toString().c_str(),
                    WiFi.RSSI());
    }
  } else if (state_ == WifiPortalState::CONNECTING) {
    if ((millis() - connectStartedMs_) >= app_config::kWifiConnectTimeoutMs) {
      state_ = WifiPortalState::DISCONNECTED;
      Serial.println("[WiFi] Connection attempt timed out.");
    }
  } else if (state_ == WifiPortalState::CONNECTED) {
    state_ = WifiPortalState::DISCONNECTED;
    lastReconnectAttemptMs_ = millis();
    Serial.println("[WiFi] Connection lost.");
  } else {
    if ((millis() - lastReconnectAttemptMs_) >= kReconnectIntervalMs) {
      beginStaConnect();
    }
  }
}

String WifiPortal::getIpAddress() const {
  if (portalRunning_) {
    return WiFi.softAPIP().toString();
  }
  if (state_ == WifiPortalState::CONNECTED) {
    return WiFi.localIP().toString();
  }
  return "--";
}

void WifiPortal::handleRoot() {
  String html;
  html.reserve(1600U);
  html += F("<!doctype html><html lang='fr'><head><meta charset='utf-8'>"
            "<meta name='viewport' content='width=device-width,initial-scale=1'>"
            "<title>AppDemo Wi-Fi Setup</title>"
            "<style>"
            "body{font-family:system-ui,sans-serif;background:#f1f5f9;color:#0f172a;margin:0;padding:1.25rem;}"
            ".card{max-width:420px;margin:1rem auto;background:#fff;border:1px solid #cbd5e1;"
            "border-radius:12px;padding:1.5rem;box-shadow:0 2px 8px rgba(15,23,42,.06);}"
            "h1{font-size:1.25rem;margin:0 0 .35rem;}"
            "p{color:#475569;font-size:.92rem;margin:0 0 1.2rem;}"
            "label{display:block;font-weight:600;font-size:.88rem;margin:.75rem 0 .25rem;}"
            "input{width:100%;box-sizing:border-box;padding:.65rem .75rem;border:1px solid #cbd5e1;"
            "border-radius:8px;font-size:1rem;}"
            "button{width:100%;margin-top:1.25rem;padding:.75rem;border:0;border-radius:8px;"
            "background:#0f6b5b;color:#fff;font-weight:600;font-size:1rem;cursor:pointer;}"
            "</style></head><body><div class='card'>"
            "<h1>AppDemo &mdash; Configuration Wi-Fi</h1>"
            "<p>Configurez le r&eacute;seau Wi-Fi 2.4 GHz pour les mises &agrave; jour OTA HTTPS.</p>"
            "<form method='POST' action='/save'>"
            "<label for='ssid'>Nom du r&eacute;seau (SSID)</label>"
            "<input id='ssid' name='ssid' required maxlength='32' value='");
  html += escapeHtml(savedSsid_);
  html += F("'>"
            "<label for='pass'>Mot de passe Wi-Fi</label>"
            "<input id='pass' name='pass' type='password' maxlength='64'>"
            "<button type='submit'>Enregistrer et connecter</button>"
            "</form></div></body></html>");

  webServer_.send(200, "text/html; charset=utf-8", html);
}

void WifiPortal::handleSave() {
  const String ssid = webServer_.arg("ssid");
  const String pass = webServer_.arg("pass");

  if (ssid.isEmpty()) {
    webServer_.send(400, "text/plain; charset=utf-8", "SSID requis / SSID required");
    return;
  }

  saveCredentials(ssid, pass);
  pendingReconnectFromPortal_ = true;
  portalSavedAtMs_ = millis();

  webServer_.send(
      200,
      "text/html; charset=utf-8",
      "<!doctype html><html lang='fr'><head><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Enregistr&eacute;</title></head>"
      "<body style='font-family:system-ui,sans-serif;padding:2rem;text-align:center'>"
      "<h2>Configuration enregistr&eacute;e</h2>"
      "<p>Le CoreS3 va se connecter au r&eacute;seau Wi-Fi. Vous pouvez fermer cette page.</p>"
      "</body></html>");
}

void WifiPortal::handleNotFound() {
  webServer_.sendHeader("Location", "http://192.168.4.1/", true);
  webServer_.send(302, "text/plain", "");
}
