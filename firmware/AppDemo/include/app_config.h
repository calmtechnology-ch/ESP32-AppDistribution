#pragma once

#ifndef APP_ID
#define APP_ID "ch.calmtechnology.appdemo"
#endif

#ifndef APP_NAME
#define APP_NAME "AppDemo"
#endif

#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif

#ifndef APP_BOARD
#define APP_BOARD "m5stack-cores3"
#endif

#ifndef APP_CHIP
#define APP_CHIP "ESP32-S3"
#endif

#ifndef APP_CIRCLE_COLOR_HEX
#define APP_CIRCLE_COLOR_HEX 0x2563EB
#endif

#ifndef APP_CIRCLE_COLOR_NAME
#define APP_CIRCLE_COLOR_NAME "Blue"
#endif

#ifndef APP_UPDATE_MANIFEST_URL
#define APP_UPDATE_MANIFEST_URL \
  "https://calmtechnology-ch.github.io/ESP32-AppDistribution/apps/appdemo/update.json"
#endif

namespace app_config {
constexpr uint32_t kSerialBaud = 115200U;
constexpr int32_t kScreenWidth = 320;
constexpr int32_t kScreenHeight = 240;
constexpr int32_t kLvglBufLines = 24;
constexpr uint32_t kOtaTaskStackBytes = 12288U;
constexpr uint32_t kWifiConnectTimeoutMs = 15000U;
constexpr const char* kNvsNamespace = "appdemo_wifi";
constexpr const char* kPortalApSsid = "AppDemo-Setup";
}  // namespace app_config
