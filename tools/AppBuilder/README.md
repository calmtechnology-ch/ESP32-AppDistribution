# ESP32-AppBuilder

Outil CLI **Node.js** (sans dépendance npm externe, Node.js >= 18) destiné aux développeurs pour préparer les fichiers de distribution statique à partir de binaires ESP32 / ESP32-S3 déjà compilés (PlatformIO, Arduino IDE, ESP-IDF ou autre).

## Fichiers générés

- `install.bin` : image complète fusionnée à l'adresse `0x0` (`bootloader.bin` + `partitions.bin` + `boot_app0.bin` optionnel + `firmware.bin`) pour le flash USB initial via ESP Web Tools.
- `firmware.bin` : image applicative seule pour les mises à jour OTA HTTPS.
- `manifest.json` : manifeste compatible **ESP Web Tools**.
- `update.json` : manifeste OTA HTTPS conforme à `schemas/update.schema.json` (incluant `app_id`, `version`, empreinte `sha256`, compatibilité matérielle et taille de partition OTA).

## Contrôles effectués

- Octet magique ESP32 (`0xE9`) sur `bootloader.bin` et `firmware.bin`.
- Lecture et validation de la table de partitions binaire (`partitions.bin`) : présence de `nvs`, `otadata`, `ota_0` et `ota_1`.
- Vérification de cohérence entre l'adresse applicative (`0x10000`) et l'offset réel de `ota_0`.
- Vérification qu'aucun segment Flash ne se chevauche lors de la fusion.
- Vérification que `firmware.bin` ne dépasse pas la taille de la partition OTA (`ota_0`/`ota_1`).

## Exemples d'utilisation

### 1. Publication initiale v0.1.0 (USB + OTA)

```bash
node tools/AppBuilder/bin/appbuilder.mjs \
  --app-id ch.calmtechnology.appdemo \
  --app-name AppDemo \
  --version 0.1.0 \
  --chip ESP32-S3 \
  --board m5stack-cores3 \
  --bootloader firmware/AppDemo/.pio/build/cores3_v0_1_0/bootloader.bin \
  --partitions firmware/AppDemo/.pio/build/cores3_v0_1_0/partitions.bin \
  --firmware firmware/AppDemo/.pio/build/cores3_v0_1_0/firmware.bin \
  --base-url https://calmtechnology-ch.github.io/ESP32-AppDistribution/apps/appdemo \
  --notes-fr "Version initiale (cercle bleu)." \
  --notes-en "Initial release (blue circle)." \
  --out docs/apps/appdemo
```

### 2. Publication d'une mise à jour OTA v0.1.1 (en conservant `install.bin` v0.1.0 pour la démo)

```bash
node tools/AppBuilder/bin/appbuilder.mjs \
  --ota-only \
  --app-id ch.calmtechnology.appdemo \
  --app-name AppDemo \
  --version 0.1.1 \
  --chip ESP32-S3 \
  --board m5stack-cores3 \
  --partitions firmware/AppDemo/.pio/build/cores3_v0_1_1/partitions.bin \
  --firmware firmware/AppDemo/.pio/build/cores3_v0_1_1/firmware.bin \
  --base-url https://calmtechnology-ch.github.io/ESP32-AppDistribution/apps/appdemo \
  --notes-fr "Mise à jour de démonstration (cercle vert)." \
  --notes-en "Demo OTA update (green circle)." \
  --out docs/apps/appdemo
```
