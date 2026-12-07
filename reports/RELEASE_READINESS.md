# Release Readiness Assessment — ESP32-AppDistribution v0.1.0

## Résumé opérationnel

- **Destination évaluée :** `PUBLIC`
- **Décision :** **`NO-GO (PUBLIC)`** *(prêt pour publication de test/staging et exécution du protocole `QUICK`, mais NON validé pour une annonce publique finale avant exécution des tests matériels).*
- **Bloqueurs principaux :** Tests matériels `P0` (`HW-001` à `HW-006`) non encore exécutés sur M5Stack CoreS3 physique (`MISSING EVIDENCE`) ; dépôt Git et GitHub Pages non encore initialisés/publiés.
- **Conditions restantes :** Publier `/docs` sur GitHub Pages, exécuter la checklist `QUICK` (`HW-001`..`HW-007`) sur CoreS3 réel, enregistrer les mesures diagnostics série (`SRAM`/`PSRAM`/durées) dans `reports/HARDWARE_VALIDATION.md`.
- **Prochaine action recommandée :** Publier le dépôt sur `calmtechnology-ch/ESP32-AppDistribution`, activer GitHub Pages sur `/docs`, puis dérouler [`reports/HARDWARE_TEST_CHECKLIST.md`](HARDWARE_TEST_CHECKLIST.md).

---

## Traçabilité

| Champ | Valeur |
| :--- | :--- |
| Projet | `ESP32-AppDistribution` |
| Version évaluée | `v0.1.0` (PoC, incluant démo OTA `v0.1.1`) |
| Version skill | `release-readiness 0.1.0.1` |
| Destination | `PUBLIC` |
| Date d'évaluation | `2026-12-07` |
| Commit Git | `UNKNOWN` (dépôt Git non encore initialisé) |
| État de l'arbre de travail | `UNKNOWN` (hors Git) |
| Matériel cible | M5Stack CoreS3 (ESP32-S3) |
| Audit firmware | [`reports/FIRMWARE_AUDIT.md`](FIRMWARE_AUDIT.md) — `CURRENT` (`BUILD PASSED`, 0 `CRITICAL`, 0 `HIGH`) |
| Validation matérielle | [`reports/HARDWARE_VALIDATION.md`](HARDWARE_VALIDATION.md) — `CURRENT` (`0/7 PASS`, `7 NOT TESTED`) |

---

## Matrice de vérification (`PUBLIC`)

| Critère | Statut | Catégorie | Preuve / Commentaire |
| :--- | :--- | :--- | :--- |
| Compilation `cores3_v0_1_0` et `cores3_v0_1_1` | PASS | Vérifié | `BUILD PASSED` (`0` erreur, `0` warning `-Wall -Wextra`, PlatformIO `6.2.0`). |
| Packaging `ESP32-AppBuilder` & SHA-256 | PASS | Vérifié | `install.bin` (`v0.1.0`), `firmware.bin` (`v0.1.1`), `manifest.json`, `update.json` générés et table de partitions validée. |
| Licence open source (`LICENSE`) | PASS | Vérifié | Licence MIT présente à la racine. |
| Documentation (`README.md`, `CHANGELOG.md`, `docs/`) | PASS | Vérifié | Documentation bilingue, instructions USB/récupération, avertissement d'effacement, schémas JSON. |
| Hygiène des secrets | PASS | Vérifié | Aucune clé API ni mot de passe Wi-Fi en dur ; `secrets.h` dans `.gitignore`. |
| Dépendances reproductibles épinglées | PASS | Vérifié | `espressif32@6.9.0`, `M5Unified@0.2.5`, `M5GFX@0.3.1`, `lvgl@9.2.2`, `ArduinoJson@7.2.1`. |
| Rollback automatique non activé en v0.1.0 | ACCEPTÉ | `ACCEPTED LIMITATION` | Explicitement documenté dans `README.md` et `docs/index.html` conformément au cahier des charges. |
| Tests matériels `P0` sur CoreS3 réel (`HW-001`..`HW-006`) | BLOQUANT | `MISSING EVIDENCE` | Tous `NOT TESTED` — interdit `GO (PUBLIC)` tant que non exécutés. |
| Publication GitHub Pages & tag Git `v0.1.0` | EN ATTENTE | `MISSING EVIDENCE` | Hors périmètre automatique (aucun `git push`/`git tag` automatique). |

---

## Limitations acceptées pour `v0.1.0`

- Pas de rollback automatique au démarrage (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`).
- Pas de synchronisation SNTP pour la vérification temporelle de validité des certificats (`AUD-002` ; la chaîne cryptographique Root CA reste vérifiée).
- Périmètre PoC limité à une seule application de démonstration (`AppDemo`) sur `m5stack-cores3`.
