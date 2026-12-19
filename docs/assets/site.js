(() => {
  const PUBLIC_SITE = "https://darkerzinn.github.io/WaveLink/";
  const REPO_URL = new URL("repo/", PUBLIC_SITE).href;
  const PACKAGE_NAME = "org.wavelink.legacy_0.1.0-4+debug_iphoneos-arm.deb";
  const CydiaURL = `cydia://url/https://cydia.saurik.com/api/share#?source=${REPO_URL}`;

  const messages = {
    pt: {
      previewBanner: "Prévia local · publicação ainda não aprovada",
      heroAlt: "Arte abstrata de ondas de áudio em gradiente violeta.", metaDescription: "WaveLink — áudio local do PC Windows para iPod touch, com descoberta automática e opção de IP manual. Beta para iOS legado.",
      navAria: "Navegação principal", brandAria: "WaveLink — início", signalAria: "Resumo de recursos",
      navFeatures: "Recursos", navInstall: "Instalação", navBeta: "Estado beta", navCta: "Cydia",
      betaBadge: "BETA · BUILD 0.1.0-4", heroEyebrow: "ÁUDIO LOCAL. DESCOBERTA AUTOMÁTICA.",
      heroTitleA: "O som do seu PC,", heroTitleB: "no seu iPod.",
      heroDescription: "Um servidor Python no Windows transmite áudio pela rede local para um cliente nativo no iPod touch, com descoberta automática e opção de IP/porta manual.",
      heroCta: "Adicionar fonte no Cydia", heroSecondary: "Ver como instalar",
      specOne: "iPod touch 5 · ARMv7", specTwo: "Pacote Cydia · iOS 9.3+", specThree: "Rede local · sem nuvem",
      visualLocal: "REDE LOCAL", visualCaption: "PC WINDOWS → IPOD TOUCH",
      chipDiscoveryTitle: "Auto descoberta", chipDiscoveryText: "IP manual como alternativa", chipNativeTitle: "Cliente nativo", chipNativeText: "UIKit + Core Audio",
      heroFoot: "FEITO PARA A REDE LOCAL · PROTOCOLO WAVELINK", stripOne: "Descoberta automática", stripTwo: "Áudio nativo no iPod", stripThree: "Transmissão na rede local", stripFour: "Beta em desenvolvimento",
      featuresEyebrow: "SIMPLES POR FORA. NATIVO POR DENTRO.", featuresTitle: "Seu PC toca. O iPod acompanha.", featuresIntro: "O WaveLink conecta o servidor Python a um cliente feito para o hardware e a interface do iPod touch.",
      featureOneTitle: "Encontra sozinho", featureOneText: "A descoberta multicast procura um servidor WaveLink na mesma rede; Ajustes também permite informar IPv4 e porta manualmente, sem serviço de nuvem.",
      featureTwoTitle: "Servidor Python", featureTwoText: "O servidor Windows oferece captura loopback WASAPI e envio de PCM mono; a captura real ainda precisa de teste.",
      featureThreeTitle: "Cliente nativo", featureThreeText: "Objective-C, UIKit e Core Audio: sem WebView para reproduzir o áudio no iPod.",
      installEyebrow: "COMECE PELO CYDIA", installTitle: "Instale pela fonte do WaveLink.", installIntro: "Abra a fonte no Cydia pelo botão ou copie o endereço abaixo. Depois, atualize as fontes e procure WaveLink.",
      sourceLabel: "FONTE APT", copyButton: "Copiar", copied: "Endereço da fonte copiado.", copyFailed: "Selecione e copie o endereço da fonte.",
      downloadDeb: "Baixar pacote .deb (opcional)", stepsLabel: "3 PASSOS · DESCOBERTA + IP MANUAL", stepOneTitle: "Adicione a fonte", stepOneText: "Toque em “Adicionar no Cydia” neste site, usando o iPod.",
      stepTwoTitle: "Instale o beta", stepTwoText: "Atualize as fontes e instale WaveLink 0.1.0-4+debug.", stepThreeTitle: "Conecte ao PC", stepThreeText: "Inicie o servidor Python no Windows e use descoberta ou IP manual no iPod.", installButton: "Adicionar no Cydia",
      betaEyebrow: "TRANSPARÊNCIA DE BETA", betaTitle: "Compilado para o dispositivo. Ainda falta testar no dispositivo.",
      betaText: "O binário ARMv7 declara mínimo iOS 9.0; o pacote Cydia exige firmware 9.3 ou superior. Uso em iPod físico e captura WASAPI real no Windows ainda não foram testados; reprodução ponta a ponta segue pendente.",
      betaTagOne: "✓ Mach-O ARMv7 verificado", betaTagTwo: "✓ Beta 0.1.0-4 no feed", betaTagThree: "○ Teste físico pendente", betaSideLabel: "CANAL ATUAL",
      releaseNotesTitle: "Notas de release · beta 0.1.0-4+debug", releaseNoteFeature: "Interface nativa ajustada para o iPod touch de 4 polegadas; nova aba Ajustes com IPv4/porta manual e descoberta automática como opção.",
      releaseNoteTests: "Ainda não testado em iPod físico nem com captura WASAPI real no Windows; reprodução de ponta a ponta também está pendente.",
      releasePolicy: "Todas as próximas atualizações permanecem beta até Carlos autorizar explicitamente uma release estável.",
      bottomEyebrow: "SOM LOCAL. CONEXÃO DIRETA.", bottomTitle: "WaveLink está em beta.", bottomText: "Um projeto independente para conectar PC e iPod touch pela rede local.",
      githubLink: "Ver repositório", protocolLink: "Protocolo", footerText: "Projeto beta independente · iPod touch 5 · iOS legado"
    },
    en: {
      previewBanner: "Local preview · publication not yet approved",
      heroAlt: "Abstract audio-wave artwork in a violet gradient.", metaDescription: "WaveLink — local Windows PC audio for iPod touch, with automatic discovery and manual IP fallback. Beta for legacy iOS.",
      navAria: "Main navigation", brandAria: "WaveLink — home", signalAria: "Feature summary",
      navFeatures: "Features", navInstall: "Installation", navBeta: "Beta status", navCta: "Cydia",
      betaBadge: "BETA · BUILD 0.1.0-4", heroEyebrow: "LOCAL AUDIO. AUTOMATIC DISCOVERY.",
      heroTitleA: "Your PC audio,", heroTitleB: "on your iPod.",
      heroDescription: "A Python server on Windows streams audio over your local network to a native iPod touch client, with automatic discovery and manual IP/port options.",
      heroCta: "Add source to Cydia", heroSecondary: "See how to install",
      specOne: "iPod touch 5 · ARMv7", specTwo: "Cydia package · iOS 9.3+", specThree: "Local network · no cloud",
      visualLocal: "LOCAL NETWORK", visualCaption: "WINDOWS PC → IPOD TOUCH",
      chipDiscoveryTitle: "Auto discovery", chipDiscoveryText: "Manual IP fallback", chipNativeTitle: "Native client", chipNativeText: "UIKit + Core Audio",
      heroFoot: "MADE FOR YOUR LAN · WAVELINK PROTOCOL", stripOne: "Automatic discovery", stripTwo: "Native iPod audio", stripThree: "Local-network streaming", stripFour: "Beta in development",
      featuresEyebrow: "SIMPLE ON THE SURFACE. NATIVE UNDERNEATH.", featuresTitle: "Your PC plays. Your iPod follows.", featuresIntro: "WaveLink connects a Python server to a client built for iPod touch hardware and its native interface.",
      featureOneTitle: "Finds the server", featureOneText: "Multicast discovery looks for a WaveLink server on the same network; Settings also accepts a manual IPv4 address and port, with no cloud service.",
      featureTwoTitle: "Python server", featureTwoText: "The Windows server provides WASAPI loopback capture and mono PCM streaming; real capture still needs testing.",
      featureThreeTitle: "Native client", featureThreeText: "Objective-C, UIKit, and Core Audio: no WebView for iPod audio playback.",
      installEyebrow: "START WITH CYDIA", installTitle: "Install from the WaveLink source.", installIntro: "Open the source in Cydia with the button or copy the address below. Then refresh sources and search for WaveLink.",
      sourceLabel: "APT SOURCE", copyButton: "Copy", copied: "Source address copied.", copyFailed: "Select and copy the source address.",
      downloadDeb: "Download .deb package (optional)", stepsLabel: "3 STEPS · DISCOVERY + MANUAL IP", stepOneTitle: "Add the source", stepOneText: "On your iPod, tap “Add to Cydia” on this website.",
      stepTwoTitle: "Install the beta", stepTwoText: "Refresh sources and install WaveLink 0.1.0-4+debug.", stepThreeTitle: "Connect to your PC", stepThreeText: "Start the Python server on Windows and use discovery or the manual IP on the iPod.", installButton: "Add to Cydia",
      betaEyebrow: "BETA TRANSPARENCY", betaTitle: "Built for the device. Physical device testing still lies ahead.",
      betaText: "The ARMv7 binary declares iOS 9.0 minimum; the Cydia package requires firmware 9.3 or later. Physical iPod use and real WASAPI capture on Windows have not been tested; end-to-end playback remains pending.",
      betaTagOne: "✓ Mach-O ARMv7 verified", betaTagTwo: "✓ Beta 0.1.0-4 in feed", betaTagThree: "○ Physical test pending", betaSideLabel: "CURRENT CHANNEL",
      releaseNotesTitle: "Release notes · beta 0.1.0-4+debug", releaseNoteFeature: "Native interface adjusted for the 4-inch iPod touch display; new Settings tab with manual IPv4/port and automatic discovery options.",
      releaseNoteTests: "Not yet tested on a physical iPod or with real WASAPI capture on Windows; end-to-end playback is also pending.",
      releasePolicy: "All future updates remain beta until Carlos explicitly authorizes a stable release.",
      bottomEyebrow: "LOCAL SOUND. DIRECT CONNECTION.", bottomTitle: "WaveLink is in beta.", bottomText: "An independent project connecting a PC and iPod touch over your local network.",
      githubLink: "View repository", protocolLink: "Protocol", footerText: "Independent beta project · iPod touch 5 · legacy iOS"
    }
  };

  const preferredLanguage = () => {
    let saved = null;
    try { saved = localStorage.getItem("wavelink-language"); } catch (_) {}
    if (saved === "pt" || saved === "en") return saved;
    return /^pt(?:-|$)/i.test(navigator.language || "") ? "pt" : "en";
  };

  const setLanguage = (language, persist = true) => {
    const lang = language === "pt" ? "pt" : "en";
    document.documentElement.lang = lang === "pt" ? "pt-BR" : "en";
    document.querySelectorAll("[data-i18n]").forEach((element) => {
      const key = element.dataset.i18n;
      if (messages[lang][key]) element.textContent = messages[lang][key];
    });
    document.querySelectorAll("[data-i18n-aria]").forEach((element) => {
      const key = element.dataset.i18nAria;
      if (messages[lang][key]) element.setAttribute("aria-label", messages[lang][key]);
    });
    document.querySelectorAll("[data-i18n-alt]").forEach((element) => {
      const key = element.dataset.i18nAlt;
      if (messages[lang][key]) element.setAttribute("alt", messages[lang][key]);
    });
    document.querySelectorAll("[data-language]").forEach((button) => {
      button.setAttribute("aria-pressed", String(button.dataset.language === lang));
    });
    document.title = lang === "pt" ? "WaveLink — Som local, em sintonia" : "WaveLink — Local audio, in sync";
    const description = document.querySelector('meta[name="description"]');
    if (description) description.setAttribute("content", messages[lang].metaDescription);
    const feedback = document.getElementById("copyFeedback");
    if (feedback) feedback.textContent = "";
    if (persist) {
      try { localStorage.setItem("wavelink-language", lang); } catch (_) {}
    }
  };

  const setCydiaLinks = () => {
    ["navCydia", "heroCydia", "installCydia", "bottomCydia"].forEach((id) => {
      const link = document.getElementById(id);
      if (link) link.href = CydiaURL;
    });
    const source = document.getElementById("sourceUrl");
    if (source) source.textContent = REPO_URL;
    const download = document.getElementById("downloadDeb");
    if (download) download.href = new URL(`repo/${PACKAGE_NAME}`, new URL("./", window.location.href)).href;
  };

  document.addEventListener("DOMContentLoaded", () => {
    setLanguage(preferredLanguage(), false);
    setCydiaLinks();
    document.getElementById("year").textContent = String(new Date().getFullYear());
    if (new URLSearchParams(window.location.search).has("preview")) {
      document.getElementById("previewRibbon").hidden = false;
    }
    document.querySelectorAll("[data-language]").forEach((button) => {
      button.addEventListener("click", () => setLanguage(button.dataset.language));
    });
    document.getElementById("copySource").addEventListener("click", async () => {
      const feedback = document.getElementById("copyFeedback");
      try {
        await navigator.clipboard.writeText(REPO_URL);
        feedback.textContent = messages[document.documentElement.lang.startsWith("pt") ? "pt" : "en"].copied;
      } catch (_) {
        feedback.textContent = messages[document.documentElement.lang.startsWith("pt") ? "pt" : "en"].copyFailed;
      }
    });
  });
})();
