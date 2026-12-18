// UI strings (EN / FR). Values may contain trusted inline HTML (<strong>, <code>).
// Placeholders: {name} are replaced by t(key, {name: value}) — values are escaped.

export const STRINGS = {
  en: {
    "skip": "Skip to installer",
    "nav.docs": "Documentation",
    "nav.release": "Release",
    "hero.tag": "MeshCore firmware for the M5Stack Unit C6L",
    "hero.title": "Flash your",
    "hero.sub": "in one click, right from your browser",
    "fw.choose": "Your version",
    "fw.old": "Older versions",
    "fw.new": "latest",
    "step.1": "Plug in USB",
    "step.2": "Hold Reset 3&nbsp;s",
    "step.3": "Click!",
    "more.info": "Version details",
    "more.help": "Need help?",
    "more.steps": "Step by step",
    "theme.toggle": "Switch between light and dark theme",
    "intro.lead": "Install or update the MeshCore companion firmware (BLE + USB + Wi-Fi + Grove) on the M5Stack Unit C6L, straight from your browser.",
    "intro.unofficial": "Community build · not official MeshCore",
    "count.one": "successful flash",
    "count.other": "successful flashes",
    "count.note": "via this site",
    "count.help": "Number of Update and Fresh install runs completed and verified with this flasher, all users combined. Failed or cancelled attempts are not counted. Anonymous: no cookie, nothing about you or your device is sent.",

    "fw.title": "Firmware",
    "fw.channel": "Release channel",
    "fw.stable": "Stable",
    "fw.beta": "Beta",
    "fw.loading": "Loading releases…",
    "fw.loadError": "Could not load the firmware list ({error}). Reload the page or download from GitHub Releases.",
    "fw.version": "Version",
    "fw.latest": "latest",
    "fw.published": "Published",
    "fw.upstream": "MeshCore upstream",
    "fw.build": "Build",
    "fw.downloads": "Files & checksums",
    "fw.changelog": "Changelog",
    "fw.noChangelog": "No release notes.",
    "fw.appFile": "Update image · flashed at {offset}",
    "fw.mergedFile": "Full image · flashed at {offset}",

    "install.title": "Install",
    "install.unsupported": "This browser cannot access USB serial ports. Use Chrome or Edge on a computer (Windows, macOS, Linux, ChromeOS).",
    "install.log": "Technical log",
    "update.title": "Update",
    "update.sub": "keeps your contacts and settings",
    "fresh.title": "Fresh install",
    "fresh.sub": "erases everything · recovery",

    "qs.1": "Connect the C6L with a USB <strong>data</strong> cable.",
    "qs.2": "Hold the <strong>Reset</strong> button on the left side of the C6L for <strong>3 seconds</strong>, until the LED turns from green to red, to put it in download (DFU) mode.",
    "qs.3": "Choose <strong>Update</strong> or <strong>Fresh install</strong>.",
    "qs.4": "Select the serial port in the browser prompt.",
    "qs.5": "Wait until the flasher reports success. Do not unplug during flashing.",
    "qs.download": "Not detected? Repeat step 2 (hold <strong>Reset</strong> 3 s), then try again.",
    "qs.grove": "<strong>Grove mode (v1.19.1+):</strong> the C6L can be the MeshCore radio of a host such as an M5Stack Tab5 through its Grove port (Settings → Connection → Mode → Grove). <strong>⚠ Electrical safety:</strong> UART signals are 3.3&nbsp;V and not 5&nbsp;V tolerant. Do not connect USB-C while the C6L is powered through Grove: unplug the Grove cable before flashing.",

    "st.download": "Downloading {file}…",
    "st.verifyFile": "Checking file integrity (SHA-256)…",
    "st.selectPort": "Select the C6L serial port…",
    "st.connecting": "Connecting to the device…",
    "st.chip": "Connected: {chip}, {flash} flash",
    "st.partitions": "Checking the device partition table…",
    "st.erasing": "Erasing the whole flash (can take ~20 s)…",
    "st.writing": "Writing firmware… {pct}%",
    "st.verifyFlash": "Verifying what was written…",
    "st.reset": "Restarting the device…",
    "st.doneUpdate": "All done! {version} is installed, your data was kept and your C6L is restarting.",
    "st.doneUpdateNoReboot": "{version} is installed and your data was kept. Last step: briefly press <strong>Reset</strong> (left side), the LED turns green again and your C6L starts.",
    "st.doneUpdateMaybe": "All done! {version} is installed and your data was kept. If the LED stays red, briefly press <strong>Reset</strong> (left side) to start your C6L.",
    "st.doneFresh": "All done! {version} is installed and your C6L is restarting into first-boot setup.",
    "st.doneFreshNoReboot": "{version} is installed. Last step: briefly press <strong>Reset</strong> (left side), the LED turns green again and your C6L starts on first-boot setup.",
    "st.doneFreshMaybe": "All done! {version} is installed. If the LED stays red, briefly press <strong>Reset</strong> (left side) to start your C6L.",
    "st.cancelled": "Cancelled. Nothing was written.",

    "err.noPort": "No port selected. Nothing was written.",
    "err.portBusy": "Could not open the serial port. Close other apps using it (MeshCore app, serial monitor) and retry.",
    "err.connect": "Could not talk to the device. Hold Reset (left side) for 3 s, until the LED turns red, to enter download mode, then retry.",
    "err.sha": "Downloaded file is corrupted (SHA-256 mismatch). Nothing was written. Reload and retry.",
    "err.badImage": "Downloaded file is not a valid ESP32-C6 firmware image. Nothing was written.",
    "err.chip": "This device is a {chip}, not an ESP32-C6. Nothing was written.",
    "err.flashSize": "At least 4 MB of flash is needed, device reports {flash}. Nothing was written.",
    "err.partitions": "The device partition layout does not match this firmware, so an update could break it. Nothing was written. Use Fresh install / Recovery instead (erases data).",
    "err.tooBig": "This firmware does not fit the app partition. Nothing was written.",
    "err.verify": "Verification failed: the flash content does not match the firmware. Retry; if the device no longer boots use Fresh install / Recovery.",
    "err.generic": "Flashing failed: {error}",
    "err.leave": "Flashing in progress. Leaving now may brick the device.",

    "prep.title": "Put your C6L in flash mode",
    "prep.body": "Hold the <strong>Reset</strong> button, on the left side, for 3 seconds: the LED turns from <span class=\"led-g\">green</span> to <span class=\"led-r\">red</span>.",
    "prep.go": "Done, pick the port →",
    "prep.skip": "Don't remind me again",

    "cf.title": "Erase the whole device?",
    "cf.body": "Fresh install erases the entire flash: your private key (node identity), contacts, channels, messages, Wi-Fi and radio settings will be lost. Back up your private key first from the MeshCore app if you want to keep your identity.",
    "cf.ack": "I understand that all data on the device will be erased.",
    "cf.cancel": "Cancel",
    "cf.ok": "Erase and install",

    "ts.title": "Troubleshooting",
    "ts.browser.q": "Browser not supported",
    "ts.browser.a": "Web Serial only works in Chrome, Edge, Opera or other Chromium browsers on a computer. Firefox, Safari and phones are not supported.",
    "ts.port.q": "No serial port in the list",
    "ts.port.a": "Try another cable (many are charge-only) and another USB port. Close other apps that use the port (MeshCore app over USB, serial monitors, Arduino IDE). On Linux, your user may need to be in the <code>dialout</code> group.",
    "ts.dl.q": "Download mode",
    "ts.dl.a": "Hold the <strong>Reset</strong> button on the left side for 3 seconds, until the LED turns from green to red,, then click the action again and pick the port.",
    "ts.connect.q": "Connection fails",
    "ts.connect.a": "Unplug and replug the device, enter download mode, reload the page and retry. Only one browser tab can use the port at a time.",
    "ts.flash.q": "Flashing fails or verification error",
    "ts.flash.a": "Retry the same action; nothing is lost by retrying an update. If the device no longer boots, use <strong>Fresh install / Recovery</strong>.",
    "ts.recover.q": "Recovering a bricked device",
    "ts.recover.a": "Enter download mode and run <strong>Fresh install / Recovery</strong>. It rewrites the bootloader, partition table and app. Afterwards restore your identity from a backup (MeshCore app → export / import private key).",
    "ts.more": "Advanced procedures (command line, esptool, rebuilding):",
    "ts.readme": "Documentation",

    "foot.releases": "Releases",
    "foot.issue": "Report an issue",
    "foot.license": "MIT licence",
    "foot.credits": "Board port and OLED UX originally by Gilles Bolland. MeshCore © MeshCore contributors (MIT). Community project, not affiliated with MeshCore or M5Stack."
  },

  fr: {
    "skip": "Aller à l'installation",
    "nav.docs": "Documentation",
    "nav.release": "Release",
    "hero.tag": "Le firmware MeshCore pour la M5Stack Unit C6L",
    "hero.title": "Flashe ta",
    "hero.sub": "en un clic, depuis ton navigateur",
    "fw.choose": "Ta version",
    "fw.old": "Anciennes versions",
    "fw.new": "dernière",
    "step.1": "Branche en USB",
    "step.2": "Reset 3&nbsp;s",
    "step.3": "Clique !",
    "more.info": "Détails de la version",
    "more.help": "Besoin d'aide ?",
    "more.steps": "Pas à pas",
    "theme.toggle": "Basculer entre thème clair et sombre",
    "intro.lead": "Installe ou mets à jour le firmware compagnon MeshCore (BLE + USB + Wi-Fi + Grove) sur le M5Stack Unit C6L, directement depuis ton navigateur.",
    "intro.unofficial": "Build communautaire · non officiel",
    "count.one": "flash réussi",
    "count.other": "flashs réussis",
    "count.note": "via ce site",
    "count.help": "Nombre de mises à jour et d'installations complètes terminées et vérifiées avec ce flasher, tous utilisateurs confondus. Les tentatives échouées ou annulées ne comptent pas. Anonyme : aucun cookie, rien sur toi ni sur ton appareil n'est envoyé.",

    "fw.title": "Firmware",
    "fw.channel": "Canal de publication",
    "fw.stable": "Stable",
    "fw.beta": "Bêta",
    "fw.loading": "Chargement des versions…",
    "fw.loadError": "Impossible de charger la liste des firmwares ({error}). Recharge la page ou télécharge depuis GitHub Releases.",
    "fw.version": "Version",
    "fw.latest": "dernière",
    "fw.published": "Publiée le",
    "fw.upstream": "MeshCore amont",
    "fw.build": "Build",
    "fw.downloads": "Fichiers et empreintes",
    "fw.changelog": "Notes de version",
    "fw.noChangelog": "Pas de notes de version.",
    "fw.appFile": "Image de mise à jour · écrite à {offset}",
    "fw.mergedFile": "Image complète · écrite à {offset}",

    "install.title": "Installation",
    "install.unsupported": "Ce navigateur ne peut pas accéder aux ports série USB. Utilise Chrome ou Edge sur un ordinateur (Windows, macOS, Linux, ChromeOS).",
    "install.log": "Journal technique",
    "update.title": "Mettre à jour",
    "update.sub": "garde tes contacts et réglages",
    "fresh.title": "Installation complète",
    "fresh.sub": "efface tout · récupération",

    "qs.1": "Branche le C6L avec un câble USB <strong>de données</strong>.",
    "qs.2": "Reste appuyé <strong>3 secondes</strong> sur le bouton <strong>Reset</strong>, à gauche du C6L, jusqu'à ce que la LED passe du vert au rouge, pour le mettre en mode téléchargement (DFU).",
    "qs.3": "Choisis <strong>Mettre à jour</strong> ou <strong>Installation complète</strong>.",
    "qs.4": "Sélectionne le port série dans la fenêtre du navigateur.",
    "qs.5": "Attends le message de réussite. Ne débranche pas pendant l'écriture.",
    "qs.download": "Non détecté ? Refais l'étape 2 (appui de 3 s sur <strong>Reset</strong>), puis réessaie.",
    "qs.grove": "<strong>Mode Grove (v1.19.1+) :</strong> le C6L peut servir de radio MeshCore à un appareil hôte, comme un M5Stack Tab5, via son port Grove (Settings → Connection → Mode → Grove). <strong>⚠ Sécurité électrique :</strong> les signaux UART sont en 3,3&nbsp;V et ne tolèrent pas le 5&nbsp;V. Ne branche pas l'USB-C quand le C6L est alimenté par le Grove : débranche le câble Grove avant de flasher.",

    "st.download": "Téléchargement de {file}…",
    "st.verifyFile": "Vérification de l'intégrité du fichier (SHA-256)…",
    "st.selectPort": "Sélectionne le port série du C6L…",
    "st.connecting": "Connexion à l'appareil…",
    "st.chip": "Connecté : {chip}, mémoire {flash}",
    "st.partitions": "Vérification de la table de partitions de l'appareil…",
    "st.erasing": "Effacement complet de la mémoire (environ 20 s)…",
    "st.writing": "Écriture du firmware… {pct} %",
    "st.verifyFlash": "Vérification de ce qui a été écrit…",
    "st.reset": "Redémarrage de l'appareil…",
    "st.doneUpdate": "C'est flashé ! {version} est installée, tes données sont conservées et ta C6L redémarre.",
    "st.doneUpdateNoReboot": "{version} est installée et tes données sont conservées. Dernière étape : appuie brièvement sur <strong>Reset</strong> (côté gauche), la LED repasse au vert et ta C6L démarre.",
    "st.doneUpdateMaybe": "C'est flashé ! {version} est installée et tes données sont conservées. Si la LED reste rouge, appuie brièvement sur <strong>Reset</strong> (côté gauche) pour démarrer ta C6L.",
    "st.doneFresh": "C'est flashé ! {version} est installée et ta C6L redémarre sur la configuration initiale.",
    "st.doneFreshNoReboot": "{version} est installée. Dernière étape : appuie brièvement sur <strong>Reset</strong> (côté gauche), la LED repasse au vert et ta C6L démarre sur la configuration initiale.",
    "st.doneFreshMaybe": "C'est flashé ! {version} est installée. Si la LED reste rouge, appuie brièvement sur <strong>Reset</strong> (côté gauche) pour démarrer ta C6L.",
    "st.cancelled": "Annulé. Rien n'a été écrit.",

    "err.noPort": "Aucun port sélectionné. Rien n'a été écrit.",
    "err.portBusy": "Impossible d'ouvrir le port série. Ferme les autres applications qui l'utilisent (appli MeshCore, moniteur série) et réessaie.",
    "err.connect": "Impossible de dialoguer avec l'appareil. Reste appuyé 3 s sur Reset (à gauche), jusqu'à ce que la LED passe au rouge, pour passer en mode téléchargement, puis réessaie.",
    "err.sha": "Le fichier téléchargé est corrompu (SHA-256 différent). Rien n'a été écrit. Recharge et réessaie.",
    "err.badImage": "Le fichier téléchargé n'est pas une image firmware ESP32-C6 valide. Rien n'a été écrit.",
    "err.chip": "Cet appareil est un {chip}, pas un ESP32-C6. Rien n'a été écrit.",
    "err.flashSize": "Il faut au moins 4 Mo de mémoire, l'appareil indique {flash}. Rien n'a été écrit.",
    "err.partitions": "La table de partitions de l'appareil ne correspond pas à ce firmware : une mise à jour pourrait le rendre inutilisable. Rien n'a été écrit. Utilise plutôt Installation complète / Récupération (efface les données).",
    "err.tooBig": "Ce firmware ne tient pas dans la partition applicative. Rien n'a été écrit.",
    "err.verify": "Échec de la vérification : le contenu de la mémoire ne correspond pas au firmware. Réessaie ; si l'appareil ne démarre plus, utilise Installation complète / Récupération.",
    "err.generic": "Échec du flashage : {error}",
    "err.leave": "Flashage en cours. Quitter maintenant peut rendre l'appareil inutilisable.",

    "prep.title": "Mets ta C6L en mode flash",
    "prep.body": "Maintiens le bouton <strong>Reset</strong>, sur le côté gauche, pendant 3 secondes : la LED passe du <span class=\"led-g\">vert</span> au <span class=\"led-r\">rouge</span>.",
    "prep.go": "C'est fait, choisir le port →",
    "prep.skip": "Ne plus me le rappeler",

    "cf.title": "Effacer tout l'appareil ?",
    "cf.body": "L'installation complète efface toute la mémoire : ta clé privée (identité du nœud), contacts, canaux, messages, réglages Wi-Fi et radio seront perdus. Sauvegarde d'abord ta clé privée depuis l'application MeshCore si tu veux garder ton identité.",
    "cf.ack": "Je comprends que toutes les données de l'appareil seront effacées.",
    "cf.cancel": "Annuler",
    "cf.ok": "Effacer et installer",

    "ts.title": "Dépannage",
    "ts.browser.q": "Navigateur incompatible",
    "ts.browser.a": "Web Serial ne fonctionne que dans Chrome, Edge, Opera ou d'autres navigateurs Chromium sur ordinateur. Firefox, Safari et les téléphones ne sont pas pris en charge.",
    "ts.port.q": "Aucun port série dans la liste",
    "ts.port.a": "Essaie un autre câble (beaucoup ne font que la charge) et un autre port USB. Ferme les applications qui utilisent le port (appli MeshCore en USB, moniteur série, Arduino IDE). Sous Linux, ton utilisateur doit parfois appartenir au groupe <code>dialout</code>.",
    "ts.dl.q": "Mode téléchargement",
    "ts.dl.a": "Reste appuyé 3 secondes sur le bouton <strong>Reset</strong>, à gauche, jusqu'à ce que la LED passe du vert au rouge, puis relance l'action et choisis le port.",
    "ts.connect.q": "Échec de connexion",
    "ts.connect.a": "Débranche et rebranche l'appareil, passe en mode téléchargement, recharge la page et réessaie. Un seul onglet à la fois peut utiliser le port.",
    "ts.flash.q": "Échec du flashage ou de la vérification",
    "ts.flash.a": "Relance la même action ; réessayer une mise à jour ne fait rien perdre. Si l'appareil ne démarre plus, utilise <strong>Installation complète / Récupération</strong>.",
    "ts.recover.q": "Récupérer un appareil bloqué",
    "ts.recover.a": "Passe en mode téléchargement et lance <strong>Installation complète / Récupération</strong>. Elle réécrit le bootloader, la table de partitions et l'application. Restaure ensuite ton identité depuis une sauvegarde (appli MeshCore → export / import de la clé privée).",
    "ts.more": "Procédures avancées (ligne de commande, esptool, recompilation) :",
    "ts.readme": "Documentation",

    "foot.releases": "Releases",
    "foot.issue": "Signaler un problème",
    "foot.license": "Licence MIT",
    "foot.credits": "Portage de la carte et interface OLED réalisés à l'origine par Gilles Bolland. MeshCore © contributeurs MeshCore (MIT). Projet communautaire, non affilié à MeshCore ni à M5Stack."
  }
};

let current = "en";

const escapeHtml = (s) => String(s).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

export function getLang() { return current; }

export function t(key, vars = {}) {
  const raw = (STRINGS[current] && STRINGS[current][key]) ?? STRINGS.en[key] ?? key;
  return raw.replace(/\{(\w+)\}/g, (_, k) => (k in vars ? escapeHtml(vars[k]) : `{${k}}`));
}

/** Plain-text version of t() for attributes, titles and logs. */
export function tText(key, vars = {}) {
  const el = document.createElement("span");
  el.innerHTML = t(key, vars);
  return el.textContent;
}

export function setLang(lang) {
  current = STRINGS[lang] ? lang : "en";
  document.documentElement.lang = current;
  try { localStorage.setItem("c6l-lang", current); } catch (e) { /* private mode */ }
  document.querySelectorAll("[data-i18n]").forEach((el) => { el.innerHTML = t(el.dataset.i18n); });
  document.querySelectorAll("[data-i18n-attr]").forEach((el) => {
    el.dataset.i18nAttr.split(";").forEach((pair) => {
      const [attr, key] = pair.split(":");
      el.setAttribute(attr, tText(key));
    });
  });
  document.querySelectorAll("[data-lang]").forEach((b) => b.setAttribute("aria-pressed", String(b.dataset.lang === current)));
}
