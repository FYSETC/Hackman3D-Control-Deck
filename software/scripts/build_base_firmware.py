from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def find_arduino_cli() -> Path | None:
    env_cli = os.environ.get("HCD_ARDUINO_CLI", "").strip()
    if env_cli:
        candidate = Path(env_cli)
        if candidate.is_file():
            return candidate

    from_path = shutil.which("arduino-cli")
    if from_path:
        return Path(from_path)

    candidates = [
        Path(r"D:\install\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"),
        Path(r"G:\install\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"),
        Path(os.environ.get("LOCALAPPDATA", "")) / r"Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
        Path(os.environ.get("ProgramFiles", "")) / r"Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe",
        Path("/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"),
    ]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    return None


def main() -> int:
    software_dir = Path(__file__).resolve().parents[1]
    project_dir = software_dir.parent
    firmware_dir = project_dir / "firmware" / "HackMan3DControlDeck"
    config_text = (firmware_dir / "HCD_Config.h").read_text(encoding="utf-8")
    match = re.search(r'FIRMWARE_VERSION\[\]\s*=\s*"([^"]+)"', config_text)
    if not match:
        print("Unable to read FIRMWARE_VERSION from HCD_Config.h", file=sys.stderr)
        return 1
    version = match.group(1)

    cli = find_arduino_cli()
    if cli is None:
        print(
            "Warning: arduino-cli was not found; using existing packaged HCD-BASE hex.",
            file=sys.stderr,
        )
        return 0

    with tempfile.TemporaryDirectory(prefix="hcd-fw-") as tmp:
        tmp_path = Path(tmp)
        build_dir = tmp_path / "build"
        out_dir = tmp_path / "out"
        build_dir.mkdir(parents=True, exist_ok=True)
        out_dir.mkdir(parents=True, exist_ok=True)

        cmd = [
            str(cli),
            "compile",
            "--clean",
            "--fqbn",
            "arduino:avr:leonardo",
            "--build-property",
            'build.usb_product="HackMan3D Control Deck"',
            "--build-property",
            'build.usb_manufacturer="HackMan3D"',
            "--build-path",
            str(build_dir),
            "--output-dir",
            str(out_dir),
            str(firmware_dir),
        ]
        print(f"Building HCD-BASE {version} firmware with {cli}...")
        subprocess.run(cmd, check=True)

        built_hex = out_dir / "HackMan3DControlDeck.ino.hex"
        target_dir = software_dir / "src" / "hackman_control_deck" / "assets" / "firmware"
        target_dir.mkdir(parents=True, exist_ok=True)
        target_hex = target_dir / f"HackMan3DControlDeck-HCD-BASE-{version}.hex"
        shutil.copy2(built_hex, target_hex)
        print(f"Packaged firmware updated: {target_hex} ({target_hex.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
