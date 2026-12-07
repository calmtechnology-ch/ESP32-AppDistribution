#include "AppUi.h"

#include <cstdio>

#include "app_config.h"

namespace {
constexpr uint32_t kColorBg = 0xF1F5F9;
constexpr uint32_t kColorSurface = 0xFFFFFF;
constexpr uint32_t kColorBorder = 0xCBD5E1;
constexpr uint32_t kColorText = 0x0F172A;
constexpr uint32_t kColorMuted = 0x475569;
constexpr uint32_t kColorAccent = 0x0F6B5B;
constexpr uint32_t kColorOk = 0x16A34A;
constexpr uint32_t kColorWarn = 0xD97706;
constexpr uint32_t kColorErr = 0xDC2626;
constexpr uint32_t kColorNeutral = 0x64748B;
}  // namespace

void AppUi::build(const Callbacks& callbacks) {
  callbacks_ = callbacks;
  createMainScreen();
  createWifiModal();
  createConfirmModal();
}

void AppUi::createMainScreen() {
  lv_obj_t* scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, lv_color_hex(kColorBg), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  // --- Header Bar (320 x 36) ---
  lv_obj_t* header = lv_obj_create(scr);
  lv_obj_set_size(header, 320, 36);
  lv_obj_set_pos(header, 0, 0);
  lv_obj_set_style_bg_color(header, lv_color_hex(kColorSurface), 0);
  lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(header, 1, 0);
  lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, 0);
  lv_obj_set_style_border_color(header, lv_color_hex(kColorBorder), 0);
  lv_obj_set_style_radius(header, 0, 0);
  lv_obj_set_style_pad_all(header, 0, 0);
  lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* titleLabel = lv_label_create(header);
  lv_label_set_text(titleLabel, APP_NAME " v" APP_VERSION);
  lv_obj_set_style_text_font(titleLabel, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(titleLabel, lv_color_hex(kColorText), 0);
  lv_obj_align(titleLabel, LV_ALIGN_LEFT_MID, 10, 0);

  wifiPill_ = lv_obj_create(header);
  lv_obj_set_size(wifiPill_, 106, 24);
  lv_obj_align(wifiPill_, LV_ALIGN_RIGHT_MID, -8, 0);
  lv_obj_set_style_radius(wifiPill_, 12, 0);
  lv_obj_set_style_bg_color(wifiPill_, lv_color_hex(kColorNeutral), 0);
  lv_obj_set_style_bg_opa(wifiPill_, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(wifiPill_, 0, 0);
  lv_obj_set_style_pad_all(wifiPill_, 0, 0);
  lv_obj_remove_flag(wifiPill_, LV_OBJ_FLAG_SCROLLABLE);

  wifiPillLabel_ = lv_label_create(wifiPill_);
  lv_label_set_text(wifiPillLabel_, "Wi-Fi: Off");
  lv_obj_set_style_text_font(wifiPillLabel_, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(wifiPillLabel_, lv_color_hex(0xFFFFFF), 0);
  lv_obj_center(wifiPillLabel_);

  // --- Left Card: Visual Version Indicator Circle (116 x 138) ---
  lv_obj_t* circleCard = lv_obj_create(scr);
  lv_obj_set_size(circleCard, 116, 138);
  lv_obj_set_pos(circleCard, 8, 44);
  lv_obj_set_style_bg_color(circleCard, lv_color_hex(kColorSurface), 0);
  lv_obj_set_style_bg_opa(circleCard, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(circleCard, lv_color_hex(kColorBorder), 0);
  lv_obj_set_style_border_width(circleCard, 1, 0);
  lv_obj_set_style_radius(circleCard, 10, 0);
  lv_obj_set_style_pad_all(circleCard, 6, 0);
  lv_obj_remove_flag(circleCard, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* circle = lv_obj_create(circleCard);
  lv_obj_set_size(circle, 76, 76);
  lv_obj_align(circle, LV_ALIGN_TOP_MID, 0, 10);
  lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(circle, lv_color_hex(APP_CIRCLE_COLOR_HEX), 0);
  lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(circle, 0, 0);
  lv_obj_remove_flag(circle, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* verLabel = lv_label_create(circleCard);
  lv_label_set_text(verLabel, "v" APP_VERSION " (" APP_CIRCLE_COLOR_NAME ")");
  lv_obj_set_style_text_font(verLabel, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(verLabel, lv_color_hex(kColorMuted), 0);
  lv_obj_align(verLabel, LV_ALIGN_BOTTOM_MID, 0, -6);

  // --- Right Card: Network & Update Status (180 x 138) ---
  lv_obj_t* infoCard = lv_obj_create(scr);
  lv_obj_set_size(infoCard, 180, 138);
  lv_obj_set_pos(infoCard, 132, 44);
  lv_obj_set_style_bg_color(infoCard, lv_color_hex(kColorSurface), 0);
  lv_obj_set_style_bg_opa(infoCard, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(infoCard, lv_color_hex(kColorBorder), 0);
  lv_obj_set_style_border_width(infoCard, 1, 0);
  lv_obj_set_style_radius(infoCard, 10, 0);
  lv_obj_set_style_pad_all(infoCard, 10, 0);
  lv_obj_remove_flag(infoCard, LV_OBJ_FLAG_SCROLLABLE);

  ipLabel_ = lv_label_create(infoCard);
  lv_label_set_text(ipLabel_, "IP: --");
  lv_obj_set_style_text_font(ipLabel_, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(ipLabel_, lv_color_hex(kColorText), 0);
  lv_obj_align(ipLabel_, LV_ALIGN_TOP_LEFT, 0, 0);

  updateStateLabel_ = lv_label_create(infoCard);
  lv_label_set_text(updateStateLabel_, "OTA: Pret");
  lv_obj_set_style_text_font(updateStateLabel_, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorAccent), 0);
  lv_obj_align(updateStateLabel_, LV_ALIGN_TOP_LEFT, 0, 26);

  updateDetailLabel_ = lv_label_create(infoCard);
  lv_label_set_text(updateDetailLabel_, "Touchez 'Mise a jour'\npour verifier.");
  lv_label_set_long_mode(updateDetailLabel_, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(updateDetailLabel_, 158);
  lv_obj_set_style_text_font(updateDetailLabel_, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(updateDetailLabel_, lv_color_hex(kColorMuted), 0);
  lv_obj_align(updateDetailLabel_, LV_ALIGN_TOP_LEFT, 0, 52);

  progressBar_ = lv_bar_create(infoCard);
  lv_obj_set_size(progressBar_, 158, 12);
  lv_obj_align(progressBar_, LV_ALIGN_BOTTOM_MID, 0, -2);
  lv_bar_set_range(progressBar_, 0, 100);
  lv_bar_set_value(progressBar_, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(progressBar_, lv_color_hex(0xE2E8F0), LV_PART_MAIN);
  lv_obj_set_style_bg_color(progressBar_, lv_color_hex(kColorAccent), LV_PART_INDICATOR);
  lv_obj_set_style_radius(progressBar_, 6, LV_PART_MAIN);
  lv_obj_set_style_radius(progressBar_, 6, LV_PART_INDICATOR);
  lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);

  // --- Bottom Action Buttons (2 buttons side-by-side) ---
  btnWifi_ = lv_button_create(scr);
  lv_obj_set_size(btnWifi_, 146, 42);
  lv_obj_set_pos(btnWifi_, 8, 190);
  lv_obj_set_style_radius(btnWifi_, 10, 0);
  lv_obj_set_style_bg_color(btnWifi_, lv_color_hex(0x334155), 0);
  lv_obj_add_event_cb(
      btnWifi_,
      [](lv_event_t* e) {
        auto* self = static_cast<AppUi*>(lv_event_get_user_data(e));
        if (self && !self->otaBusy_ && self->callbacks_.onWifiButton) {
          self->callbacks_.onWifiButton();
        }
      },
      LV_EVENT_CLICKED,
      this);

  lv_obj_t* btnWifiLabel = lv_label_create(btnWifi_);
  lv_label_set_text(btnWifiLabel, "Config Wi-Fi");
  lv_obj_set_style_text_font(btnWifiLabel, &lv_font_montserrat_14, 0);
  lv_obj_center(btnWifiLabel);

  btnUpdate_ = lv_button_create(scr);
  lv_obj_set_size(btnUpdate_, 146, 42);
  lv_obj_set_pos(btnUpdate_, 166, 190);
  lv_obj_set_style_radius(btnUpdate_, 10, 0);
  lv_obj_set_style_bg_color(btnUpdate_, lv_color_hex(kColorAccent), 0);
  lv_obj_add_event_cb(
      btnUpdate_,
      [](lv_event_t* e) {
        auto* self = static_cast<AppUi*>(lv_event_get_user_data(e));
        if (self && !self->otaBusy_ && self->callbacks_.onCheckUpdateButton) {
          self->callbacks_.onCheckUpdateButton();
        }
      },
      LV_EVENT_CLICKED,
      this);

  btnUpdateLabel_ = lv_label_create(btnUpdate_);
  lv_label_set_text(btnUpdateLabel_, "Mise a jour");
  lv_obj_set_style_text_font(btnUpdateLabel_, &lv_font_montserrat_14, 0);
  lv_obj_center(btnUpdateLabel_);
}

void AppUi::createWifiModal() {
  lv_obj_t* scr = lv_screen_active();
  wifiModalOverlay_ = lv_obj_create(scr);
  lv_obj_set_size(wifiModalOverlay_, 320, 240);
  lv_obj_set_pos(wifiModalOverlay_, 0, 0);
  lv_obj_set_style_bg_color(wifiModalOverlay_, lv_color_hex(0x0F172A), 0);
  lv_obj_set_style_bg_opa(wifiModalOverlay_, LV_OPA_70, 0);
  lv_obj_set_style_border_width(wifiModalOverlay_, 0, 0);
  lv_obj_set_style_radius(wifiModalOverlay_, 0, 0);
  lv_obj_remove_flag(wifiModalOverlay_, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* card = lv_obj_create(wifiModalOverlay_);
  lv_obj_set_size(card, 286, 196);
  lv_obj_center(card);
  lv_obj_set_style_bg_color(card, lv_color_hex(kColorSurface), 0);
  lv_obj_set_style_radius(card, 12, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(kColorBorder), 0);
  lv_obj_set_style_pad_all(card, 14, 0);
  lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* title = lv_label_create(card);
  lv_label_set_text(title, "Configuration Wi-Fi");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(kColorText), 0);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

  wifiModalInfoLabel_ = lv_label_create(card);
  lv_label_set_text(wifiModalInfoLabel_, "");
  lv_label_set_long_mode(wifiModalInfoLabel_, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(wifiModalInfoLabel_, 256);
  lv_obj_set_style_text_font(wifiModalInfoLabel_, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(wifiModalInfoLabel_, lv_color_hex(kColorMuted), 0);
  lv_obj_align(wifiModalInfoLabel_, LV_ALIGN_TOP_LEFT, 0, 28);

  lv_obj_t* closeBtn = lv_button_create(card);
  lv_obj_set_size(closeBtn, 120, 36);
  lv_obj_align(closeBtn, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_radius(closeBtn, 8, 0);
  lv_obj_set_style_bg_color(closeBtn, lv_color_hex(0x475569), 0);
  lv_obj_add_event_cb(
      closeBtn,
      [](lv_event_t* e) {
        auto* self = static_cast<AppUi*>(lv_event_get_user_data(e));
        if (self && self->callbacks_.onWifiCancel) {
          self->callbacks_.onWifiCancel();
        }
      },
      LV_EVENT_CLICKED,
      this);

  lv_obj_t* closeLbl = lv_label_create(closeBtn);
  lv_label_set_text(closeLbl, "Fermer");
  lv_obj_center(closeLbl);

  lv_obj_add_flag(wifiModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::createConfirmModal() {
  lv_obj_t* scr = lv_screen_active();
  confirmModalOverlay_ = lv_obj_create(scr);
  lv_obj_set_size(confirmModalOverlay_, 320, 240);
  lv_obj_set_pos(confirmModalOverlay_, 0, 0);
  lv_obj_set_style_bg_color(confirmModalOverlay_, lv_color_hex(0x0F172A), 0);
  lv_obj_set_style_bg_opa(confirmModalOverlay_, LV_OPA_70, 0);
  lv_obj_set_style_border_width(confirmModalOverlay_, 0, 0);
  lv_obj_set_style_radius(confirmModalOverlay_, 0, 0);
  lv_obj_remove_flag(confirmModalOverlay_, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* card = lv_obj_create(confirmModalOverlay_);
  lv_obj_set_size(card, 286, 180);
  lv_obj_center(card);
  lv_obj_set_style_bg_color(card, lv_color_hex(kColorSurface), 0);
  lv_obj_set_style_radius(card, 12, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(kColorBorder), 0);
  lv_obj_set_style_pad_all(card, 14, 0);
  lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* title = lv_label_create(card);
  lv_label_set_text(title, "Mise a jour disponible");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(title, lv_color_hex(kColorText), 0);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 0);

  confirmModalBodyLabel_ = lv_label_create(card);
  lv_label_set_text(confirmModalBodyLabel_, "");
  lv_label_set_long_mode(confirmModalBodyLabel_, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(confirmModalBodyLabel_, 256);
  lv_obj_set_style_text_font(confirmModalBodyLabel_, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(confirmModalBodyLabel_, lv_color_hex(kColorMuted), 0);
  lv_obj_align(confirmModalBodyLabel_, LV_ALIGN_TOP_LEFT, 0, 30);

  lv_obj_t* cancelBtn = lv_button_create(card);
  lv_obj_set_size(cancelBtn, 118, 38);
  lv_obj_align(cancelBtn, LV_ALIGN_BOTTOM_LEFT, 0, 0);
  lv_obj_set_style_radius(cancelBtn, 8, 0);
  lv_obj_set_style_bg_color(cancelBtn, lv_color_hex(0x64748B), 0);
  lv_obj_add_event_cb(
      cancelBtn,
      [](lv_event_t* e) {
        auto* self = static_cast<AppUi*>(lv_event_get_user_data(e));
        if (self) {
          self->hideConfirmModal();
          if (self->callbacks_.onCancelInstall) {
            self->callbacks_.onCancelInstall();
          }
        }
      },
      LV_EVENT_CLICKED,
      this);

  lv_obj_t* cancelLbl = lv_label_create(cancelBtn);
  lv_label_set_text(cancelLbl, "Annuler");
  lv_obj_center(cancelLbl);

  lv_obj_t* installBtn = lv_button_create(card);
  lv_obj_set_size(installBtn, 118, 38);
  lv_obj_align(installBtn, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
  lv_obj_set_style_radius(installBtn, 8, 0);
  lv_obj_set_style_bg_color(installBtn, lv_color_hex(kColorOk), 0);
  lv_obj_add_event_cb(
      installBtn,
      [](lv_event_t* e) {
        auto* self = static_cast<AppUi*>(lv_event_get_user_data(e));
        if (self) {
          self->hideConfirmModal();
          if (self->callbacks_.onConfirmInstall) {
            self->callbacks_.onConfirmInstall();
          }
        }
      },
      LV_EVENT_CLICKED,
      this);

  lv_obj_t* installLbl = lv_label_create(installBtn);
  lv_label_set_text(installLbl, "Installer");
  lv_obj_center(installLbl);

  lv_obj_add_flag(confirmModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::showWifiModal(const String& apSsid, const String& apPass, const String& ip) {
  char buf[200];
  snprintf(buf,
           sizeof(buf),
           "1. Connectez-vous au Wi-Fi:\n   %s\n2. Mot de passe: %s\n3. Ouvrez: http://%s",
           apSsid.c_str(),
           apPass.c_str(),
           ip.c_str());
  lv_label_set_text(wifiModalInfoLabel_, buf);
  lv_obj_remove_flag(wifiModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::hideWifiModal() {
  lv_obj_add_flag(wifiModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::showConfirmModal(const char* newVersion, uint32_t firmwareSizeBytes) {
  char buf[200];
  const uint32_t sizeKiB = (firmwareSizeBytes + 1023U) / 1024U;
  snprintf(buf,
           sizeof(buf),
           "Version actuelle: v%s\nNouvelle version: v%s (%u KiB)\n\nInstaller maintenant ?",
           APP_VERSION,
           newVersion,
           static_cast<unsigned>(sizeKiB));
  lv_label_set_text(confirmModalBodyLabel_, buf);
  lv_obj_remove_flag(confirmModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::hideConfirmModal() {
  lv_obj_add_flag(confirmModalOverlay_, LV_OBJ_FLAG_HIDDEN);
}

void AppUi::updateWifiStatus(WifiPortalState state,
                             const String& ip,
                             const String& apSsid,
                             const String& apPass) {
  if (state == lastWifiState_ && ip == lastIp_) {
    return;
  }
  lastWifiState_ = state;
  lastIp_ = ip;

  char ipBuf[40];
  snprintf(ipBuf, sizeof(ipBuf), "IP: %s", ip.c_str());
  lv_label_set_text(ipLabel_, ipBuf);

  switch (state) {
    case WifiPortalState::CONNECTED:
      lv_obj_set_style_bg_color(wifiPill_, lv_color_hex(kColorOk), 0);
      lv_label_set_text(wifiPillLabel_, "Wi-Fi: OK");
      hideWifiModal();
      break;
    case WifiPortalState::CONNECTING:
      lv_obj_set_style_bg_color(wifiPill_, lv_color_hex(kColorWarn), 0);
      lv_label_set_text(wifiPillLabel_, "Connexion...");
      hideWifiModal();
      break;
    case WifiPortalState::PORTAL_ACTIVE:
      lv_obj_set_style_bg_color(wifiPill_, lv_color_hex(0x2563EB), 0);
      lv_label_set_text(wifiPillLabel_, "Mode Setup");
      showWifiModal(apSsid, apPass, ip);
      break;
    case WifiPortalState::DISCONNECTED:
    default:
      lv_obj_set_style_bg_color(wifiPill_, lv_color_hex(kColorNeutral), 0);
      lv_label_set_text(wifiPillLabel_, "Wi-Fi: Off");
      hideWifiModal();
      break;
  }
}

void AppUi::applyOtaEvent(const UiOtaSnapshot& ev) {
  using esp32_app_update::UpdateState;

  switch (ev.state) {
    case UpdateState::IDLE:
      otaBusy_ = false;
      lv_label_set_text(updateStateLabel_, "OTA: Pret");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorAccent), 0);
      lv_label_set_text(updateDetailLabel_, "Touchez 'Mise a jour'\npour verifier.");
      lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      break;

    case UpdateState::CHECKING:
      otaBusy_ = true;
      lv_label_set_text(updateStateLabel_, "Verification...");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorWarn), 0);
      lv_label_set_text(updateDetailLabel_, "Lecture manifeste HTTPS");
      lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      break;

    case UpdateState::UP_TO_DATE:
      otaBusy_ = false;
      lv_label_set_text(updateStateLabel_, "A jour");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorOk), 0);
      lv_label_set_text(updateDetailLabel_, "Version v" APP_VERSION " a jour.");
      lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      break;

    case UpdateState::AVAILABLE:
      otaBusy_ = false;
      lv_label_set_text(updateStateLabel_, "Dispo!");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(0x2563EB), 0);
      lv_label_set_text(updateDetailLabel_, ev.message);
      lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      showConfirmModal(ev.availableVersion, ev.bytesTotal);
      break;

    case UpdateState::DOWNLOADING: {
      otaBusy_ = true;
      char pctBuf[32];
      snprintf(pctBuf, sizeof(pctBuf), "Telechargement %u%%", static_cast<unsigned>(ev.progress));
      lv_label_set_text(updateStateLabel_, pctBuf);
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(0x2563EB), 0);
      lv_label_set_text(updateDetailLabel_, "Ne pas couper USB/alim.");
      lv_obj_remove_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      lv_bar_set_value(progressBar_, ev.progress, LV_ANIM_OFF);
      break;
    }

    case UpdateState::VERIFYING:
      otaBusy_ = true;
      lv_label_set_text(updateStateLabel_, "Verif SHA-256...");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorWarn), 0);
      lv_label_set_text(updateDetailLabel_, "Controle integrite...");
      lv_obj_remove_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      lv_bar_set_value(progressBar_, 100, LV_ANIM_OFF);
      break;

    case UpdateState::INSTALLING:
      otaBusy_ = true;
      lv_label_set_text(updateStateLabel_, "Activation...");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorOk), 0);
      lv_label_set_text(updateDetailLabel_, "Validation partition OTA");
      break;

    case UpdateState::SUCCESS:
      otaBusy_ = true;
      lv_label_set_text(updateStateLabel_, "Succes!");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorOk), 0);
      lv_label_set_text(updateDetailLabel_, "Redemarrage en cours...");
      break;

    case UpdateState::ERROR:
      otaBusy_ = false;
      lv_label_set_text(updateStateLabel_, "Erreur OTA");
      lv_obj_set_style_text_color(updateStateLabel_, lv_color_hex(kColorErr), 0);
      lv_label_set_text(updateDetailLabel_, ev.message);
      lv_obj_add_flag(progressBar_, LV_OBJ_FLAG_HIDDEN);
      break;
  }
}
