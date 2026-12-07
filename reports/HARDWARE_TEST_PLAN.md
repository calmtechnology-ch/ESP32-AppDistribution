# Hardware Test Plan — ESP32-AppDistribution v0.1.0 (Mode QUICK)

## Traçabilité

| Champ | Valeur |
| :--- | :--- |
| Projet | `ESP32-AppDistribution` (`AppDemo`) |
| Version candidate | `v0.1.0` (USB) → `v0.1.1` (OTA) |
| Version skill | `cores3-hardware-validation 0.1.0.1` |
| Mode de validation | **`QUICK`** (~5–10 minutes sur M5Stack CoreS3 physique) |
| Date de génération | `2026-12-07` |
| Commit Git | `UNKNOWN` (hors Git) |
| Matériel cible | M5Stack CoreS3 (K128 / ESP32-S3, 16 MB Flash, 8 MB Quad PSRAM) |
| Audit lié | [`reports/FIRMWARE_AUDIT.md`](FIRMWARE_AUDIT.md) (`CURRENT`) |

## Prérequis de banc

1. **M5Stack CoreS3** relié en USB-C (câble de données) à un ordinateur avec **Google Chrome** ou **Microsoft Edge**.
2. Dépôt publié sur **GitHub Pages** (`https://calmtechnology-ch.github.io/ESP32-AppDistribution/`) avec `docs/apps/appdemo/` contenant `install.bin` (`v0.1.0`), `manifest.json`, `firmware.bin` (`v0.1.1`) et `update.json`.
3. Réseau **Wi-Fi 2.4 GHz** avec accès Internet (identifiants saisis manuellement — ne jamais les journaliser en clair).
4. Moniteur série optionnel (`115200 bauds`) pour relever les diagnostics mémoire (`SRAM`, `PSRAM`, durées OTA).

---

## Scénarios actifs (`QUICK`)

| ID | Priorité | Objectif | Instructions courtes | Résultat attendu | Durée est. | Réf. Audit | Statut |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `HW-001` | `P0` | Installation USB via navigateur | Ouvrir la page GitHub Pages, cliquer sur **Installer par USB**, flasher `install.bin` (`v0.1.0`). | Flash terminé sans erreur ; aucun logiciel local utilisé ; CoreS3 redémarre (ou via appui bref RESET). | 2 min | None | `NOT TESTED` |
| `HW-002` | `P0` | Démarrage, affichage LVGL 9 et couleur v0.1.0 | Observer l'écran 320×240 et les logs série de boot. | Orientation paysage correcte, texte net sans artefact, **cercle BLEU** affiché avec `AppDemo v0.1.0`, `PSRAM found=YES` en série. | 30 s | `AUD-003` | `NOT TESTED` |
| `HW-003` | `P0` | Configuration Wi-Fi via portail AP | Toucher **Config Wi-Fi**, se connecter à `AppDemo-Setup` avec le mot de passe affiché, ouvrir `http://192.168.4.1`, enregistrer le Wi-Fi 2.4 GHz. | Le portail se ferme automatiquement, la pastille passe à **Wi-Fi: OK** et une adresse IP locale s'affiche. | 1 min | None | `NOT TESTED` |
| `HW-004` | `P0` | Détection OTA HTTPS et confirmation obligatoire | Toucher **Mise a jour** et observer l'écran sans toucher **Installer**. | `AppDemo` passe par `Verification...`, détecte `v0.1.1` et affiche la fenêtre de confirmation (`Annuler` / `Installer`) sans lancer l'installation seul. | 30 s | `AUD-001`, `AUD-002` | `NOT TESTED` |
| `HW-005` | `P0` | Installation OTA, SHA-256 et redémarrage | Toucher **Installer** dans la fenêtre de confirmation et attendre la fin. | Barre de progression `0% → 100%`, étape `Verif SHA-256...`, `Activation...`, `Succes!` puis redémarrage automatique. Logs série affichent `OTA_BEFORE`, `OTA_DURING_50PCT`, `OTA_AFTER`, tailles et durées. | 1 min | `AUD-001` | `NOT TESTED` |
| `HW-006` | `P0` | Confirmation visuelle v0.1.1 et persistance NVS | Après redémarrage, observer l'écran et la reconnexion Wi-Fi. | Écran affiche `AppDemo v0.1.1` et un **cercle VERT** ; le CoreS3 se reconnecte automatiquement au même Wi-Fi sans ressaisie. | 30 s | None | `NOT TESTED` |
| `HW-007` | `P1` | Vérification état `UP_TO_DATE` | Sur `v0.1.1`, toucher de nouveau **Mise a jour**. | L'état affiche **A jour** (`Version v0.1.1 a jour.`), aucune fenêtre de confirmation n'apparaît. | 20 s | None | `NOT TESTED` |

---

## Tests différés (hors `QUICK`, requis pour `STANDARD` / `FULL`)

| ID | Priorité | Objectif | Motif du report |
| :--- | :--- | :--- | :--- |
| `HW-008` | `P1` | Annulation de confirmation OTA (`Annuler` -> retour `IDLE`) | Différé au mode `STANDARD` |
| `HW-009` | `P1` | Rejet d'un manifeste avec SHA-256 volontairement corrompu (vérifier `esp_ota_abort` + partition active intacte) | Différé au mode `STANDARD` |
| `HW-010` | `P1` | Gestion erreur réseau (coupure Wi-Fi / routeur pendant téléchargement OTA) | Différé au mode `STANDARD` |
| `HW-011` | `P2` | Récupération matérielle USB (maintien RESET ~3 s -> LED verte -> re-flash `install.bin`) | Différé au mode `STANDARD` |
| `HW-012` | `P2` | Stabilité mémoire longue durée et vérifications répétées (`uxTaskGetStackHighWaterMark`) | Différé au mode `FULL` |

## Domaines non applicables

- Audio (micro ES7210 / haut-parleur AW88298) : `NOT APPLICABLE`
- Caméra GC0308 / IMU BMI270 / Magnétomètre BMM150 / microSD : `NOT APPLICABLE`
