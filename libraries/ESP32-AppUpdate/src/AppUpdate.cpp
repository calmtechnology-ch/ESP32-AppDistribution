#include "AppUpdate.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>
#include <mbedtls/sha256.h>
#include <mbedtls/version.h>

#include "DefaultRootCAs.h"

namespace esp32_app_update {

namespace {

constexpr size_t kOtaChunkBytes = 4096U;
constexpr size_t kMaxManifestBytes = 16384U;

struct SemVer {
  int major = 0;
  int minor = 0;
  int patch = 0;
  bool valid = false;
};

SemVer parseSemVer(const String& version) {
  SemVer v;
  int parts[3] = {0, 0, 0};
  int count = 0;
  int start = 0;
  const int len = static_cast<int>(version.length());

  for (int i = 0; i <= len && count < 3; ++i) {
    if (i == len || version[i] == '.') {
      if (i == start) {
        return v;
      }
      int val = 0;
      for (int j = start; j < i; ++j) {
        const char c = version[j];
        if (c < '0' || c > '9') {
          return v;
        }
        val = val * 10 + (c - '0');
      }
      parts[count++] = val;
      start = i + 1;
    }
  }

  if (count != 3 || start <= len) {
    return v;
  }

  v.major = parts[0];
  v.minor = parts[1];
  v.patch = parts[2];
  v.valid = true;
  return v;
}

String toLowerHex(const uint8_t* hash, size_t len) {
  static const char kHex[] = "0123456789abcdef";
  String out;
  out.reserve(len * 2U);
  for (size_t i = 0; i < len; ++i) {
    out += kHex[(hash[i] >> 4U) & 0x0FU];
    out += kHex[hash[i] & 0x0FU];
  }
  return out;
}

bool isValidSha256Hex(const String& hex) {
  if (hex.length() != 64U) {
    return false;
  }
  for (size_t i = 0; i < 64U; ++i) {
    const char c = hex[i];
    const bool isDigit = (c >= '0' && c <= '9');
    const bool isLower = (c >= 'a' && c <= 'f');
    const bool isUpper = (c >= 'A' && c <= 'F');
    if (!isDigit && !isLower && !isUpper) {
      return false;
    }
  }
  return true;
}

int sha256Starts(mbedtls_sha256_context* ctx) {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
  return mbedtls_sha256_starts(ctx, 0);
#else
  return mbedtls_sha256_starts_ret(ctx, 0);
#endif
}

int sha256Update(mbedtls_sha256_context* ctx, const uint8_t* data, size_t len) {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
  return mbedtls_sha256_update(ctx, data, len);
#else
  return mbedtls_sha256_update_ret(ctx, data, len);
#endif
}

int sha256Finish(mbedtls_sha256_context* ctx, uint8_t output[32]) {
#if MBEDTLS_VERSION_NUMBER >= 0x03000000
  return mbedtls_sha256_finish(ctx, output);
#else
  return mbedtls_sha256_finish_ret(ctx, output);
#endif
}

}  // namespace

const char* stateToString(UpdateState state) {
  switch (state) {
    case UpdateState::IDLE:
      return "IDLE";
    case UpdateState::CHECKING:
      return "CHECKING";
    case UpdateState::UP_TO_DATE:
      return "UP_TO_DATE";
    case UpdateState::AVAILABLE:
      return "AVAILABLE";
    case UpdateState::DOWNLOADING:
      return "DOWNLOADING";
    case UpdateState::VERIFYING:
      return "VERIFYING";
    case UpdateState::INSTALLING:
      return "INSTALLING";
    case UpdateState::SUCCESS:
      return "SUCCESS";
    case UpdateState::ERROR:
      return "ERROR";
    default:
      return "UNKNOWN";
  }
}

void AppUpdater::begin(const UpdateConfig& config) {
  config_ = config;
  state_ = UpdateState::IDLE;
  manifest_ = UpdateManifestInfo{};
  diagnostics_ = UpdateDiagnostics{};
  lastError_ = "";
}

void AppUpdater::onEvent(EventCallback cb) {
  eventCb_ = std::move(cb);
}

void AppUpdater::onLog(LogCallback cb) {
  logCb_ = std::move(cb);
}

void AppUpdater::reset() {
  manifest_ = UpdateManifestInfo{};
  lastError_ = "";
  emitEvent(UpdateState::IDLE, 0, 0, 0, "Idle");
}

MemorySnapshot AppUpdater::captureMemorySnapshot() {
  MemorySnapshot snap;
  snap.freeSram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  snap.minFreeSram = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  snap.largestFreeBlock = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  snap.freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  return snap;
}

int AppUpdater::compareSemVer(const String& a, const String& b) {
  const SemVer va = parseSemVer(a);
  const SemVer vb = parseSemVer(b);
  if (!va.valid || !vb.valid) {
    return a.compareTo(b);
  }
  if (va.major != vb.major) return (va.major > vb.major) ? 1 : -1;
  if (va.minor != vb.minor) return (va.minor > vb.minor) ? 1 : -1;
  if (va.patch != vb.patch) return (va.patch > vb.patch) ? 1 : -1;
  return 0;
}

void AppUpdater::emitEvent(UpdateState state,
                           uint8_t progressPercent,
                           uint32_t bytesDownloaded,
                           uint32_t bytesTotal,
                           const String& message) {
  state_ = state;
  if (eventCb_) {
    UpdateEvent ev;
    ev.state = state;
    ev.progressPercent = progressPercent;
    ev.bytesDownloaded = bytesDownloaded;
    ev.bytesTotal = bytesTotal;
    ev.availableVersion = manifest_.version;
    ev.message = message;
    eventCb_(ev);
  }
}

void AppUpdater::setError(const String& errorMsg) {
  lastError_ = errorMsg;
  logf("[AppUpdate][ERROR] %s", errorMsg.c_str());
  emitEvent(UpdateState::ERROR, 0, 0, 0, errorMsg);
}

void AppUpdater::logf(const char* fmt, ...) const {
  char buf[256];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  if (logCb_) {
    logCb_(buf);
  } else {
    Serial.println(buf);
  }
}

void AppUpdater::logMemorySnapshot(const char* phase, const MemorySnapshot& snap) const {
  logf("[AppUpdate][DIAG][%s] SRAM free=%u B | min=%u B | largest=%u B | PSRAM free=%u B",
       phase,
       static_cast<unsigned>(snap.freeSram),
       static_cast<unsigned>(snap.minFreeSram),
       static_cast<unsigned>(snap.largestFreeBlock),
       static_cast<unsigned>(snap.freePsram));
}

String AppUpdater::resolveFirmwareUrl(const String& manifestUrl, const String& rawUrl) const {
  if (rawUrl.startsWith("https://") || rawUrl.startsWith("http://")) {
    return rawUrl;
  }
  const int lastSlash = manifestUrl.lastIndexOf('/');
  if (lastSlash < 0) {
    return rawUrl;
  }
  return manifestUrl.substring(0, lastSlash + 1) + rawUrl;
}

bool AppUpdater::parseAndValidateManifest(const String& jsonPayload, UpdateManifestInfo& outInfo) {
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, jsonPayload);
  if (err) {
    setError(String("Manifest JSON parse failed: ") + err.c_str());
    return false;
  }

  const int schemaVersion = doc["schema_version"] | 0;
  if (schemaVersion != 1) {
    setError("Unsupported manifest schema_version");
    return false;
  }

  outInfo.appId = doc["app_id"] | "";
  outInfo.appName = doc["app_name"] | "";
  outInfo.version = doc["version"] | "";
  outInfo.chip = doc["hardware"]["chip"] | "";
  outInfo.board = doc["hardware"]["board"] | "";
  outInfo.firmwareUrl = resolveFirmwareUrl(config_.manifestUrl, doc["firmware"]["url"] | "");
  outInfo.firmwareSize = doc["firmware"]["size"] | 0U;
  outInfo.firmwareSha256 = doc["firmware"]["sha256"] | "";
  outInfo.firmwareSha256.toLowerCase();
  outInfo.releaseNotesFr = doc["release_notes"]["fr"] | "";
  outInfo.releaseNotesEn = doc["release_notes"]["en"] | "";

  if (outInfo.appId.isEmpty() || outInfo.version.isEmpty() || outInfo.firmwareUrl.isEmpty()) {
    setError("Manifest missing required fields");
    return false;
  }

  if (outInfo.appId != config_.appId) {
    setError("App ID mismatch: expected " + config_.appId + ", got " + outInfo.appId);
    return false;
  }

  if (outInfo.chip != config_.chip) {
    setError("Chip mismatch: expected " + config_.chip + ", got " + outInfo.chip);
    return false;
  }

  bool boardMatched = (outInfo.board == config_.board);
  if (!boardMatched && doc["hardware"]["compatible_boards"].is<JsonArray>()) {
    for (JsonVariant v : doc["hardware"]["compatible_boards"].as<JsonArray>()) {
      if (String(v.as<const char*>()) == config_.board) {
        boardMatched = true;
        break;
      }
    }
  }
  if (!boardMatched) {
    setError("Board mismatch: expected " + config_.board + ", got " + outInfo.board);
    return false;
  }

  if (!outInfo.firmwareUrl.startsWith("https://")) {
    setError("Firmware URL must use HTTPS");
    return false;
  }

  if (outInfo.firmwareSize == 0U) {
    setError("Invalid firmware size in manifest");
    return false;
  }

  if (!isValidSha256Hex(outInfo.firmwareSha256)) {
    setError("Invalid SHA-256 digest in manifest");
    return false;
  }

  const esp_partition_t* runningPart = esp_ota_get_running_partition();
  const esp_partition_t* nextPart = esp_ota_get_next_update_partition(nullptr);
  if (!nextPart) {
    setError("No inactive OTA partition available");
    return false;
  }

  if (runningPart) {
    strncpy(diagnostics_.runningPartition, runningPart->label, sizeof(diagnostics_.runningPartition) - 1);
  }
  strncpy(diagnostics_.targetPartition, nextPart->label, sizeof(diagnostics_.targetPartition) - 1);
  diagnostics_.otaPartitionSize = nextPart->size;
  diagnostics_.firmwareSize = outInfo.firmwareSize;

  if (outInfo.firmwareSize > nextPart->size) {
    setError("Firmware exceeds OTA partition size");
    return false;
  }

  outInfo.valid = true;
  return true;
}

bool AppUpdater::checkForUpdate() {
  lastError_ = "";
  manifest_ = UpdateManifestInfo{};
  diagnostics_ = UpdateDiagnostics{};
  diagnostics_.before = captureMemorySnapshot();
  logMemorySnapshot("CHECK_BEFORE", diagnostics_.before);

  if (WiFi.status() != WL_CONNECTED) {
    setError("Wi-Fi not connected");
    return false;
  }

  if (!config_.manifestUrl.startsWith("https://")) {
    setError("Manifest URL must use HTTPS");
    return false;
  }

  emitEvent(UpdateState::CHECKING, 0, 0, 0, "Checking for updates...");
  logf("[AppUpdate] Fetching manifest: %s", config_.manifestUrl.c_str());

  WiFiClientSecure client;
  client.setCACert(config_.rootCaPem ? config_.rootCaPem : kDefaultRootCaBundle);

  HTTPClient http;
  http.setTimeout(config_.httpTimeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  if (!http.begin(client, config_.manifestUrl)) {
    setError("HTTPS client init failed");
    return false;
  }

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    const String errText = (httpCode < 0)
                               ? (String("Network/TLS error: ") + http.errorToString(httpCode))
                               : (String("HTTP error ") + String(httpCode));
    http.end();
    setError(errText);
    return false;
  }

  const int contentLen = http.getSize();
  if (contentLen > static_cast<int>(kMaxManifestBytes)) {
    http.end();
    setError("Manifest too large");
    return false;
  }

  const String payload = http.getString();
  http.end();

  if (payload.isEmpty() || payload.length() > kMaxManifestBytes) {
    setError("Empty or oversized manifest payload");
    return false;
  }

  UpdateManifestInfo parsed;
  if (!parseAndValidateManifest(payload, parsed)) {
    return false;
  }

  manifest_ = parsed;
  logf("[AppUpdate] Manifest valid: app=%s ver=%s size=%u B target=%s (%u B)",
       manifest_.appId.c_str(),
       manifest_.version.c_str(),
       static_cast<unsigned>(manifest_.firmwareSize),
       diagnostics_.targetPartition,
       static_cast<unsigned>(diagnostics_.otaPartitionSize));

  const int cmp = compareSemVer(manifest_.version, config_.currentVersion);
  if (cmp > 0) {
    emitEvent(UpdateState::AVAILABLE,
              0,
              0,
              manifest_.firmwareSize,
              "Update available: v" + manifest_.version);
    return true;
  }

  emitEvent(UpdateState::UP_TO_DATE, 100, 0, 0, "Up to date (v" + config_.currentVersion + ")");
  return true;
}

bool AppUpdater::installAvailableUpdate() {
  if (state_ != UpdateState::AVAILABLE || !manifest_.valid) {
    setError("No validated update available to install");
    return false;
  }

  if (WiFi.status() != WL_CONNECTED) {
    setError("Wi-Fi not connected");
    return false;
  }

  const uint32_t totalStartMs = millis();
  diagnostics_.before = captureMemorySnapshot();
  diagnostics_.duringCaptured = false;
  logMemorySnapshot("OTA_BEFORE", diagnostics_.before);

  const esp_partition_t* runningPart = esp_ota_get_running_partition();
  const esp_partition_t* nextPart = esp_ota_get_next_update_partition(nullptr);
  if (!nextPart) {
    setError("No inactive OTA partition found");
    return false;
  }

  if (runningPart) {
    strncpy(diagnostics_.runningPartition, runningPart->label, sizeof(diagnostics_.runningPartition) - 1);
  }
  strncpy(diagnostics_.targetPartition, nextPart->label, sizeof(diagnostics_.targetPartition) - 1);
  diagnostics_.otaPartitionSize = nextPart->size;
  diagnostics_.firmwareSize = manifest_.firmwareSize;

  if (manifest_.firmwareSize > nextPart->size) {
    setError("Firmware size exceeds inactive OTA partition");
    return false;
  }

  logf("[AppUpdate] Starting OTA: %s -> partition '%s' (%u / %u B)",
       manifest_.firmwareUrl.c_str(),
       nextPart->label,
       static_cast<unsigned>(manifest_.firmwareSize),
       static_cast<unsigned>(nextPart->size));

  WiFiClientSecure client;
  client.setCACert(config_.rootCaPem ? config_.rootCaPem : kDefaultRootCaBundle);

  HTTPClient http;
  http.setTimeout(config_.httpTimeoutMs);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  if (!http.begin(client, manifest_.firmwareUrl)) {
    setError("HTTPS firmware client init failed");
    return false;
  }

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    const String errText = (httpCode < 0)
                               ? (String("Download TLS/network error: ") + http.errorToString(httpCode))
                               : (String("Download HTTP error ") + String(httpCode));
    http.end();
    setError(errText);
    return false;
  }

  const int contentLen = http.getSize();
  if (contentLen > 0 && static_cast<uint32_t>(contentLen) != manifest_.firmwareSize) {
    http.end();
    setError("HTTP Content-Length does not match manifest size");
    return false;
  }

  esp_ota_handle_t otaHandle = 0;
  esp_err_t otaErr = esp_ota_begin(nextPart, manifest_.firmwareSize, &otaHandle);
  if (otaErr != ESP_OK) {
    http.end();
    setError(String("esp_ota_begin failed: ") + esp_err_to_name(otaErr));
    return false;
  }

  // Allocate a single fixed 4 KiB streaming buffer (never loads full firmware in RAM).
  uint8_t* chunkBuf = static_cast<uint8_t*>(malloc(kOtaChunkBytes));
  if (!chunkBuf) {
    esp_ota_abort(otaHandle);
    http.end();
    setError("Failed to allocate 4 KiB streaming buffer");
    return false;
  }

  mbedtls_sha256_context shaCtx;
  mbedtls_sha256_init(&shaCtx);
  if (sha256Starts(&shaCtx) != 0) {
    free(chunkBuf);
    mbedtls_sha256_free(&shaCtx);
    esp_ota_abort(otaHandle);
    http.end();
    setError("SHA-256 init failed");
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  const uint32_t downloadStartMs = millis();
  uint32_t bytesWritten = 0;
  uint8_t lastReportedPct = 255;
  uint32_t lastActivityMs = millis();

  emitEvent(UpdateState::DOWNLOADING, 0, 0, manifest_.firmwareSize, "Downloading firmware...");

  while (bytesWritten < manifest_.firmwareSize) {
    const size_t avail = static_cast<size_t>(stream->available());
    if (avail > 0) {
      const size_t remaining = manifest_.firmwareSize - bytesWritten;
      const size_t toRead = (avail < kOtaChunkBytes)
                                ? ((avail < remaining) ? avail : remaining)
                                : ((kOtaChunkBytes < remaining) ? kOtaChunkBytes : remaining);
      const int readCount = stream->readBytes(chunkBuf, toRead);
      if (readCount <= 0) {
        if ((millis() - lastActivityMs) > config_.httpTimeoutMs) {
          free(chunkBuf);
          mbedtls_sha256_free(&shaCtx);
          esp_ota_abort(otaHandle);
          http.end();
          setError("Download timed out");
          return false;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
        continue;
      }

      lastActivityMs = millis();

      // Verify ESP32 image magic byte (0xE9) on first chunk.
      if (bytesWritten == 0 && chunkBuf[0] != 0xE9) {
        free(chunkBuf);
        mbedtls_sha256_free(&shaCtx);
        esp_ota_abort(otaHandle);
        http.end();
        setError("Invalid ESP32 binary magic byte (expected 0xE9)");
        return false;
      }

      if (sha256Update(&shaCtx, chunkBuf, static_cast<size_t>(readCount)) != 0) {
        free(chunkBuf);
        mbedtls_sha256_free(&shaCtx);
        esp_ota_abort(otaHandle);
        http.end();
        setError("SHA-256 update failed");
        return false;
      }

      otaErr = esp_ota_write(otaHandle, chunkBuf, static_cast<size_t>(readCount));
      if (otaErr != ESP_OK) {
        free(chunkBuf);
        mbedtls_sha256_free(&shaCtx);
        esp_ota_abort(otaHandle);
        http.end();
        setError(String("esp_ota_write failed: ") + esp_err_to_name(otaErr));
        return false;
      }

      bytesWritten += static_cast<uint32_t>(readCount);

      const uint8_t pct = static_cast<uint8_t>((static_cast<uint64_t>(bytesWritten) * 100ULL) /
                                               static_cast<uint64_t>(manifest_.firmwareSize));

      if (!diagnostics_.duringCaptured && pct >= 50U) {
        diagnostics_.during = captureMemorySnapshot();
        diagnostics_.duringCaptured = true;
        logMemorySnapshot("OTA_DURING_50PCT", diagnostics_.during);
      }

      if (pct != lastReportedPct) {
        lastReportedPct = pct;
        emitEvent(UpdateState::DOWNLOADING,
                  pct,
                  bytesWritten,
                  manifest_.firmwareSize,
                  "Downloading " + String(pct) + "%");
      }
    } else {
      if (!http.connected() && bytesWritten < manifest_.firmwareSize) {
        free(chunkBuf);
        mbedtls_sha256_free(&shaCtx);
        esp_ota_abort(otaHandle);
        http.end();
        setError("Connection closed before full firmware received");
        return false;
      }
      if ((millis() - lastActivityMs) > config_.httpTimeoutMs) {
        free(chunkBuf);
        mbedtls_sha256_free(&shaCtx);
        esp_ota_abort(otaHandle);
        http.end();
        setError("Download stalled (timeout)");
        return false;
      }
      vTaskDelay(pdMS_TO_TICKS(5));
    }

    // Yield periodically to keep FreeRTOS watchdog and UI task responsive.
    vTaskDelay(pdMS_TO_TICKS(1));
  }

  diagnostics_.downloadDurationMs = millis() - downloadStartMs;
  free(chunkBuf);
  http.end();

  if (!diagnostics_.duringCaptured) {
    diagnostics_.during = captureMemorySnapshot();
    diagnostics_.duringCaptured = true;
    logMemorySnapshot("OTA_DURING_END", diagnostics_.during);
  }

  // Strictly verify SHA-256 BEFORE activating the OTA partition.
  emitEvent(UpdateState::VERIFYING, 100, bytesWritten, manifest_.firmwareSize, "Verifying SHA-256...");

  uint8_t computedHash[32] = {0};
  const int finishRes = sha256Finish(&shaCtx, computedHash);
  mbedtls_sha256_free(&shaCtx);
  if (finishRes != 0) {
    esp_ota_abort(otaHandle);
    setError("SHA-256 finalization failed");
    return false;
  }

  const String actualSha256 = toLowerHex(computedHash, sizeof(computedHash));
  logf("[AppUpdate] SHA-256 expected=%s", manifest_.firmwareSha256.c_str());
  logf("[AppUpdate] SHA-256 actual  =%s", actualSha256.c_str());

  if (actualSha256 != manifest_.firmwareSha256) {
    esp_ota_abort(otaHandle);
    setError("SHA-256 verification failed; update aborted");
    return false;
  }

  emitEvent(UpdateState::INSTALLING, 100, bytesWritten, manifest_.firmwareSize, "Activating update...");

  otaErr = esp_ota_end(otaHandle);
  if (otaErr != ESP_OK) {
    setError(String("esp_ota_end image validation failed: ") + esp_err_to_name(otaErr));
    return false;
  }

  otaErr = esp_ota_set_boot_partition(nextPart);
  if (otaErr != ESP_OK) {
    setError(String("esp_ota_set_boot_partition failed: ") + esp_err_to_name(otaErr));
    return false;
  }

  diagnostics_.totalDurationMs = millis() - totalStartMs;
  diagnostics_.after = captureMemorySnapshot();
  logMemorySnapshot("OTA_AFTER", diagnostics_.after);
  logf("[AppUpdate][DIAG] firmware=%u B | ota_part=%u B | download=%u ms | total=%u ms | next_boot=%s",
       static_cast<unsigned>(diagnostics_.firmwareSize),
       static_cast<unsigned>(diagnostics_.otaPartitionSize),
       static_cast<unsigned>(diagnostics_.downloadDurationMs),
       static_cast<unsigned>(diagnostics_.totalDurationMs),
       diagnostics_.targetPartition);

  emitEvent(UpdateState::SUCCESS,
            100,
            bytesWritten,
            manifest_.firmwareSize,
            "Update installed! Rebooting...");

  if (config_.autoRebootOnSuccess) {
    vTaskDelay(pdMS_TO_TICKS(config_.rebootDelayMs));
    esp_restart();
  }

  return true;
}

}  // namespace esp32_app_update
