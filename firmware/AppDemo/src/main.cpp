#include <Arduino.h>
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <lvgl.h>

#include "AppUi.h"
#include "AppUpdate.h"
#include "WifiPortal.h"
#include "app_config.h"

namespace {

enum class OtaCommand : uint8_t {
  CHECK = 1,
  INSTALL = 2,
  RESET = 3
};

QueueHandle_t gOtaCmdQueue = nullptr;
QueueHandle_t gOtaEventQueue = nullptr;

esp32_app_update::AppUpdater gUpdater;
WifiPortal gWifiPortal;
AppUi gAppUi;

void* gLvglDrawBuf = nullptr;

uint32_t lvglTickCb() {
  return millis();
}

void lvglFlushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_map) {
  const uint32_t w = static_cast<uint32_t>(area->x2 - area->x1 + 1);
  const uint32_t h = static_cast<uint32_t>(area->y2 - area->y1 + 1);

  M5.Display.startWrite();
  M5.Display.setAddrWindow(area->x1, area->y1, w, h);
  M5.Display.writePixels(reinterpret_cast<uint16_t*>(px_map), w * h, true);
  M5.Display.endWrite();

  lv_display_flush_ready(disp);
}

void lvglTouchReadCb(lv_indev_t* /*indev*/, lv_indev_data_t* data) {
  M5.update();
  const auto detail = M5.Touch.getDetail();
  if (detail.isPressed()) {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = detail.x;
    data->point.y = detail.y;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

bool initLvglDisplay() {
  lv_init();
  lv_tick_set_cb(lvglTickCb);

  const size_t bufBytes = static_cast<size_t>(app_config::kScreenWidth) *
                          static_cast<size_t>(app_config::kLvglBufLines) * sizeof(uint16_t);
  gLvglDrawBuf = heap_caps_malloc(bufBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  if (!gLvglDrawBuf) {
    Serial.println("[LVGL] Failed to allocate DMA draw buffer");
    return false;
  }

  lv_display_t* disp = lv_display_create(app_config::kScreenWidth, app_config::kScreenHeight);
  lv_display_set_buffers(disp, gLvglDrawBuf, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, lvglFlushCb);

  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, lvglTouchReadCb);
  return true;
}

void otaWorkerTask(void* /*param*/) {
  OtaCommand cmd;
  for (;;) {
    if (xQueueReceive(gOtaCmdQueue, &cmd, portMAX_DELAY) == pdTRUE) {
      if (cmd == OtaCommand::CHECK) {
        gUpdater.checkForUpdate();
      } else if (cmd == OtaCommand::INSTALL) {
        gUpdater.installAvailableUpdate();
      } else if (cmd == OtaCommand::RESET) {
        gUpdater.reset();
      }
    }
  }
}

void logBootDiagnostics() {
  const auto mem = esp32_app_update::AppUpdater::captureMemorySnapshot();
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);

  Serial.println("====================================================");
  Serial.printf("[AppDemo] %s v%s (%s circle) | Board: %s\n",
                APP_NAME,
                APP_VERSION,
                APP_CIRCLE_COLOR_NAME,
                APP_BOARD);
  Serial.printf("[AppDemo] PSRAM found=%s | free=%u B\n",
                psramFound() ? "YES" : "NO",
                static_cast<unsigned>(mem.freePsram));
  Serial.printf("[AppDemo] SRAM free=%u B | min=%u B | largest=%u B\n",
                static_cast<unsigned>(mem.freeSram),
                static_cast<unsigned>(mem.minFreeSram),
                static_cast<unsigned>(mem.largestFreeBlock));
  Serial.printf("[AppDemo] Running part=%s (%u B) | Next OTA=%s (%u B)\n",
                running ? running->label : "none",
                running ? static_cast<unsigned>(running->size) : 0U,
                next ? next->label : "none",
                next ? static_cast<unsigned>(next->size) : 0U);
  Serial.println("====================================================");
}

void postOtaCommand(OtaCommand cmd) {
  if (gOtaCmdQueue) {
    xQueueSend(gOtaCmdQueue, &cmd, 0);
  }
}

}  // namespace

void setup() {
  Serial.begin(app_config::kSerialBaud);
  delay(200);

  auto cfg = M5.config();
  cfg.serial_baudrate = 0;  // CORES3-005: Serial.begin already called above
  cfg.internal_mic = false;
  cfg.internal_spk = false;
  M5.begin(cfg);
  M5.Display.setRotation(0);  // Native CoreS3 320x240 landscape (NEVER setRotation(1))
  M5.Display.setBrightness(180);

  logBootDiagnostics();

  if (!initLvglDisplay()) {
    M5.Display.fillScreen(TFT_RED);
    M5.Display.drawString("LVGL init failed", 10, 10);
    return;
  }

  gOtaCmdQueue = xQueueCreate(4, sizeof(OtaCommand));
  gOtaEventQueue = xQueueCreate(8, sizeof(UiOtaSnapshot));

  esp32_app_update::UpdateConfig updCfg;
  updCfg.appId = APP_ID;
  updCfg.currentVersion = APP_VERSION;
  updCfg.board = APP_BOARD;
  updCfg.chip = APP_CHIP;
  updCfg.manifestUrl = APP_UPDATE_MANIFEST_URL;
  updCfg.autoRebootOnSuccess = true;
  updCfg.rebootDelayMs = 1200;

  gUpdater.begin(updCfg);
  gUpdater.onEvent([](const esp32_app_update::UpdateEvent& ev) {
    UiOtaSnapshot snap;
    snap.state = ev.state;
    snap.progress = ev.progressPercent;
    snap.bytesTotal = ev.bytesTotal;
    strncpy(snap.availableVersion, ev.availableVersion.c_str(), sizeof(snap.availableVersion) - 1);
    strncpy(snap.message, ev.message.c_str(), sizeof(snap.message) - 1);
    if (gOtaEventQueue) {
      xQueueSend(gOtaEventQueue, &snap, 0);
    }
  });

  xTaskCreatePinnedToCore(
      otaWorkerTask, "ota_worker", app_config::kOtaTaskStackBytes, nullptr, 1, nullptr, 0);

  AppUi::Callbacks uiCallbacks;
  uiCallbacks.onWifiButton = []() { gWifiPortal.startPortal(); };
  uiCallbacks.onWifiCancel = []() { gWifiPortal.stopPortal(true); };
  uiCallbacks.onCheckUpdateButton = []() { postOtaCommand(OtaCommand::CHECK); };
  uiCallbacks.onConfirmInstall = []() { postOtaCommand(OtaCommand::INSTALL); };
  uiCallbacks.onCancelInstall = []() { postOtaCommand(OtaCommand::RESET); };

  gAppUi.build(uiCallbacks);
  gWifiPortal.begin();
}

void loop() {
  gWifiPortal.loop();

  gAppUi.updateWifiStatus(gWifiPortal.getState(),
                          gWifiPortal.getIpAddress(),
                          gWifiPortal.getApSsid(),
                          gWifiPortal.getApPassword());

  UiOtaSnapshot snap;
  while (gOtaEventQueue && xQueueReceive(gOtaEventQueue, &snap, 0) == pdTRUE) {
    gAppUi.applyOtaEvent(snap);
  }

  lv_timer_handler();
  delay(5);
}
