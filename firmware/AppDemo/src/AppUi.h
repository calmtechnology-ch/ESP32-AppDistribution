#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include <functional>

#include "AppUpdate.h"
#include "WifiPortal.h"

struct UiOtaSnapshot {
  esp32_app_update::UpdateState state = esp32_app_update::UpdateState::IDLE;
  uint8_t progress = 0;
  uint32_t bytesTotal = 0;
  char availableVersion[24] = {0};
  char message[96] = {0};
};

class AppUi {
 public:
  struct Callbacks {
    std::function<void()> onWifiButton;
    std::function<void()> onWifiCancel;
    std::function<void()> onCheckUpdateButton;
    std::function<void()> onConfirmInstall;
    std::function<void()> onCancelInstall;
  };

  void build(const Callbacks& callbacks);
  void updateWifiStatus(WifiPortalState state,
                        const String& ip,
                        const String& apSsid,
                        const String& apPass);
  void applyOtaEvent(const UiOtaSnapshot& ev);

 private:
  void createMainScreen();
  void createWifiModal();
  void createConfirmModal();

  void showWifiModal(const String& apSsid, const String& apPass, const String& ip);
  void hideWifiModal();
  void showConfirmModal(const char* newVersion, uint32_t firmwareSizeBytes);
  void hideConfirmModal();

  Callbacks callbacks_;

  // Main screen widgets
  lv_obj_t* wifiPill_ = nullptr;
  lv_obj_t* wifiPillLabel_ = nullptr;
  lv_obj_t* ipLabel_ = nullptr;
  lv_obj_t* updateStateLabel_ = nullptr;
  lv_obj_t* updateDetailLabel_ = nullptr;
  lv_obj_t* progressBar_ = nullptr;
  lv_obj_t* btnWifi_ = nullptr;
  lv_obj_t* btnUpdate_ = nullptr;
  lv_obj_t* btnUpdateLabel_ = nullptr;

  // Wi-Fi AP setup modal
  lv_obj_t* wifiModalOverlay_ = nullptr;
  lv_obj_t* wifiModalInfoLabel_ = nullptr;

  // OTA confirmation modal
  lv_obj_t* confirmModalOverlay_ = nullptr;
  lv_obj_t* confirmModalBodyLabel_ = nullptr;

  bool otaBusy_ = false;
  WifiPortalState lastWifiState_ = WifiPortalState::DISCONNECTED;
  String lastIp_;
};
