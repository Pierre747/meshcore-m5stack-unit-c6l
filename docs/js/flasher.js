// Flashing logic on top of esptool-js (vendored, Apache-2.0).
//
// Two independent paths:
//   update : app image only at 0x10000. Never erases the chip. Refuses to run
//            unless the device partition table matches the firmware's, so the
//            NVS / SPIFFS partitions holding keys, contacts and settings are
//            left untouched.
//   fresh  : full chip erase, then merged image (bootloader + partition table
//            + app) at 0x0. The caller must have obtained explicit consent.
//
// Safety checks, in order (nothing is written until all pass):
//   1. SHA-256 and size of the downloaded file match releases.json.
//   2. File is an ESP image built for ESP32-C6 (magic 0xE9, chip id 0x000D).
//   3. Connected chip is an ESP32-C6 with at least 4 MB flash.
//   4. update only: partition table on the device == expected table, and the
//      app fits in the app partition.
// After writing, the flash MD5 computed by the chip is compared with the
// expected MD5 of the file.

const ESPTOOL_URL = new URL("../vendor/esptool-js/esptool-js-0.7.1.mjs", import.meta.url);
const PT_OFFSET = 0x8000;
const PT_SIZE = 0xC00;
const ESP32C6_CHIP_ID = 0x000d;
const FLASH_BAUD = 921600;

export class FlashError extends Error {
  constructor(key, vars = {}, cause) {
    super(key);
    this.key = key;
    this.vars = vars;
    this.cause = cause;
  }
}

export const isSupported = () => "serial" in navigator;

const hex = (buf) => [...new Uint8Array(buf)].map((b) => b.toString(16).padStart(2, "0")).join("");

async function sha256(data) {
  return hex(await crypto.subtle.digest("SHA-256", data));
}

function parsePartitions(bytes) {
  const out = [];
  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (let i = 0; i + 32 <= bytes.length; i += 32) {
    if (bytes[i] !== 0xaa || bytes[i + 1] !== 0x50) break;
    const nameBytes = bytes.subarray(i + 12, i + 28);
    const end = nameBytes.indexOf(0);
    out.push({
      name: new TextDecoder().decode(end < 0 ? nameBytes : nameBytes.subarray(0, end)),
      type: bytes[i + 2],
      subtype: bytes[i + 3],
      offset: dv.getUint32(i + 4, true),
      size: dv.getUint32(i + 8, true),
    });
  }
  return out;
}

function samePartitions(a, b) {
  if (a.length !== b.length) return false;
  return a.every((p, i) => {
    const q = b[i];
    return p.name === q.name && p.type === q.type && p.subtype === q.subtype && p.offset === q.offset && p.size === q.size;
  });
}

async function download(file, status) {
  status("st.download", { file: file.name });
  const res = await fetch(file.path, { cache: "no-cache" });
  if (!res.ok) throw new FlashError("err.generic", { error: `HTTP ${res.status} ${file.path}` });
  const data = new Uint8Array(await res.arrayBuffer());
  status("st.verifyFile");
  const digest = await sha256(data);
  if (data.length !== file.size || digest !== file.sha256) throw new FlashError("err.sha");
  if (data[0] !== 0xe9 || (data[12] | (data[13] << 8)) !== ESP32C6_CHIP_ID) throw new FlashError("err.badImage");
  return data;
}

/**
 * @param {object} o
 * @param {"update"|"fresh"} o.mode
 * @param {object} o.release      entry from releases.json
 * @param {(key:string, vars?:object)=>void} o.status
 * @param {(pct:number|null)=>void} o.progress
 * @param {(line:string)=>void} o.log
 */
export async function flash({ mode, release, status, progress, log }) {
  if (mode !== "update" && mode !== "fresh") throw new Error(`unknown mode ${mode}`);
  const file = mode === "update" ? release.files.app : release.files.merged;

  // 1. Pick the port first: the browser requires this right after the click.
  status("st.selectPort");
  let port;
  try {
    port = await navigator.serial.requestPort();
  } catch (e) {
    throw new FlashError("err.noPort", {}, e);
  }

  // 2. Download + integrity check before touching the device.
  const data = await download(file, status);
  log(`${file.name}: ${data.length} B, sha256 ${file.sha256}`);

  const { ESPLoader, Transport } = await import(ESPTOOL_URL.href);
  const transport = new Transport(port, false);
  const terminal = { clean() {}, writeLine: (l) => log(l), write: (l) => log(l) };
  let connected = false;
  let flashed = false;

  try {
    // 3. Connect and identify the chip.
    status("st.connecting");
    const loader = new ESPLoader({ transport, baudrate: FLASH_BAUD, romBaudrate: 115200, terminal });
    try {
      await loader.main();
      connected = true;
    } catch (e) {
      const msg = String(e && e.message || e);
      throw new FlashError(/open|busy|access|lock/i.test(msg) ? "err.portBusy" : "err.connect", {}, e);
    }
    const chipName = loader.chip.CHIP_NAME;
    if (!/ESP32-C6/i.test(chipName)) throw new FlashError("err.chip", { chip: chipName });
    const flashSize = (await loader.detectFlashSize()) || "?";
    status("st.chip", { chip: chipName, flash: flashSize });
    // The images use a 4 MB layout; bigger chips (the C6L ships with 16 MB) work too.
    const mb = parseInt(flashSize, 10);
    if (!(mb >= 4)) throw new FlashError("err.flashSize", { flash: flashSize });

    // 4. Mode-specific preparation.
    if (mode === "update") {
      status("st.partitions");
      const onDevice = parsePartitions(await loader.readFlash(PT_OFFSET, PT_SIZE));
      const expected = release.partition_table.entries;
      log(`device partitions: ${onDevice.map((p) => `${p.name}@0x${p.offset.toString(16)}`).join(", ") || "none"}`);
      if (!samePartitions(onDevice, expected)) throw new FlashError("err.partitions");
      const app0 = expected.find((p) => p.type === 0 && p.offset === file.offset);
      if (!app0 || data.length > app0.size) throw new FlashError("err.tooBig");
    } else {
      status("st.erasing");
      progress(null);
      await loader.eraseFlash();
    }

    // 5. Write. Image headers are kept as built ("keep") so the MD5 check below
    //    compares the exact bytes of the release file.
    progress(0);
    status("st.writing", { pct: 0 });
    await loader.writeFlash({
      fileArray: [{ data, address: file.offset }],
      flashMode: "keep",
      flashFreq: "keep",
      flashSize: "keep",
      eraseAll: false,
      compress: true,
      reportProgress: (_i, written, total) => {
        const pct = Math.floor((written / total) * 100);
        progress(pct);
        status("st.writing", { pct });
      },
    });

    // 6. Verify with the MD5 computed by the chip over the written region.
    status("st.verifyFlash");
    const md5 = String(await loader.flashMd5sum(file.offset, data.length)).toLowerCase();
    log(`flash md5 ${md5}, expected ${file.md5}`);
    if (md5 !== file.md5) throw new FlashError("err.verify");

    // 7. Reboot happens after the port is closed: see rebootAndWatch().
    flashed = true;
  } catch (e) {
    if (e instanceof FlashError) throw e;
    throw new FlashError(connected ? "err.generic" : "err.connect", { error: String(e && e.message || e) }, e);
  } finally {
    try { await transport.disconnect(); } catch (e) { /* already closed */ }
  }

  // 8. Reboot into the new firmware and watch the boot log to confirm it.
  status("st.reset");
  const boot = flashed ? await rebootAndWatch(port, log) : "unknown";
  return { boot }; // "app" | "download" | "unknown"
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

/**
 * esptool-js 0.7.1's after("hard_reset") only releases RTS, which never
 * resets the ESP32-C6 through its USB-Serial-JTAG: the C6L stayed in
 * download mode. We reopen the port ourselves, pulse the reset like Python
 * esptool (DTR low so GPIO9 is not forced, RTS high = reset), then read the
 * ROM boot log, which the C6 also prints on USB-Serial-JTAG. The USB device
 * stays enumerated across this reset, so the boot log is the only sign.
 */
async function rebootAndWatch(port, log) {
  const text = [];
  let reader = null;
  try {
    await port.open({ baudRate: 115200 });
    await port.setSignals({ dataTerminalReady: false, requestToSend: false });
    log("Hard resetting via RTS pulse (USB-Serial-JTAG)...");
    reader = port.readable.getReader();
    const decoder = new TextDecoder();
    const reading = (async () => {
      for (;;) {
        const { value, done } = await reader.read();
        if (done) break;
        text.push(decoder.decode(value, { stream: true }));
      }
    })().catch(() => {});
    await port.setSignals({ dataTerminalReady: false, requestToSend: true });
    await sleep(200);
    await port.setSignals({ dataTerminalReady: false, requestToSend: false });
    // Stop as soon as the ROM line says where it booted from, else after 4 s.
    const t0 = Date.now();
    while (Date.now() - t0 < 4000 && !/boot:0x[0-9a-f]+/i.test(text.join(""))) await sleep(100);
    await sleep(300);
    await reader.cancel().catch(() => {});
    await reading;
  } catch (e) {
    log(`reset: ${e.message || e}`);
  } finally {
    try { reader && reader.releaseLock(); } catch (e) { /* ignore */ }
    try { await port.close(); } catch (e) { /* ignore */ }
  }
  const out = text.join("");
  const line = (out.match(/rst:[^\r\n]*/i) || [])[0];
  if (line) log(line.trim());
  if (/DOWNLOAD/i.test(line || "")) { log("device is still in download mode"); return "download"; }
  if (/boot:0x[0-9a-f]+/i.test(out) || /ESP-ROM|entry 0x|MeshCore/i.test(out)) { log("device rebooted into the firmware"); return "app"; }
  log("no boot log seen (the reset was sent)");
  return "unknown";
}
