"""Validate the local example in isolation, using disposable build-only secrets."""

import argparse
import base64
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = ROOT / "examples/nanoc6-thread.yaml"


def run_config(path, error=None):
    result = subprocess.run(
        ["esphome", "config", str(path)], capture_output=True, text=True
    )
    output = result.stdout + result.stderr
    if error is None:
        assert result.returncode == 0, output
    else:
        assert result.returncode != 0 and error in output, output


def check_generated(path, thermostat, fan, compile_firmware=False):
    flags = [] if compile_firmware else ["--only-generate"]
    subprocess.run(["esphome", "compile", *flags, str(path)], check=True)
    build = path.parent / "build/mitsubishi-ac"
    main = (build / "src/main.cpp").read_text()
    expected = [
        "new(mt_ac) matter::MatterComponent()",
        f"mt_ac->register_endpoint({fan}, mitsubishi_matter::build_fan)",
        f"mt_ac->register_endpoint({thermostat}, []",
        f"mt_ac->register_endpoint({fan}, []",
        f"mitsubishi_matter::MitsubishiMatter(hp, mt_ac, {thermostat}, {fan})",
        "App.setup()",
    ]
    positions = [main.index(text) for text in expected]
    assert positions == sorted(positions), "Unexpected Matter registration order"
    assert main.count(f"mt_ac->register_endpoint({fan},") == 2
    sdkconfig = (build / "sdkconfig.mitsubishi-ac").read_text().splitlines()
    assert "CONFIG_SUPPORT_FAN_CONTROL_CLUSTER=y" in sdkconfig


def verify(work, compile_firmware):
    shutil.copytree(ROOT / "components", work / "components")
    directory = work / "examples"
    directory.mkdir()
    # Do not let an existing ESPHome build path point these tests at a real node.
    os.environ["ESPHOME_BUILD_PATH"] = str(directory / "build")
    os.environ["ESPHOME_DATA_DIR"] = str(work / ".esphome")
    key = base64.b64encode(secrets.token_bytes(32)).decode()
    (directory / "secrets.yaml").write_text(
        f'mitsubishi_ac__encryption_key: "{key}"\n'
        f'mitsubishi_ac__ota_password: "{secrets.token_hex(16)}"\n'
        'thread_tlv: "0000"\n'
    )
    source = EXAMPLE.read_text()
    path = directory / EXAMPLE.name
    path.write_text(source)
    run_config(path)

    invalid = directory / "invalid.yaml"
    cases = [
        ("fan_speeds: 3", "fan_speeds: 4", "fan_speeds: 3"),
        ("matter_id: mt_ac", "matter_id: mt_ac\n  fan_endpoint: 1", "must be distinct"),
        ("    2:", "    8:", "Declare fan on Matter endpoint 2"),
        ("    1:", "    7:", "Endpoint 1 requires thermostat"),
        ("heating, cooling, auto_mode", "heating, cooling", "Endpoint 1 requires thermostat"),
        ("climate_id: hp", "climate_id: missing_hp", "missing_hp"),
        ("matter_id: mt_ac", "matter_id: missing_mt", "missing_mt"),
        ("climate_id: hp", "climate_id: mt_ac", "Climate"),
        ("matter_id: mt_ac", "matter_id: hp", "MatterComponent"),
    ]
    for old, new, error in cases:
        assert source.count(old) == 1
        invalid.write_text(source.replace(old, new))
        run_config(invalid, error)

    custom = directory / "custom.yaml"
    custom.write_text(
        source.replace("    1:", "    7:").replace("    2:", "    8:")
        + "  thermostat_endpoint: 7\n  fan_endpoint: 8\n"
    )
    check_generated(custom, 7, 8)
    check_generated(path, 1, 2, compile_firmware)
    print(f"Two endpoint configurations and {len(cases)} negative cases passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compile", action="store_true", help="Also build ESP32-C6 firmware")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(tmp), args.compile)
