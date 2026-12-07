# Checklist Banc Matériel — ESP32-AppDistribution v0.1.0 (QUICK)

**Cible :** M5Stack CoreS3 | **Durée indicative :** ~5–10 min | **Format retour rapide :** `HW-001 PASS` / `HW-002 FAIL — détail`

- [ ] **`HW-001` (`P0`) — Flash USB navigateur :** Ouvrir la page GitHub Pages dans Chrome/Edge → **Installer par USB** (`install.bin` v0.1.0).
  *Attendu :* Flash 100 % réussi sans outil local ; CoreS3 démarre sur AppDemo.
- [ ] **`HW-002` (`P0`) — Boot & cercle bleu v0.1.0 :** Vérifier l'écran 320×240 paysage (et log série `115200`).
  *Attendu :* `AppDemo v0.1.0`, **cercle BLEU** net, `PSRAM found=YES`.
- [ ] **`HW-003` (`P0`) — Portail Wi-Fi :** Toucher **Config Wi-Fi** → joindre `AppDemo-Setup` (mot de passe écran) → `http://192.168.4.1` → enregistrer Wi-Fi 2.4 GHz.
  *Attendu :* Pastille **Wi-Fi: OK** + adresse IP locale affichée.
- [ ] **`HW-004` (`P0`) — Détection OTA + confirmation :** Toucher **Mise a jour** (ne pas encore confirmer).
  *Attendu :* Modale **Mise a jour disponible** (`v0.1.0` → `v0.1.1`) avec boutons `Annuler` / `Installer`.
- [ ] **`HW-005` (`P0`) — OTA HTTPS + SHA-256 :** Toucher **Installer** (laisser l'alimentation branchée).
  *Attendu :* Progression `0–100%`, `Verif SHA-256...`, `Activation...`, redémarrage auto ; logs série `OTA_BEFORE / DURING / AFTER`.
- [ ] **`HW-006` (`P0`) — Cercle vert v0.1.1 & NVS :** Observer l'écran après redémarrage.
  *Attendu :* `AppDemo v0.1.1`, **cercle VERT**, reconnexion Wi-Fi automatique sans ressaisie.
- [ ] **`HW-007` (`P1`) — État à jour :** Toucher **Mise a jour** sur `v0.1.1`.
  *Attendu :* Affiche **A jour** (`Version v0.1.1 a jour.`).
