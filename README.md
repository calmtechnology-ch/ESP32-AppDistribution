# ESP32-AppDistribution v0.1.0 (Proof of Concept)

> **Statut :** `BUILD_VERIFIED` — **En attente de validation matérielle sur M5Stack CoreS3 physique** (voir [`reports/HARDWARE_VALIDATION.md`](reports/HARDWARE_VALIDATION.md) et [`reports/RELEASE_READINESS.md`](reports/RELEASE_READINESS.md)).

Projet open source de l'organisation **calmtechnology-ch** permettant à tout développeur de distribuer une application **ESP32-S3** précompilée sans imposer à l'utilisateur final d'installer PlatformIO, Arduino IDE, Python, Node.js ou Git.

- **Première installation :** par câble USB directement depuis Google Chrome ou Microsoft Edge (via **ESP Web Tools**).
- **Mises à jour suivantes :** par Wi-Fi en **HTTPS OTA** avec validation des certificats TLS, confirmation explicite de l'utilisateur et contrôle **SHA-256 avant activation**.
- **Hébergement :** 100 % statique compatible **GitHub Pages**, aucun serveur backend ni compte utilisateur requis.

---

## Architecture du dépôt

```text
ESP32-AppDistribution/
├── firmware/
│   └── AppDemo/                 # Application de démonstration LVGL 9 (CoreS3 v0.1.0 bleu / v0.1.1 vert)
├── libraries/
│   └── ESP32-AppUpdate/         # Bibliothèque C++ OTA HTTPS (indépendante de M5Unified et LVGL)
├── tools/
│   └── AppBuilder/              # Outil CLI Node.js (génère install.bin, firmware.bin, manifest.json, update.json)
├── docs/                        # Site statique GitHub Pages
│   ├── index.html               # Installateur Web bilingue FR/EN (ESP Web Tools)
│   ├── installer/               # CSS et JS de l'installateur
│   ├── apps/appdemo/            # Binaires et manifestes publiés (v0.1.0 USB + v0.1.1 OTA)
│   └── assets/                  # Illustration SVG
├── schemas/                     # Schémas JSON (manifest.schema.json, update.schema.json)
├── reports/                     # Audit statique, plan/checklist/suivi matériel, release readiness
├── README.md
├── LICENSE
└── CHANGELOG.md
```

---

## Composants réutilisés de `CoreS3-WebUpdate-Installateur` (Phase 1)

L'analyse en lecture seule de [`calmtechnology-ch/CoreS3-WebUpdate-Installateur`](https://github.com/calmtechnology-ch/CoreS3-WebUpdate-Installateur) et [`calmtechnology-ch/CoreS3-WebUpdate`](https://github.com/calmtechnology-ch/CoreS3-WebUpdate) a permis de réutiliser :

- Le modèle **ESP Web Tools `10.1.1`** + manifeste `offset: 0` + `.nojekyll` pour GitHub Pages.
- La table de partitions dual-OTA 3 Mio (`nvs` `0x9000/0x5000`, `otadata` `0xe000/0x2000`, `ota_0` `0x10000/0x300000`, `ota_1` `0x310000/0x300000`) garantissant la persistance des identifiants Wi-Fi en NVS.
- La logique de page Web bilingue FR/EN, d'avertissement d'effacement USB et de récupération matérielle CoreS3 (bouton **RESET** ~3 s jusqu'à la **LED interne verte**).
- L'évolution majeure de `ESP32-AppDistribution` remplace le téléversement HTTP local manuel par un moteur **HTTPS OTA pull** (`ESP32-AppUpdate`) avec validation TLS et SHA-256 avant activation, et remplace le script Python `esptool` par un outil Node.js autonome (`ESP32-AppBuilder`).

---

## Artefacts compilés et intégrité

| Fichier | Version | Taille (octets) | SHA-256 | Rôle |
| :--- | :--- | ---: | :--- | :--- |
| `docs/apps/appdemo/install.bin` | `0.1.0` | `1 383 680` | `a4629fdac2c49c4aa8a3e29621e71d40106c6570c58613a2f5d4357af811a564` | Image complète USB à `0x0` (cercle bleu) |
| `docs/apps/appdemo/firmware.bin` | `0.1.1` | `1 318 144` | `29a345f610427bab0c44ee4dfa07641c716f84f550f8032f191f6171a381fc40` | Firmware OTA HTTPS (cercle vert, `41,90 %` de la partition 3 Mio) |
| `docs/apps/appdemo/manifest.json` | `0.1.0` | — | — | Manifeste ESP Web Tools (`ESP32-S3`, `offset: 0`) |
| `docs/apps/appdemo/update.json` | `0.1.1` | — | — | Manifeste OTA HTTPS (`schema_version: 1`) |

---

## Scénario de publication GitHub Pages (Phase 7)

1. Publier ce dépôt sur GitHub sous `calmtechnology-ch/ESP32-AppDistribution`.
2. Dans **Settings → Pages**, choisir **Deploy from a branch**, branche `main`, dossier **`/docs`**.
3. Ouvrir `https://calmtechnology-ch.github.io/ESP32-AppDistribution/` dans Chrome ou Edge.
4. Cliquer sur **Installer par USB** pour flasher **AppDemo v0.1.0** (cercle **bleu**).
5. Sur le CoreS3, toucher **Config Wi-Fi**, connecter le réseau `AppDemo-Setup` (mot de passe affiché à l'écran) et configurer le Wi-Fi domestique sur `http://192.168.4.1`.
6. Une fois connecté (`Wi-Fi: OK` et adresse IP affichée), toucher **Mise a jour**.
7. `AppDemo` détecte `v0.1.1` depuis `update.json` et affiche la fenêtre de **confirmation**.
8. Toucher **Installer** : téléchargement progressif par blocs de 4 KiB, contrôle SHA-256 avant activation, redémarrage automatique.
9. Après redémarrage : affichage de **AppDemo v0.1.1** avec le **cercle vert** et reconnexion Wi-Fi automatique.

---

## Compilation et packaging (développeur)

```powershell
# 1. Compiler les deux versions de démonstration
cd firmware/AppDemo
pio run -e cores3_v0_1_0 -e cores3_v0_1_1
cd ../..

# 2. Empaqueter v0.1.0 (USB + OTA)
node tools/AppBuilder/bin/appbuilder.mjs `
  --app-id ch.calmtechnology.appdemo --app-name AppDemo --version 0.1.0 `
  --chip ESP32-S3 --board m5stack-cores3 --min-flash-mb 16 `
  --bootloader firmware/AppDemo/.pio/build/cores3_v0_1_0/bootloader.bin `
  --partitions firmware/AppDemo/.pio/build/cores3_v0_1_0/partitions.bin `
  --boot-app0 "$env:USERPROFILE\.platformio\packages\framework-arduinoespressif32\tools\partitions\boot_app0.bin" `
  --firmware firmware/AppDemo/.pio/build/cores3_v0_1_0/firmware.bin `
  --base-url https://calmtechnology-ch.github.io/ESP32-AppDistribution/apps/appdemo `
  --out docs/apps/appdemo

# 3. Publier la mise à jour OTA v0.1.1 (conserve install.bin v0.1.0 pour la démo)
node tools/AppBuilder/bin/appbuilder.mjs --ota-only `
  --app-id ch.calmtechnology.appdemo --app-name AppDemo --version 0.1.1 `
  --chip ESP32-S3 --board m5stack-cores3 --min-flash-mb 16 `
  --partitions firmware/AppDemo/.pio/build/cores3_v0_1_1/partitions.bin `
  --firmware firmware/AppDemo/.pio/build/cores3_v0_1_1/firmware.bin `
  --base-url https://calmtechnology-ch.github.io/ESP32-AppDistribution/apps/appdemo `
  --out docs/apps/appdemo
```

---

## Sécurité et limitations connues (v0.1.0)

- **HTTPS strict avec validation TLS** : `ESP32-AppUpdate` embarque un bundle de certificats racines (ISRG Root X1, DigiCert Global Root G2, USERTrust RSA CA) et n'appelle jamais `setInsecure()`.
- **Contrôle SHA-256 avant activation** : l'empreinte est calculée au fil du flux de 4 KiB ; la partition OTA inactive n'est activée (`esp_ota_set_boot_partition`) qu'après validation exacte du SHA-256.
- **Confirmation utilisateur obligatoire** : aucune installation OTA automatique.
- **Rollback automatique non activé en v0.1.0** : `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE` n'est pas configuré dans cette version PoC.

## Licence

Distribué sous licence **MIT** ([LICENSE](LICENSE)). Utilise [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Apache-2.0).
