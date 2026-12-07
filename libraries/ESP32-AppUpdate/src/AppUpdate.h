#pragma once

#include <Arduino.h>
#include <cstdint>
#include <functional>

namespace esp32_app_update {

enum class UpdateState : uint8_t {
  IDLE = 0,
  CHECKING,
  UP_TO_DATE,
  AVAILABLE,
  DOWNLOADING,
  VERIFYING,
  INSTALLING,
  SUCCESS,
  ERROR
};

const char* stateToString(UpdateState state);

struct MemorySnapshot {
  uint32_t freeSram = 0;
  uint32_t minFreeSram = 0;
  uint32_t largestFreeBlock = 0;
  uint32_t freePsram = 0;
};

struct UpdateDiagnostics {
  MemorySnapshot before;
  MemorySnapshot during;
  MemorySnapshot after;
  uint32_t firmwareSize = 0;
  uint32_t otaPartitionSize = 0;
  uint32_t downloadDurationMs = 0;
  uint32_t totalDurationMs = 0;
  char runningPartition[17] = {0};
  char targetPartition[17] = {0};
  bool duringCaptured = false;
};

struct UpdateManifestInfo {
  bool valid = false;
  String appId;
  String appName;
  String version;
  String chip;
  String board;
  String firmwareUrl;
  uint32_t firmwareSize = 0;
  String firmwareSha256;
  String releaseNotesFr;
  String releaseNotesEn;
};

struct UpdateEvent {
  UpdateState state = UpdateState::IDLE;
  uint8_t progressPercent = 0;
  uint32_t bytesDownloaded = 0;
  uint32_t bytesTotal = 0;
  String availableVersion;
  String message;
};

struct UpdateConfig {
  String appId;
  String currentVersion;
  String board;
  String chip = "ESP32-S3";
  String manifestUrl;
  const char* rootCaPem = nullptr;  // nullptr -> uses built-in DefaultRootCAs bundle
  uint32_t httpTimeoutMs = 15000;
  bool autoRebootOnSuccess = true;
  uint32_t rebootDelayMs = 1200;
};

using EventCallback = std::function<void(const UpdateEvent&)>;
using LogCallback = std::function<void(const char*)>;

class AppUpdater {
 public:
  AppUpdater() = default;

  void begin(const UpdateConfig& config);
  void onEvent(EventCallback cb);
  void onLog(LogCallback cb);

  // Checks update.json over HTTPS with TLS verification.
  // Transitions to UP_TO_DATE, AVAILABLE, or ERROR. Never installs automatically.
  bool checkForUpdate();

  // Installs the update previously validated by checkForUpdate().
  // Requires explicit caller/user confirmation (state must be AVAILABLE).
  // Streams chunks directly to inactive OTA partition and verifies SHA-256
  // strictly before activating the new boot partition.
  bool installAvailableUpdate();

  // Resets state to IDLE (e.g. if user declines available update or dismisses error).
  void reset();

  UpdateState getState() const { return state_; }
  const UpdateManifestInfo& getAvailableManifest() const { return manifest_; }
  const UpdateDiagnostics& getLastDiagnostics() const { return diagnostics_; }
  const String& getLastError() const { return lastError_; }

  static MemorySnapshot captureMemorySnapshot();
  static int compareSemVer(const String& a, const String& b);

 private:
  void emitEvent(UpdateState state,
                 uint8_t progressPercent,
                 uint32_t bytesDownloaded,
                 uint32_t bytesTotal,
                 const String& message);
  void setError(const String& errorMsg);
  void logf(const char* fmt, ...) const;
  void logMemorySnapshot(const char* phase, const MemorySnapshot& snap) const;
  String resolveFirmwareUrl(const String& manifestUrl, const String& rawUrl) const;
  bool parseAndValidateManifest(const String& jsonPayload, UpdateManifestInfo& outInfo);

  UpdateConfig config_;
  EventCallback eventCb_;
  LogCallback logCb_;
  UpdateState state_ = UpdateState::IDLE;
  UpdateManifestInfo manifest_;
  UpdateDiagnostics diagnostics_;
  String lastError_;
};

}  // namespace esp32_app_update
