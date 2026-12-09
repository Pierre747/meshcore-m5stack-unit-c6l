// Flash counter: number of successful flashes made with this site.
//
// The site is static (GitHub Pages), so the total lives in Abacus, a free,
// open-source counting API (https://github.com/JasonLovesDoggo/abacus):
// no cookie, no account, no script loaded from it, just one JSON request.
//   * on page load: GET /get/... reads the total (never increments);
//   * after a flash that passed the MD5 read-back check: GET /hit/... adds 1.
// Failed or cancelled flashes are not counted. Nothing about the device or
// the user is sent. If the service is unreachable the counter stays hidden.
import { getLang, t } from "./i18n.js";

const API = "https://abacus.jasoncameron.dev";
const NAMESPACE = "pierre747-meshcore-c6l";
const KEY = "flashes";

const $ = (id) => document.getElementById(id);
let value = null;

const fmt = (n) => new Intl.NumberFormat(getLang() === "fr" ? "fr-FR" : "en-GB").format(n);

function labelKey(n) {
  // French: 0 and 1 are singular ("0 flash réussi"); English: only 1.
  const singular = getLang() === "fr" ? n < 2 : n === 1;
  return singular ? "count.one" : "count.other";
}

function paint(n) {
  $("flash-count").textContent = fmt(n);
  $("flash-count-label").innerHTML = t(labelKey(n));
}

function animateTo(target, from = 0) {
  const reduce = matchMedia("(prefers-reduced-motion: reduce)").matches;
  if (reduce || target === from) { paint(target); return; }
  const start = performance.now();
  const dur = Math.min(1200, 400 + Math.abs(target - from) * 25);
  const step = (now) => {
    const k = Math.min(1, (now - start) / dur);
    const eased = 1 - Math.pow(1 - k, 3);
    paint(Math.round(from + (target - from) * eased));
    if (k < 1) requestAnimationFrame(step);
  };
  requestAnimationFrame(step);
}

async function call(action) {
  const ctrl = new AbortController();
  const timer = setTimeout(() => ctrl.abort(), 6000);
  try {
    const res = await fetch(`${API}/${action}/${NAMESPACE}/${KEY}`, {
      signal: ctrl.signal, cache: "no-store", credentials: "omit", referrerPolicy: "no-referrer",
    });
    if (action === "get" && res.status === 404) return 0; // nobody has flashed yet
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const data = await res.json();
    if (!Number.isFinite(data.value)) throw new Error("bad payload");
    return data.value;
  } finally {
    clearTimeout(timer);
  }
}

export async function initCounter() {
  try {
    value = await call("get");
    $("flash-counter").hidden = false;
    animateTo(value);
  } catch (e) {
    console.info("flash counter unavailable:", e.message || e);
  }
}

/** Call once after a verified, successful flash. Never throws. */
export async function countFlash() {
  try {
    const before = value ?? 0;
    value = await call("hit");
    const box = $("flash-counter");
    box.hidden = false;
    animateTo(value, before);
    box.classList.remove("bump");
    void box.offsetWidth; // restart the animation
    box.classList.add("bump");
  } catch (e) {
    console.info("flash not counted:", e.message || e);
  }
}

/** Re-render in the current language (number format and plural). */
export function relabelCounter() {
  if (value !== null) paint(value);
}
