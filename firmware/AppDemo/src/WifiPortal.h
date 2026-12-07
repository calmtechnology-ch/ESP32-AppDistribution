#pragma once

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>

enum class WifiPortalState : uint8_t {
  DISCONNECTED = 0,
  CONNECTING,
  CONNECTED,
  PORTAL_ACTIVE
};

class WifiPortal {
 public:
  void begin();
  void loop();

  bool startPortal();
  void stopPortal(bool reconnectSta);

  WifiPortalState getState() const { return state_; }
  String getIpAddress() const;
  String getConnectedSsid() const { return savedSsid_; }
  String getApSsid() const { return apSsid_; }
  String getApPassword() const { return apPassword_; }
  bool hasSavedCredentials() const { return !savedSsid_.isEmpty(); }

 private:
  void loadCredentials();
  void saveCredentials(const String& ssid, const String& password);
  void beginStaConnect();
  static String generateApPassword();
  static String escapeHtml(const String& raw);

  void handleRoot();
  void handleSave();
  void handleNotFound();

  WifiPortalState state_ = WifiPortalState::DISCONNECTED;
  String savedSsid_;
  String savedPassword_;
  String apSsid_;
  String apPassword_;
  uint32_t connectStartedMs_ = 0;
  uint32_t lastReconnectAttemptMs_ = 0;
  bool portalRunning_ = false;
  bool pendingReconnectFromPortal_ = false;
  uint32_t portalSavedAtMs_ = 0;

  DNSServer dnsServer_;
  WebServer webServer_{80};
};
