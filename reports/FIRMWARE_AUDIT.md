# Firmware Audit Report — ESP32-AppDistribution / AppDemo

## Résumé opérationnel (< 1 minute)

- **Évaluation globale :** Architecture propre, modulaire et conforme aux contraintes CoreS3 / LVGL 9 / OTA HTTPS. Les deux variantes (`cores3_v0_1_0` et `cores3_v0_1_1`) compilent sans erreur ni avertissement (`-Wall -Wextra`). Aucun défaut `CRITICAL` ou `HIGH` confirmé en analyse statique, mais **aucun test matériel n'a encore été exécuté**.
- **Comptage des constats par sévérité :** `CRITICAL`: 0 | `HIGH`: 0 | `MEDIUM`: 2 (`POTENTIAL`) | `LOW`: 2 (`RECOMMENDATION`)
- **Top 3 actions prioritaires :**
  1. Vérifier sur matériel réel CoreS3 la poignée de main TLS HTTPS vers GitHub Pages (`ISRG Root X1`) et la marge de pile de la tâche `ota_worker` (`12 288 B`).
  2. Vérifier sur écran physique l'ordre des canaux couleur RGB565 (`writePixels(..., true)` : bleu vs rouge) et le rendu du cercle/cartes arrondies (`LV_DRAW_SW_COMPLEX 1`).
  3. Valider le scénario complet USB `v0.1.0` → Wi-Fi → OTA `v0.1.1` → redémarrage → persistance NVS.
- **Risques nécessitant mesure matérielle :** Consommation SRAM minimale pendant TLS + OTA + LVGL simultanés, marge de pile FreeRTOS (`uxTaskGetStackHighWaterMark`), comportement réseau lors d'une coupure Wi-Fi en cours de téléchargement.
- **Prochaine action recommandée :** Exécuter le plan de validation matérielle `QUICK` ([`reports/HARDWARE_TEST_CHECKLIST.md`](HARDWARE_TEST_CHECKLIST.md)) sur un M5Stack CoreS3 physique.

---

## Traçabilité

| Champ | Valeur |
| :--- | :--- |
| Projet | `ESP32-AppDistribution` (`AppDemo` + `ESP32-AppUpdate`) |
| Version déclarée | `0.1.0` (USB) / `0.1.1` (OTA) |
| Version skill audit | `cores3-firmware-audit 0.1.0.1` |
| Date de génération | `2026-12-07` |
| Commit Git analysé | `UNKNOWN` (dépôt Git non encore initialisé) |
| État de l'arbre de travail | `UNKNOWN` (hors Git) |
| Matériel cible | M5Stack CoreS3 (ESP32-S3, 16 MB Quad Flash, 8 MB Quad PSRAM, ILI9342C 320×240, FT6336U) |
| Mode d'audit | Analyse statique + compilation explicitement autorisée par le cahier des charges |
| Build Check | **`BUILD PASSED`** (`cores3_v0_1_0` et `cores3_v0_1_1`, PlatformIO `6.2.0`, `espressif32@6.9.0`) |
| Dépendances locales | `lib_extra_dirs = ../../libraries` (`ESP32-AppUpdate @ 0.1.0`) |

---

## Résultats de compilation observés

| Environnement | Statut | RAM (SRAM statique) | Flash (partition `ota_0` 3 145 728 B) | Avertissements `-Wall -Wextra` |
| :--- | :--- | :--- | :--- | :--- |
| `cores3_v0_1_0` | `BUILD PASSED` | `35.5%` (`116 280 B` / `327 680 B`) | `41.9%` (`1 317 785 B` / `3 145 728 B`) | `0` |
| `cores3_v0_1_1` | `BUILD PASSED` | `35.5%` (`116 280 B` / `327 680 B`) | `41.9%` (`1 317 785 B` / `3 145 728 B`) | `0` |

*Commande `elf2image` observée :* `--chip esp32s3 elf2image --flash_mode qio --flash_size 16MB` (`PIO-002` conforme).

---

## Domaines inspectés

| Domaine | Statut | Observations clés |
| :--- | :--- | :--- |
| Architecture & séparation | OK | `ESP32-AppUpdate` est strictement indépendant de `M5Unified` et `LVGL`. |
| Configuration PlatformIO & CoreS3 | OK | Versions épinglées (`espressif32@6.9.0`, `M5Unified@0.2.5`, `M5GFX@0.3.1`, `lvgl@9.2.2`, `ArduinoJson@7.2.1`), `qio_qspi`, `16MB`, `partitions.csv` dual-OTA 3 Mio, `cfg.serial_baudrate = 0` (`CORES3-005`), `setRotation(0)`. |
| LVGL 9 & Tactile | OK | Strictement LVGL 9 (`lv_display_create`, `lv_indev_create`, `lv_screen_active`, `lv_button_create`), `LV_DRAW_SW_COMPLEX 1` (`LVGL-001`), propriété mono-tâche dans `loop()`. |
| Audio / Caméra / IMU / SD | Not applicable | Non utilisés par `AppDemo` (`internal_mic = false`, `internal_spk = false`). |
| OTA HTTPS, TLS & SHA-256 | OK | HTTPS obligatoire, validation TLS par Root CA bundle (aucun `setInsecure()`), flux 4 KiB (jamais en RAM complète), contrôle `0xE9` + SHA-256 strict avant `esp_ota_set_boot_partition()`. |
| FreeRTOS & Concurrence | OK | Tâche `ota_worker` dédiée sur Core 0 (`12 288 B`), communication par files FreeRTOS (`gOtaCmdQueue`, `gOtaEventQueue`) avec structs POD sans partage de `String`. |
| Persistance NVS & Secrets | OK | Identifiants Wi-Fi enregistrés dynamiquement dans NVS (`appdemo_wifi`). Aucun secret en dur dans le code source ; `secrets.h` ignoré dans `.gitignore`. |

---

## Constats détaillés

### `AUD-001` — Marge de pile TLS de la tâche `ota_worker` non mesurée sur matériel
- **Classification :** `POTENTIAL`
- **Sévérité :** `MEDIUM`
- **Emplacement :** `firmware/AppDemo/include/app_config.h:L37` et `firmware/AppDemo/src/main.cpp:L164-L165`
- **Description :** La tâche `ota_worker` qui exécute `WiFiClientSecure` (mbedTLS) + `HTTPClient` + `ArduinoJson` + `esp_ota_*` est allouée avec une pile de `12 288` octets.
- **Conséquences potentielles :** Si la chaîne de certificats TLS ou une redirection HTTPS consomme plus de pile que prévu, un débordement de pile FreeRTOS pourrait provoquer un crash (`Stack canary watchpoint triggered`).
- **Preuve :** `constexpr uint32_t kOtaTaskStackBytes = 12288U;`
- **Vérification proposée :** Mesurer `uxTaskGetStackHighWaterMark(nullptr)` à la fin de `checkForUpdate()` et `installAvailableUpdate()` lors du test matériel `HW-005`/`HW-006`.

### `AUD-002` — Absence d'horloge NTP pour validation de la date d'expiration des certificats TLS
- **Classification :** `POTENTIAL`
- **Sévérité :** `MEDIUM`
- **Emplacement :** `libraries/ESP32-AppUpdate/src/AppUpdate.cpp:L313-L314` et `L415-L416`
- **Description :** `WiFiClientSecure` valide la chaîne de signature cryptographique par rapport aux Root CA embarqués, mais `AppDemo` ne synchronise pas l'horloge système via SNTP avant l'appel HTTPS.
- **Conséquences potentielles :** Sans synchronisation NTP, mbedTLS ne vérifie pas l'expiration temporelle (`notBefore`/`notAfter`) des certificats serveurs, bien que la chaîne de confiance cryptographique reste vérifiée.
- **Preuve :** `client.setCACert(config_.rootCaPem ? config_.rootCaPem : kDefaultRootCaBundle);`
- **Vérification proposée :** Acceptable pour le PoC v0.1.0 ; envisager une synchronisation SNTP rapide après connexion Wi-Fi dans une version ultérieure (`v0.2.0`).

### `AUD-003` — Ordre des octets RGB565 à confirmer visuellement sur CoreS3
- **Classification :** `RECOMMENDATION`
- **Sévérité :** `LOW`
- **Emplacement :** `firmware/AppDemo/src/main.cpp:L35`
- **Description :** `M5.Display.writePixels(reinterpret_cast<uint16_t*>(px_map), w * h, true);` active le swap d'octets RGB565 pour la dalle SPI ILI9342C.
- **Conséquences potentielles :** Si la dalle attendait l'ordre inverse, le cercle bleu (`0x2563EB`) apparaîtrait rouge/orange.
- **Preuve :** `M5.Display.writePixels(..., true);`
- **Vérification proposée :** Vérifier visuellement lors du test matériel `HW-002` que le cercle v0.1.0 est bien bleu et v0.1.1 bien vert.

### `AUD-004` — Rollback automatique au démarrage non configuré en v0.1.0
- **Classification :** `RECOMMENDATION`
- **Sévérité :** `LOW`
- **Emplacement :** `libraries/ESP32-AppUpdate/src/AppUpdate.cpp:L571-L575`
- **Description :** `AppUpdater` active la partition cible via `esp_ota_set_boot_partition(nextPart)` sans rollback bootloader (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` non actif dans le bootloader Arduino-ESP32 par défaut).
- **Conséquences potentielles :** Un firmware valide cryptographiquement mais présentant un bug applicatif au démarrage nécessiterait une récupération USB.
- **Preuve :** Comportement explicitement documenté dans `README.md` et `docs/index.html` (conformément au cahier des charges).
- **Vérification proposée :** Prévoir un bootloader avec rollback + appel `esp_ota_mark_app_valid_cancel_rollback()` dans une future version si requis.

---

## Fichiers examinés

- `firmware/AppDemo/platformio.ini`
- `firmware/AppDemo/partitions.csv`
- `firmware/AppDemo/include/app_config.h`
- `firmware/AppDemo/include/lv_conf.h`
- `firmware/AppDemo/src/main.cpp`
- `firmware/AppDemo/src/AppUi.h`, `firmware/AppDemo/src/AppUi.cpp`
- `firmware/AppDemo/src/WifiPortal.h`, `firmware/AppDemo/src/WifiPortal.cpp`
- `libraries/ESP32-AppUpdate/library.json`, `libraries/ESP32-AppUpdate/src/AppUpdate.h`, `libraries/ESP32-AppUpdate/src/AppUpdate.cpp`, `libraries/ESP32-AppUpdate/src/DefaultRootCAs.h`
