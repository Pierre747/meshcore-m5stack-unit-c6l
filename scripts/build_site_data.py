#!/usr/bin/env python3
"""Build the firmware data served by the web flasher (GitHub Pages).

For each published GitHub Release (newest first) this script:
  * downloads the app image (``*-vX.Y.Z.bin``, flashed at 0x10000) and the
    merged image (``*-vX.Y.Z-merged.bin``, flashed at 0x0);
  * validates them (ESP image magic, ESP32-C6 chip id, partition table,
    app fits in app0, merged image really contains the app image, embedded
    version string matches the tag);
  * computes SHA-256 (checked by the browser before flashing) and MD5
    (compared with the flash read-back after writing);
  * writes ``<out>/<tag>/<files>`` and ``<out>/releases.json``.

Releases that fail validation are skipped with a warning, never served.
Nothing here is hard-coded per version: everything comes from the Releases,
their optional ``firmware-metadata.json`` asset and ``COMPAT.json`` at the tag.

Needs only Python 3 and an authenticated ``gh`` CLI (GH_TOKEN in Actions).

Local preview:
    python3 scripts/build_site_data.py --repo OWNER/REPO --out docs/firmware
    python3 -m http.server -d docs 8000   # then open http://localhost:8000
"""
from __future__ import annotations

import argparse
import base64
import datetime as dt
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

APP_OFFSET = 0x10000
MERGED_OFFSET = 0x0
PARTITION_TABLE_OFFSET = 0x8000
PARTITION_TABLE_SIZE = 0xC00
ESP_IMAGE_MAGIC = 0xE9
ESP32C6_CHIP_ID = 0x000D
EXPECTED_FLASH_BYTES = 4 * 1024 * 1024


def warn(msg: str) -> None:
    print(f"::warning::{msg}" if os.environ.get("GITHUB_ACTIONS") else f"WARNING: {msg}",
          file=sys.stderr)


def gh_api(path: str, raw: bool = False) -> bytes:
    cmd = ["gh", "api", path]
    if raw:
        cmd[2:2] = ["-H", "Accept: application/octet-stream"]
    return subprocess.run(cmd, check=True, capture_output=True).stdout


def gh_json(path: str):
    return json.loads(gh_api(path))


def list_releases(repo: str, limit: int) -> list[dict]:
    out: list[dict] = []
    page = 1
    while len(out) < limit:
        batch = gh_json(f"repos/{repo}/releases?per_page=100&page={page}")
        if not batch:
            break
        out.extend(r for r in batch if not r.get("draft"))
        page += 1
    out.sort(key=lambda r: r.get("published_at") or "", reverse=True)
    return out[:limit]


def parse_partitions(table: bytes) -> list[dict]:
    parts = []
    for i in range(0, len(table), 32):
        e = table[i:i + 32]
        if e[:2] != b"\xaa\x50":
            break
        ptype, subtype = e[2], e[3]
        offset, size = struct.unpack("<II", e[4:12])
        name = e[12:28].split(b"\0", 1)[0].decode("ascii", "replace")
        parts.append({"name": name, "type": ptype, "subtype": subtype,
                      "offset": offset, "size": size})
    return parts


def check_esp_image(data: bytes, label: str) -> None:
    if len(data) < 24 or data[0] != ESP_IMAGE_MAGIC:
        raise ValueError(f"{label}: not an ESP image (bad magic)")
    chip_id = struct.unpack("<H", data[12:14])[0]
    if chip_id != ESP32C6_CHIP_ID:
        raise ValueError(f"{label}: chip id 0x{chip_id:04x} is not ESP32-C6")


def build_stamp(app: bytes, tag: str) -> str | None:
    m = re.search(re.escape(tag.encode()) + rb"-[0-9a-f]{6,40}", app)
    return m.group(0).decode() if m else None


def meshcore_tag_for(repo: str, tag: str, meta: dict) -> str | None:
    if meta.get("meshcore_tag"):
        return meta["meshcore_tag"]
    try:
        c = gh_json(f"repos/{repo}/contents/COMPAT.json?ref={tag}")
        return json.loads(base64.b64decode(c["content"])).get("meshcore_tag")
    except Exception as exc:  # noqa: BLE001 - best effort metadata
        warn(f"{tag}: cannot read COMPAT.json ({exc})")
        return None


def file_entry(name: str, data: bytes, tag: str, offset: int, url: str) -> dict:
    return {
        "name": name,
        "path": f"firmware/{tag}/{name}",
        "size": len(data),
        "offset": offset,
        "sha256": hashlib.sha256(data).hexdigest(),
        "md5": hashlib.md5(data).hexdigest(),  # noqa: S324 - matches esptool flash read-back
        "download_url": url,
    }


def process_release(repo: str, rel: dict, out: Path) -> dict:
    tag = rel["tag_name"]
    assets = {a["name"]: a for a in rel.get("assets", [])}
    merged_name = next((n for n in assets if n.endswith("-merged.bin")), None)
    if not merged_name:
        raise ValueError("no *-merged.bin asset")
    app_name = merged_name.replace("-merged.bin", ".bin")
    if app_name not in assets:
        raise ValueError(f"no app image {app_name}")

    meta: dict = {}
    if "firmware-metadata.json" in assets:
        meta = json.loads(gh_api(
            f"repos/{repo}/releases/assets/{assets['firmware-metadata.json']['id']}", raw=True))

    app = gh_api(f"repos/{repo}/releases/assets/{assets[app_name]['id']}", raw=True)
    merged = gh_api(f"repos/{repo}/releases/assets/{assets[merged_name]['id']}", raw=True)
    if len(app) != assets[app_name]["size"] or len(merged) != assets[merged_name]["size"]:
        raise ValueError("download size mismatch")

    for name, blob in ((app_name, app), (merged_name, merged)):
        expected = (meta.get("files") or {}).get(name, {}).get("sha256")
        if expected and expected != hashlib.sha256(blob).hexdigest():
            raise ValueError(f"{name}: SHA-256 differs from firmware-metadata.json")

    check_esp_image(app, app_name)
    check_esp_image(merged, merged_name)
    if merged[APP_OFFSET:APP_OFFSET + len(app)] != app:
        raise ValueError("merged image does not contain the app image at 0x10000")
    if len(merged) > EXPECTED_FLASH_BYTES:
        raise ValueError("merged image larger than 4 MB flash")

    parts = parse_partitions(merged[PARTITION_TABLE_OFFSET:PARTITION_TABLE_OFFSET + PARTITION_TABLE_SIZE])
    app0 = next((p for p in parts if p["type"] == 0 and p["offset"] == APP_OFFSET), None)
    if not app0:
        raise ValueError("partition table has no app partition at 0x10000")
    if len(app) > app0["size"]:
        raise ValueError(f"app ({len(app)} B) larger than {app0['name']} ({app0['size']} B)")
    if any(p["offset"] + p["size"] > EXPECTED_FLASH_BYTES for p in parts):
        raise ValueError("partition table exceeds 4 MB flash")

    stamp = build_stamp(app, tag)
    if not stamp:
        raise ValueError(f"app image does not embed version string {tag}-<hash>")

    dest = out / tag
    dest.mkdir(parents=True, exist_ok=True)
    (dest / app_name).write_bytes(app)
    (dest / merged_name).write_bytes(merged)

    return {
        "tag": tag,
        "name": rel.get("name") or tag,
        "channel": "beta" if rel.get("prerelease") else "stable",
        "published_at": rel.get("published_at"),
        "html_url": rel.get("html_url"),
        "meshcore_tag": meshcore_tag_for(repo, tag, meta),
        "build_stamp": stamp,
        "changelog": (rel.get("body") or "").strip(),
        "files": {
            "app": file_entry(app_name, app, tag, APP_OFFSET, assets[app_name]["browser_download_url"]),
            "merged": file_entry(merged_name, merged, tag, MERGED_OFFSET,
                                 assets[merged_name]["browser_download_url"]),
        },
        "partition_table": {
            "offset": PARTITION_TABLE_OFFSET,
            "sha256": hashlib.sha256(
                merged[PARTITION_TABLE_OFFSET:PARTITION_TABLE_OFFSET + PARTITION_TABLE_SIZE]).hexdigest(),
            "entries": parts,
        },
        "flash": {"chip": "ESP32-C6", "size": "4MB", "mode": "dio", "freq": "80m"},
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY"), required=False)
    ap.add_argument("--out", default="docs/firmware")
    ap.add_argument("--max-releases", type=int, default=10)
    args = ap.parse_args()
    if not args.repo:
        ap.error("--repo is required outside GitHub Actions")

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    served = []
    for rel in list_releases(args.repo, args.max_releases):
        try:
            entry = process_release(args.repo, rel, out)
        except Exception as exc:  # noqa: BLE001 - skip invalid release, keep the others
            warn(f"skipping release {rel.get('tag_name')}: {exc}")
            continue
        served.append(entry)
        print(f"OK {entry['tag']} ({entry['channel']}) {entry['build_stamp']} "
              f"app sha256={entry['files']['app']['sha256'][:12]}…")

    if not served:
        print("ERROR: no valid firmware release to serve", file=sys.stderr)
        return 1

    data = {
        "schema": 1,
        "generated_at": dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds"),
        "repo": args.repo,
        "releases": served,
    }
    (out / "releases.json").write_text(json.dumps(data, indent=2) + "\n")
    print(f"Wrote {out / 'releases.json'} with {len(served)} release(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
