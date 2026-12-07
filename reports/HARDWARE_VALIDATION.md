# Hardware Validation Report — ESP32-AppDistribution v0.1.0

> **Statut global :** **NON VALIDÉ SUR MATÉRIEL** — Tous les tests physiques sont en attente d'exécution sur M5Stack CoreS3 (`0 PASS / 0 FAIL / 7 NOT TESTED` en mode `QUICK`). Aucun résultat matériel n'est inventé.

## Traçabilité

| Champ | Valeur |
| :--- | :--- |
| Projet | `ESP32-AppDistribution` (`AppDemo` + `ESP32-AppUpdate`) |
| Version candidate | `v0.1.0` (USB) → `v0.1.1` (OTA) |
| Version skill | `cores3-hardware-validation 0.1.0.1` |
| Mode actif | `QUICK` |
| Date de mise à jour | `2026-12-07` |
| Commit Git | `UNKNOWN` (hors Git) |
| Matériel cible | M5Stack CoreS3 (ESP32-S3) |
| Audit statique lié | [`reports/FIRMWARE_AUDIT.md`](FIRMWARE_AUDIT.md) (`CURRENT`) |

## Synthèse des résultats (`QUICK`)

| Statut | Nombre |
| :--- | ---: |
| `PASS` | `0` |
| `FAIL` | `0` |
| `NOT TESTED` | `7` |
| `NOT APPLICABLE` | `2` domaines (Audio, Capteurs/Caméra/SD) |

## Matrice de validation (`QUICK`)

| ID | Priorité | Scénario | Résultat observé | Statut | Réf. Audit |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `HW-001` | `P0` | Installation USB via navigateur (`v0.1.0`) | En attente d'exécution | `NOT TESTED` | None |
| `HW-002` | `P0` | Boot, LVGL 9, PSRAM et cercle bleu (`v0.1.0`) | En attente d'exécution | `NOT TESTED` | `AUD-003` |
| `HW-003` | `P0` | Configuration Wi-Fi via portail `AppDemo-Setup` | En attente d'exécution | `NOT TESTED` | None |
| `HW-004` | `P0` | Détection `v0.1.1` HTTPS et modale de confirmation | En attente d'exécution | `NOT TESTED` | `AUD-001`, `AUD-002` |
| `HW-005` | `P0` | Téléchargement OTA, SHA-256, diagnostics et reboot | En attente d'exécution | `NOT TESTED` | `AUD-001` |
| `HW-006` | `P0` | Affichage `v0.1.1`, cercle vert et reconnexion NVS | En attente d'exécution | `NOT TESTED` | None |
| `HW-007` | `P1` | Re-vérification `UP_TO_DATE` sur `v0.1.1` | En attente d'exécution | `NOT TESTED` | None |

## Mesures diagnostics matériels (Phase 8 — à relever sur port série)

| Mesure | Avant OTA | Pendant OTA (~50 %) | Après OTA |
| :--- | :--- | :--- | :--- |
| SRAM libre (`freeSram`) | `NOT MEASURED` | `NOT MEASURED` | `NOT MEASURED` |
| SRAM minimale (`minFreeSram`) | `NOT MEASURED` | `NOT MEASURED` | `NOT MEASURED` |
| Plus grand bloc contigu (`largestFreeBlock`) | `NOT MEASURED` | `NOT MEASURED` | `NOT MEASURED` |
| PSRAM libre (`freePsram`) | `NOT MEASURED` | `NOT MEASURED` | `NOT MEASURED` |
| Taille firmware OTA (`firmware.bin`) | `1 318 144 B` (compilé) | — | — |
| Taille partition OTA (`ota_0`/`ota_1`) | `3 145 728 B` (table) | — | — |
| Durée téléchargement (`downloadDurationMs`) | — | — | `NOT MEASURED` |
| Durée totale OTA (`totalDurationMs`) | — | — | `NOT MEASURED` |

## Tests différés

`HW-008`, `HW-009`, `HW-010`, `HW-011`, `HW-012` (voir [`reports/HARDWARE_TEST_PLAN.md`](HARDWARE_TEST_PLAN.md)).

## Échecs enregistrés

Aucun test exécuté à ce stade.
