(() => {
  const SITE = "https://darkerzinn.github.io/WaveLink/";
  const REPO = new URL("repo-stable/", SITE).href;
  const CYDIA = `cydia://url/https://cydia.saurik.com/api/share#?source=${REPO}`;

  const chooseLanguage = () => {
    try {
      const saved = localStorage.getItem("wavelink-language");
      if (saved === "pt" || saved === "en") return saved;
    } catch (_) {}
    return /^pt(?:-|$)/i.test(navigator.language || "") ? "pt" : "en";
  };

  const setLanguage = (language, save = true) => {
    const lang = language === "pt" ? "pt" : "en";
    document.documentElement.lang = lang === "pt" ? "pt-BR" : "en";
    document.querySelectorAll("[data-pt][data-en]").forEach((element) => {
      const text = element.getAttribute(`data-${lang}`) || "";
      element.textContent = text.replace(/<\/?b>/g, "");
    });
    document.querySelectorAll("[data-language]").forEach((button) => {
      button.setAttribute("aria-pressed", String(button.dataset.language === lang));
    });
    document.title = lang === "pt"
      ? "WaveLink 1.0.0 — Áudio local em sintonia"
      : "WaveLink 1.0.0 — Local audio, in sync";
    const description = document.querySelector('meta[name="description"]');
    if (description) description.content = lang === "pt"
      ? "WaveLink 1.0.0 — áudio local para Windows, Android e iOS legado."
      : "WaveLink 1.0.0 — local audio for Windows, Android, and legacy iOS.";
    if (save) {
      try { localStorage.setItem("wavelink-language", lang); } catch (_) {}
    }
  };

  document.addEventListener("DOMContentLoaded", () => {
    setLanguage(chooseLanguage(), false);
    document.querySelectorAll("#navCydia, #heroCydia, #bottomCydia").forEach((link) => {
      link.href = CYDIA;
    });
    const preview = new URLSearchParams(window.location.search).has("preview");
    document.getElementById("previewRibbon").hidden = !preview;
    document.getElementById("year").textContent = String(new Date().getFullYear());
    document.querySelectorAll("[data-language]").forEach((button) => {
      button.addEventListener("click", () => setLanguage(button.dataset.language));
    });
  });
})();
