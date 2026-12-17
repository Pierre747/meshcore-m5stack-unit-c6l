// Page wiring: release list, firmware selector, install actions, language.
import { setLang, getLang, t, tText } from "./i18n.js";
import { initTheme } from "./theme.js";
import { flash, isSupported, FlashError } from "./flasher.js";
import { initCounter, countFlash, relabelCounter } from "./counter.js";

const $ = (id) => document.getElementById(id);
// Beta (pre-release) builds are test versions: hidden from the public page.
// Testers open the flasher with "?beta" in the address to see the Beta channel.
const SHOW_BETA = new URLSearchParams(location.search).has("beta");
const state = { releases: [], channel: "stable", selected: null, showOld: false, busy: false, lastStatus: null };

/* ---------- links (derived from the repo, never hard-coded per release) ---------- */

function repoFromLocation() {
  const m = location.hostname.match(/^([^.]+)\.github\.io$/);
  const name = location.pathname.split("/").filter(Boolean)[0];
  return m && name ? `${m[1]}/${name}` : "Pierre747/meshcore-m5stack-unit-c6l";
}

function setLinks(repo) {
  const base = `https://github.com/${repo}`;
  const links = {
    repo: base,
    docs: "documentation/",
    releases: `${base}/releases`,
    issues: `${base}/issues/new`,
    license: `${base}/blob/main/LICENSE`,
  };
  document.querySelectorAll("[data-link]").forEach((a) => { a.href = links[a.dataset.link] || base; });
}

/* ---------- firmware selector ---------- */

const fmtDate = (iso) => {
  if (!iso) return "—";
  return new Intl.DateTimeFormat(getLang() === "fr" ? "fr-FR" : "en-GB", { dateStyle: "long" }).format(new Date(iso));
};
const fmtSize = (n) => `${(n / 1048576).toFixed(2)} MB`;
const fmtOffset = (n) => `0x${n.toString(16)}`;

function inChannel() {
  return state.releases.filter((r) => r.channel === state.channel);
}

// Only the latest release is shown; the "Older versions" switch reveals the rest.
function visible() {
  const list = inChannel();
  return state.showOld ? list : list.slice(0, 1);
}

function renderChannel() {
  const hasBeta = state.releases.some((r) => r.channel === "beta");
  const hasStable = state.releases.some((r) => r.channel === "stable");
  $("channel").hidden = !(hasBeta && hasStable);
  $("old-toggle").hidden = inChannel().length < 2;
  $("old-toggle").setAttribute("aria-checked", String(state.showOld));
  document.querySelectorAll("[data-channel]").forEach((b) => b.setAttribute("aria-checked", String(b.dataset.channel === state.channel)));
}

function renderSelect() {
  const box = $("fw-versions");
  box.textContent = "";
  visible().forEach((r, i) => {
    const b = document.createElement("button");
    b.type = "button";
    b.className = i === 0 ? "v" : "v old";
    b.setAttribute("role", "radio");
    b.dataset.tag = r.tag;
    b.textContent = r.tag;
    if (i === 0) {
      const n = document.createElement("span");
      n.className = "new";
      n.textContent = tText("fw.new");
      b.append(n);
    }
    b.setAttribute("aria-checked", String(state.selected === r));
    b.disabled = state.busy;
    b.addEventListener("click", () => { if (!state.busy) selectTag(r.tag); });
    box.append(b);
  });
}

function renderRibbonRelease() {
  const latest = state.releases.find((r) => r.channel === "stable") || state.releases[0];
  if (!latest) return;
  $("rib-version").textContent = latest.tag;
  $("rib-release").hidden = false;
}

function linkify(container, text) {
  container.textContent = "";
  const clean = text.replace(/\*\*(.+?)\*\*/g, "$1").replace(/^#+\s*/gm, "");
  const re = /https?:\/\/[^\s)<>]+/g;
  let last = 0;
  for (const m of clean.matchAll(re)) {
    container.append(clean.slice(last, m.index));
    const a = document.createElement("a");
    a.href = m[0]; a.textContent = m[0]; a.target = "_blank"; a.rel = "noopener";
    container.append(a);
    last = m.index + m[0].length;
  }
  container.append(clean.slice(last));
}

function renderDetails() {
  const r = state.selected;
  if (!r) return;
  $("fw-date").textContent = fmtDate(r.published_at);
  $("fw-upstream").textContent = r.meshcore_tag || "—";
  $("fw-build").textContent = r.build_stamp || "—";
  $("install-version").textContent = `${r.tag}${r.channel === "beta" ? " · beta" : ""}`;

  const files = $("fw-files");
  files.textContent = "";
  [["app", "fw.appFile"], ["merged", "fw.mergedFile"]].forEach(([k, label]) => {
    const f = r.files[k];
    const li = document.createElement("li");
    const top = document.createElement("div");
    top.className = "fname";
    const a = document.createElement("a");
    a.href = f.download_url; a.textContent = f.name; a.className = "mono";
    const size = document.createElement("span");
    size.className = "muted"; size.textContent = fmtSize(f.size);
    top.append(a, size);
    const desc = document.createElement("span");
    desc.className = "sum"; desc.style.fontFamily = "var(--font-ui)";
    desc.textContent = tText(label, { offset: fmtOffset(f.offset) });
    const sum = document.createElement("span");
    sum.className = "sum"; sum.textContent = `SHA-256 ${f.sha256}`;
    li.append(top, desc, sum);
    files.append(li);
  });

  const cl = $("fw-changelog");
  if (r.changelog) linkify(cl, r.changelog); else cl.textContent = tText("fw.noChangelog");
}

function selectTag(tag) {
  state.selected = state.releases.find((r) => r.tag === tag) || inChannel()[0] || null;
  renderSelect();
  renderDetails();
  updateButtons();
}

async function loadReleases() {
  try {
    const res = await fetch("firmware/releases.json", { cache: "no-cache" });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const data = await res.json();
    if (!Array.isArray(data.releases)) throw new Error("empty");
    state.releases = SHOW_BETA ? data.releases : data.releases.filter((r) => r.channel === "stable");
    if (!state.releases.length) throw new Error("empty");
    if (data.repo) setLinks(data.repo);
    state.channel = state.releases.some((r) => r.channel === "stable") ? "stable" : "beta";
    $("fw-loading").hidden = true;
    $("fw-body").hidden = false;
    renderChannel();
    renderRibbonRelease();
    selectTag(inChannel()[0].tag);
  } catch (e) {
    $("fw-loading").hidden = true;
    const box = $("fw-error");
    box.hidden = false;
    box.dataset.error = String(e.message || e);
    box.innerHTML = t("fw.loadError", { error: box.dataset.error });
  }
}

/* ---------- install actions ---------- */

function updateButtons() {
  const ok = isSupported() && !!state.selected && !state.busy;
  $("btn-update").disabled = !ok;
  $("btn-fresh").disabled = !ok;
  document.querySelectorAll("#fw-versions .v").forEach((b) => { b.disabled = state.busy; });
  if (state.busy) document.body.dataset.busy = ""; else delete document.body.dataset.busy;
  document.querySelectorAll("[data-channel]").forEach((b) => { b.disabled = state.busy; });
  $("old-toggle").disabled = state.busy;
}

function log(line) {
  const el = $("log");
  el.textContent += `${line}\n`;
  el.scrollTop = el.scrollHeight;
}

function setStatus(key, vars = {}, kind = "busy") {
  state.lastStatus = { key, vars, kind };
  const box = $("status");
  box.hidden = false;
  box.dataset.state = kind;
  $("status-text").innerHTML = t(key, vars);
  if (kind === "busy" && !key.startsWith("st.writing")) log(`» ${tText(key, vars)}`);
}

function setProgress(pct) {
  const bar = $("progress");
  bar.hidden = pct === undefined;
  if (pct === null) { bar.removeAttribute("aria-valuenow"); bar.firstElementChild.style.width = "100%"; bar.firstElementChild.style.opacity = ".35"; return; }
  if (pct === undefined) return;
  bar.setAttribute("aria-valuenow", String(pct));
  bar.firstElementChild.style.opacity = "1";
  bar.firstElementChild.style.width = `${pct}%`;
}

const guardUnload = (e) => { e.preventDefault(); e.returnValue = tText("err.leave"); return e.returnValue; };

async function run(mode) {
  if (state.busy || !state.selected) return;
  const release = state.selected;
  state.busy = true;
  updateButtons();
  $("log").textContent = "";
  setProgress(undefined);
  addEventListener("beforeunload", guardUnload);
  try {
    log(`${mode} ${release.tag} (${release.build_stamp})`);
    const result = await flash({
      mode,
      release,
      status: (k, v) => setStatus(k, v),
      progress: (p) => setProgress(p),
      log,
    });
    setProgress(100);
    const key = mode === "update" ? "st.doneUpdate" : "st.doneFresh";
    // The boot log tells us whether the C6L restarted ("app") or stayed in
    // flash mode ("download"); without it, keep the short Reset hint.
    const boot = result && result.boot;
    const stuck = boot === "download";
    const suffix = boot === "app" ? "" : stuck ? "NoReboot" : "Maybe";
    setStatus(key + suffix, { version: release.tag }, "ok");
    celebrate(!stuck);
    $("status").scrollIntoView({ block: "nearest", behavior: "smooth" });
    countFlash(); // only reached after the MD5 read-back matched
  } catch (e) {
    console.error(e);
    if (e instanceof FlashError) {
      if (e.cause) log(String(e.cause.message || e.cause));
      setStatus(e.key, e.vars, "error");
    } else {
      setStatus("err.generic", { error: String(e.message || e) }, "error");
    }
  } finally {
    removeEventListener("beforeunload", guardUnload);
    state.busy = false;
    updateButtons();
  }
}

/* ---------- success animation ---------- */

function celebrate(rebooted) {
  const body = document.body;
  body.dataset.done = rebooted ? "rebooted" : "flashed";
  setTimeout(() => { delete body.dataset.done; }, 6000);
  if (matchMedia("(prefers-reduced-motion: reduce)").matches) return;
  // Confetti burst from the Update button, in the page colours.
  const from = $("btn-update").getBoundingClientRect();
  const cv = document.createElement("canvas");
  cv.className = "confetti";
  cv.width = innerWidth; cv.height = innerHeight;
  body.append(cv);
  const g = cv.getContext("2d");
  const css = getComputedStyle(document.documentElement);
  const cols = ["--b1", "--b2", "--b3", "--ok"].map((v) => css.getPropertyValue(v).trim()).concat("#ffffff");
  const parts = Array.from({ length: 150 }, () => ({
    x: from.left + from.width / 2, y: from.top + from.height / 2,
    vx: (Math.random() - 0.5) * 18, vy: -Math.random() * 16 - 4,
    r: Math.random() * 5 + 3, c: cols[(Math.random() * cols.length) | 0], a: Math.random() * 6,
  }));
  let n = 0;
  (function frame() {
    g.clearRect(0, 0, cv.width, cv.height);
    for (const p of parts) {
      p.vy += 0.45; p.x += p.vx; p.y += p.vy; p.a += 0.2;
      g.save(); g.translate(p.x, p.y); g.rotate(p.a); g.fillStyle = p.c; g.fillRect(-p.r, -p.r / 2, p.r * 2, p.r); g.restore();
    }
    if (++n < 120) requestAnimationFrame(frame); else cv.remove();
  })();
}

/** "Hold Reset 3 s" reminder. Resolves true when the user is ready.
 *  The dialog's button click is a user gesture, so the port picker can open right after. */
const PREP_KEY = "c6l-skip-dfu-tip";
function prepareDevice() {
  let skip = false;
  try { skip = localStorage.getItem(PREP_KEY) === "1"; } catch (e) { /* private mode */ }
  if (skip) return Promise.resolve(true);
  const dlg = $("prep");
  dlg.returnValue = "";
  dlg.showModal();
  return new Promise((resolve) => {
    dlg.addEventListener("close", () => {
      const ok = dlg.returnValue === "go";
      if (ok && $("prep-skip").checked) { try { localStorage.setItem(PREP_KEY, "1"); } catch (e) { /* ignore */ } }
      resolve(ok);
    }, { once: true });
  });
}

function confirmFresh() {
  const dlg = $("confirm-fresh");
  const ack = $("cf-ack");
  ack.checked = false;
  $("cf-ok").disabled = true;
  dlg.returnValue = "";
  dlg.showModal();
  return new Promise((resolve) => {
    dlg.addEventListener("close", () => resolve(dlg.returnValue === "confirm" && ack.checked), { once: true });
  });
}

/* ---------- init ---------- */

function init() {
  setLinks(repoFromLocation());
  setLang(document.documentElement.lang);
  initTheme($("theme-toggle"));

  document.querySelectorAll("[data-lang]").forEach((b) => b.addEventListener("click", () => {
    setLang(b.dataset.lang);
    relabelCounter();
    if (state.selected) { renderSelect(); renderDetails(); }
    const err = $("fw-error");
    if (!err.hidden) err.innerHTML = t("fw.loadError", { error: err.dataset.error });
    if (state.lastStatus) {
      const { key, vars, kind } = state.lastStatus;
      $("status-text").innerHTML = t(key, vars);
      $("status").dataset.state = kind;
    }
  }));

  document.querySelectorAll("[data-channel]").forEach((b) => b.addEventListener("click", () => {
    if (state.busy) return;
    state.channel = b.dataset.channel;
    renderChannel();
    selectTag(inChannel()[0]?.tag);
  }));

  $("old-toggle").addEventListener("click", () => {
    if (state.busy) return;
    state.showOld = !state.showOld;
    renderChannel();
    // Hiding older versions always comes back to the latest one.
    selectTag(state.showOld ? state.selected?.tag : inChannel()[0]?.tag);
  });

  // Footer shortcuts: open a folded section and scroll to it.
  document.querySelectorAll("[data-open]").forEach((b) => b.addEventListener("click", () => {
    const d = $(b.dataset.open);
    d.open = true;
    d.scrollIntoView({ behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth", block: "start" });
  }));
  $("cf-ack").addEventListener("change", (e) => { $("cf-ok").disabled = !e.target.checked; });

  $("btn-update").addEventListener("click", async () => {
    if (state.busy) return;
    if (await prepareDevice()) run("update");
  });
  $("btn-fresh").addEventListener("click", async () => {
    if (state.busy) return;
    if (await confirmFresh() && await prepareDevice()) run("fresh");
    else setStatus("st.cancelled", {}, "idle");
  });

  if (!isSupported()) $("unsupported").hidden = false;
  updateButtons();
  loadReleases();
  initCounter();
}

init();
