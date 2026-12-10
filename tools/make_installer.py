#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the flat install site: the installer at the root, the package beside it.

  index.html                  web/omni_installer.html with fm1pkg.js, fm1ota.js and the metadata inlined
  firmware/sharp-VERSION.fwsc the package the installer writes; also the download
  worker.js, manifest.json    the static-asset Worker that serves the two

  tools/make_installer.py build/sharp-1.0.fwsc 1.0 build/publish

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_8XXYYZZ, is what
the installer checks the download against and what the FM-1 reports after the install.
"""
import json
import re
import shutil
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "web"))
from make_site import product_of, strip_module  # noqa: E402

WORKER = """/* the installer page and the package, as static assets */
export default {
  async fetch(request, env) {
    const res = await env.ASSETS.fetch(request);
    const h = new Headers(res.headers);
    h.set("cache-control", "no-store");
    return new Response(res.body, { status: res.status, headers: h });
  },
}
"""

MANIFEST = {
    "entrypoint": "worker.js",
    "compatibilityDate": "2026-12-01",
    "modules": [{"name": "worker.js", "type": "esm", "path": "worker.js"}],
    "assetsDirectory": ".",
}

SITE_ID = "ebc79019-438a-462a-a8af-e6d3bb830b99"
URLS = {
    "preview": "https://fm1-omni-installer-k0ccbz-preview.freebuff.site",
    "production": "https://fm1-omni-installer-k0ccbz.freebuff.site",
}


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_8\d{6}", product):
        raise SystemExit(f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"sharp-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    if out.exists():
        shutil.rmtree(out)
    (out / "firmware").mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    page = (SRC / "web" / "omni_installer.html").read_text(encoding="utf-8")
    lib = strip_module((SRC / "web" / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((SRC / "web" / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": version, "product": product, "pkg": "firmware/" + name})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"omni_installer.html must contain {mark} once")
    (out / "index.html").write_text(page.replace("/*LIB*/", lib).replace("/*META*/", meta), encoding="utf-8")
    (out / "worker.js").write_text(WORKER, encoding="utf-8")
    (out / "manifest.json").write_text(json.dumps(MANIFEST, indent=2) + "\n", encoding="utf-8")
    (out / "site.txt").write_text(
        f"siteId {SITE_ID}\npreview    {URLS['preview']}\nproduction {URLS['production']}\n"
        f"Sunharp {version} ({product})\n", encoding="utf-8")
    print(f"installer: {out}: index.html, firmware/{name} ({len(raw)} B, {product})")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    main(*sys.argv[1:4])
