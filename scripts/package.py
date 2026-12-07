from __future__ import annotations

import argparse
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FRAMEWORK_TOOLS = ROOT / "utsk-mod-framework" / "framework" / "tools"
MODS_DIR = ROOT / "mods"
DATA_SRC = ROOT / "implementation-python"

PACKAGE_NAME = "com.utsk.gridlessdreams"
APP_NAME = "GridlessDreams"
DATA_DIR = "gridlessdreams"
API_ENDPOINT_OLD = "https://lb-api.wds-stellarium.com"
API_ENDPOINT_NEW = "http://127.0.0.1:39046"

KEYSTORE = ROOT / "Dreams.keystore"
KS_ALIAS = "Dreams"
SECRETS = ROOT / "secrets.json"

SHAREDASSETS = "sharedassets0.assets"
ANDROID_DATA = "assets/bin/Data/"
SPLIT_CHUNK = 1024 * 1024


def log(msg: str) -> None:
    print(f"[package] {msg}", flush=True)


def keystore_password() -> str:
    password = os.environ.get("DREAMS_KS_PASS", "")
    if not password and SECRETS.is_file():
        password = json.loads(SECRETS.read_text(encoding="utf-8")).get(
            "keystore_password", ""
        )
    if not password:
        raise SystemExit(
            f"no keystore password: set DREAMS_KS_PASS or keystore_password in {SECRETS.name}"
        )
    return password


def bundle_data(dest: Path, data_src: Path) -> None:
    for sub in ("_data/masterdata", "_data/episodes"):
        src = data_src / sub
        if not src.is_dir():
            raise SystemExit(
                f"{src} not found (run download_masterdata / download_all_assets)"
            )
        shutil.copytree(src, dest / sub)
        log(f"bundled {sub} ({sum(1 for p in src.rglob('*') if p.is_file())} files)")

    seed = data_src / "db" / "default_account.json"
    if not seed.is_file():
        raise SystemExit(f"{seed} not found")
    (dest / "db").mkdir(parents=True, exist_ok=True)
    shutil.copy(seed, dest / "db" / seed.name)
    log("bundled db/default_account.json")

    certs = [
        data_src / "certs" / name for name in ("realtime-cert.pem", "realtime-key.pem")
    ]
    if all(c.is_file() for c in certs):
        (dest / "certs").mkdir(parents=True, exist_ok=True)
        for c in certs:
            shutil.copy(c, dest / "certs" / c.name)
        log("bundled certs/ (realtime TLS cert + key)")
    else:
        log(
            f"WARNING: realtime cert not found in {data_src / 'certs'}; realtime will not start"
        )


def _rewrite_unity_string(raw: bytes, old: bytes, new: bytes) -> bytes:
    idx = raw.find(old)
    if idx < 4 or raw.find(old, idx + 1) >= 0:
        raise SystemExit(f"{old!r} must occur exactly once in its object")
    if struct.unpack_from("<I", raw, idx - 4)[0] != len(old):
        raise SystemExit(f"{old!r} is not a length-prefixed string field")
    old_total = 4 + ((len(old) + 3) & ~3)
    field = (
        struct.pack("<I", len(new)) + new + b"\x00" * (((len(new) + 3) & ~3) - len(new))
    )
    return raw[: idx - 4] + field + raw[idx - 4 + old_total :]


def patch_endpoint(data: bytes) -> bytes:
    import UnityPy

    old, new = API_ENDPOINT_OLD.encode(), API_ENDPOINT_NEW.encode()
    if old not in data:
        raise SystemExit(
            f"{API_ENDPOINT_OLD} not in {SHAREDASSETS} (different game version?)"
        )
    with tempfile.TemporaryDirectory(
        prefix="gd_sharedassets_", ignore_cleanup_errors=True
    ) as tmp:
        src = Path(tmp) / SHAREDASSETS
        src.write_bytes(data)
        env = UnityPy.load(str(src))
        targets = [o for o in env.objects if old in o.get_raw_data()]
        if len(targets) != 1:
            raise SystemExit(
                f"expected one object holding {API_ENDPOINT_OLD}, found {len(targets)}"
            )
        targets[0].set_raw_data(
            _rewrite_unity_string(targets[0].get_raw_data(), old, new)
        )
        out_dir = Path(tmp) / "out"
        out_dir.mkdir()
        env.save(out_path=str(out_dir))
        patched = next(out_dir.rglob(SHAREDASSETS)).read_bytes()
    if new not in patched or old in patched:
        raise SystemExit("API endpoint was not rewritten cleanly")
    log(f"API endpoint {API_ENDPOINT_OLD} -> {API_ENDPOINT_NEW}")
    return patched


def _split_index(name: str) -> int:
    return int(name.rsplit(".split", 1)[1])


def _android_sharedassets(package: zipfile.ZipFile) -> dict[str, bytes]:
    names = [
        n
        for n in package.namelist()
        if n == ANDROID_DATA + SHAREDASSETS
        or n.startswith(ANDROID_DATA + SHAREDASSETS + ".split")
    ]
    return {n: package.read(n) for n in names}


def android_overlay(package_path: Path, overlay: Path) -> None:
    with zipfile.ZipFile(package_path) as package:
        files = _android_sharedassets(package)
        for inner in [n for n in package.namelist() if n.endswith(".apk")]:
            if files:
                break
            with zipfile.ZipFile(io.BytesIO(package.read(inner))) as apk:
                files = _android_sharedassets(apk)
    if not files:
        raise SystemExit(f"{SHAREDASSETS} not found in {package_path.name}")

    single = ANDROID_DATA + SHAREDASSETS
    if single in files:
        out = {single: patch_endpoint(files[single])}
    else:
        names = sorted(files, key=_split_index)
        patched = patch_endpoint(b"".join(files[n] for n in names))
        chunks = [
            patched[i : i + SPLIT_CHUNK] for i in range(0, len(patched), SPLIT_CHUNK)
        ]
        if len(chunks) != len(names):
            raise SystemExit(
                f"patched {SHAREDASSETS} needs {len(chunks)} chunks, the game ships {len(names)}"
            )
        out = {
            f"{ANDROID_DATA}{SHAREDASSETS}.split{i}": c for i, c in enumerate(chunks)
        }
    for name, data in out.items():
        (overlay / name).parent.mkdir(parents=True, exist_ok=True)
        (overlay / name).write_bytes(data)


def ios_overlay(ipa_path: Path, overlay: Path) -> None:
    with zipfile.ZipFile(ipa_path) as ipa:
        name = next(
            (
                n
                for n in ipa.namelist()
                if n.count("/") == 3 and n.endswith(".app/Data/" + SHAREDASSETS)
            ),
            None,
        )
        if not name:
            raise SystemExit(f"Data/{SHAREDASSETS} not found in {ipa_path.name}")
        data = ipa.read(name)
    (overlay / "Data").mkdir(parents=True, exist_ok=True)
    (overlay / "Data" / SHAREDASSETS).write_bytes(patch_endpoint(data))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("input", type=Path, help="store XAPK / APK / decrypted IPA")
    ap.add_argument("-o", "--output", type=Path, required=True)
    ap.add_argument(
        "--lib", type=Path, required=True, help="libutskmod.so / libutskmod.dylib"
    )
    ap.add_argument(
        "--data-src",
        type=Path,
        default=DATA_SRC,
        help="server-of-dreams checkout with _data/",
    )
    args = ap.parse_args()

    kind = args.input.suffix.lower()
    if kind not in (".xapk", ".apk", ".ipa"):
        raise SystemExit("input must be an .xapk, .apk or .ipa")

    with tempfile.TemporaryDirectory(
        prefix="gd_overlay_", ignore_cleanup_errors=True
    ) as tmp:
        overlay = Path(tmp)
        cmd: list[str | Path]
        if kind == ".ipa":
            bundle_data(overlay / DATA_DIR, args.data_src)
            ios_overlay(args.input, overlay)
            cmd = [
                FRAMEWORK_TOOLS / "inject_ios.py",
                "--ipa",
                args.input,
                "--dylib",
                args.lib,
            ]
            cmd += ["--bundle-id", PACKAGE_NAME, "--file-sharing", "--allow-http"]
        else:
            if not KEYSTORE.is_file():
                raise SystemExit(f"keystore not found at {KEYSTORE}")
            bundle_data(overlay / "assets" / DATA_DIR, args.data_src)
            android_overlay(args.input, overlay)
            source = "--xapk" if kind == ".xapk" else "--apk"
            cmd = [
                FRAMEWORK_TOOLS / "inject_android.py",
                source,
                args.input,
                "--so",
                args.lib,
            ]
            cmd += ["--package", PACKAGE_NAME, "--cleartext", "--debuggable"]
            cmd += [
                "--keystore",
                KEYSTORE,
                "--ks-alias",
                KS_ALIAS,
                "--ks-pass",
                keystore_password(),
            ]
        cmd += [
            "--src",
            MODS_DIR,
            "--overlay",
            overlay,
            "--app-name",
            APP_NAME,
            "-o",
            args.output,
        ]
        subprocess.run([sys.executable, *map(str, cmd)], check=True)
    log(f"done -> {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
