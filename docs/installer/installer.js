function setLang(lang) {
  const normalized = lang === "en" ? "en" : "fr";
  document.documentElement.lang = normalized;
  document.title =
    normalized === "en"
      ? "ESP32-AppDistribution — AppDemo Web Installer"
      : "ESP32-AppDistribution — Installateur Web AppDemo";
  const btnFr = document.getElementById("btn-fr");
  const btnEn = document.getElementById("btn-en");
  if (btnFr) btnFr.setAttribute("aria-pressed", String(normalized === "fr"));
  if (btnEn) btnEn.setAttribute("aria-pressed", String(normalized === "en"));
  try {
    localStorage.setItem("esp32_appdist_lang", normalized);
  } catch (_) {}
}

async function loadDistributionMetadata() {
  try {
    const [manifestRes, updateRes] = await Promise.all([
      fetch("./apps/appdemo/manifest.json", { cache: "no-store" }),
      fetch("./apps/appdemo/update.json", { cache: "no-store" }),
    ]);

    if (manifestRes.ok) {
      const manifest = await manifestRes.json();
      const elUsbVer = document.getElementById("meta-usb-version");
      if (elUsbVer && manifest.version) {
        elUsbVer.textContent = `v${manifest.version}`;
      }
    }

    if (updateRes.ok) {
      const upd = await updateRes.json();
      const elOtaVer = document.getElementById("meta-ota-version");
      const elBoard = document.getElementById("meta-board");
      const elSha = document.getElementById("meta-sha256");
      if (elOtaVer && upd.version) {
        elOtaVer.textContent = `v${upd.version}`;
      }
      if (elBoard && upd.hardware) {
        elBoard.textContent = `${upd.hardware.board} (${upd.hardware.chip})`;
      }
      if (elSha && upd.firmware?.sha256) {
        elSha.textContent = upd.firmware.sha256;
      }
    }
  } catch (err) {
    console.warn("Could not load distribution metadata:", err);
  }
}

(function init() {
  const btnFr = document.getElementById("btn-fr");
  const btnEn = document.getElementById("btn-en");
  if (btnFr) btnFr.addEventListener("click", () => setLang("fr"));
  if (btnEn) btnEn.addEventListener("click", () => setLang("en"));

  let saved = null;
  try {
    saved = localStorage.getItem("esp32_appdist_lang");
  } catch (_) {}
  const urlLang = new URLSearchParams(window.location.search).get("lang");
  if (urlLang === "fr" || urlLang === "en") {
    setLang(urlLang);
  } else if (saved === "fr" || saved === "en") {
    setLang(saved);
  } else if (navigator.language && !navigator.language.toLowerCase().startsWith("fr")) {
    setLang("en");
  } else {
    setLang("fr");
  }

  loadDistributionMetadata();
})();
