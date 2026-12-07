# Changelog

Toutes les modifications notables de ce projet sont documentées dans ce fichier.

## [0.1.0] - 2026-12-07 (Proof of Concept — en attente de validation matérielle)

### Ajouté
- Bibliothèque C++ **`ESP32-AppUpdate`** (`libraries/ESP32-AppUpdate/`) indépendante de M5Unified et LVGL :
  - Lecture du manifeste `update.json` en HTTPS avec validation TLS (bundle Root CA intégré : ISRG Root X1, DigiCert Global Root G2, USERTrust RSA CA).
  - Comparaison SemVer, contrôle `app_id`, `chip`, `board`/`compatible_boards`, partitionnement OTA et taille maximale.
  - Téléchargement progressif par blocs de 4 KiB (ne charge jamais le firmware complet en RAM), contrôle de l'octet magique `0xE9` et vérification SHA-256 avant appel à `esp_ota_set_boot_partition()`.
  - Machine à états complète (`IDLE`, `CHECKING`, `UP_TO_DATE`, `AVAILABLE`, `DOWNLOADING`, `VERIFYING`, `INSTALLING`, `SUCCESS`, `ERROR`) et diagnostics mémoire/durées avant, pendant et après OTA.
- Application **`AppDemo`** (`firmware/AppDemo/`) pour M5Stack CoreS3 (LVGL 9.2.2, M5Unified 0.2.5, M5GFX 0.3.1, ArduinoJson 7.2.1) :
  - Interface 320×240 paysage (`setRotation(0)`), portail de configuration Wi-Fi non bloquant (`AppDemo-Setup`, stockage NVS), confirmation explicite avant installation OTA.
  - Deux environnements compilés : `cores3_v0_1_0` (cercle bleu) et `cores3_v0_1_1` (cercle vert).
- Outil CLI Node.js **`ESP32-AppBuilder`** (`tools/AppBuilder/`) sans dépendance externe :
  - Validation de la table de partitions binaire, des adresses Flash et de la taille maximale OTA.
  - Génération de `install.bin`, `firmware.bin`, `manifest.json` et `update.json` avec empreintes SHA-256.
- Installateur Web bilingue FR/EN (`docs/`) compatible GitHub Pages utilisant ESP Web Tools `10.1.1`.
- Schémas JSON (`schemas/manifest.schema.json`, `schemas/update.schema.json`).
- Rapports initiaux (`reports/FIRMWARE_AUDIT.md`, `reports/HARDWARE_TEST_PLAN.md`, `reports/HARDWARE_TEST_CHECKLIST.md`, `reports/HARDWARE_VALIDATION.md`, `reports/RELEASE_READINESS.md`).
