# ESP32-AppUpdate

Bibliothèque C++ OTA HTTPS indépendante de l'interface graphique (aucune dépendance à `M5Unified`, `M5GFX` ou `LVGL`) pour cartes ESP32 / ESP32-S3 sous Arduino-ESP32.

## Fonctionnalités

- Lecture du manifeste `update.json` en **HTTPS strict** avec validation des certificats TLS (bundle Root CA intégré : ISRG Root X1, DigiCert Global Root G2, USERTrust RSA CA, ou CA personnalisé via `UpdateConfig::rootCaPem`).
- Vérification de `schema_version`, `app_id`, `hardware.chip`, `hardware.board` / `compatible_boards`, comparaison SemVer (`MAJOR.MINOR.PATCH`).
- Vérification de la partition OTA inactive (`esp_ota_get_next_update_partition`) et de la taille maximale avant téléchargement.
- **Confirmation explicite obligatoire** : `checkForUpdate()` ne lance jamais l'installation ; l'appelant doit invoquer `installAvailableUpdate()` après validation utilisateur.
- Téléchargement progressif par blocs de **4 KiB** (ne charge jamais le firmware complet en RAM) avec vérification de l'octet magique ESP32 (`0xE9`).
- Calcul incrémental **SHA-256** (`mbedtls_sha256_*`) et contrôle strict **avant** appel à `esp_ota_set_boot_partition()`. En cas d'écart, `esp_ota_abort()` annule l'opération sans toucher à la partition active.
- Conservation intégrale de la partition NVS (identifiants Wi-Fi et préférences utilisateur).
- Journalisation et capture des diagnostics mémoire (SRAM libre, SRAM minimale, plus grand bloc contigu, PSRAM libre) avant, pendant et après l'opération, ainsi que les tailles et durées.

> **Note v0.1.0 :** Le rollback automatique (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`) n'est pas configuré ni revendiqué dans cette version.

## États (`UpdateState`)

`IDLE` → `CHECKING` → `UP_TO_DATE` | `AVAILABLE` → `DOWNLOADING` → `VERIFYING` → `INSTALLING` → `SUCCESS` | `ERROR`
