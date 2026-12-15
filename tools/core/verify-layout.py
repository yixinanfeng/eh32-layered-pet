"""Offline ESP-IDF v5.4.5 check. No serial port, no flash, no source writes."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

if len(sys.argv) not in (2, 5):
    raise SystemExit("usage: python verify-layout.py <eh32_16m.csv> [bench-dir hermes-dir core-dir]")
csv = Path(sys.argv[1]).read_text()
tools = Path(os.environ["IDF_PATH"]) / "components" / "partition_table"
sys.path.insert(0, str(tools))
from gen_esp32part import PartitionTable

def require(ok, why):
    if not ok:
        raise SystemExit("FAIL: " + why)

def run(tool, *args, reject=None):
    rc = subprocess.run([sys.executable, "-B", tools / tool, *args],
                        capture_output=True, text=True)
    if reject is None:
        require(rc.returncode == 0, rc.stderr + rc.stdout)
        return rc.stdout.strip()
    problem = (rc.stderr + rc.stdout).strip().splitlines()[-1]
    require(rc.returncode != 0 and reject in problem.lower(), "negative test: " + problem)
    print("REJECT (expected):", problem)

def generate(path, bin_path, cap="16MB", reject=None):
    return run("gen_esp32part.py", "--offset", "0x8000", "--flash-size",
               cap, path, bin_path, reject=reject)

expected = [
    ("nvs",      1, 2,     0x009000, 0x006000),
    ("phy_init", 1, 1,     0x00f000, 0x001000),
    ("otadata",  1, 0,     0x010000, 0x002000),
    ("ota_0",    0, 0x10,  0x020000, 0x400000),
    ("ota_1",    0, 0x11,  0x420000, 0x400000),
    ("assets",   0x40, 0,  0x820000, 0x700000),
    ("coredump", 1, 3,     0xf20000, 0x040000),
]
with tempfile.TemporaryDirectory() as td:
    p = Path(td)
    b = p / "table.bin"
    generate(sys.argv[1], b)
    parsed = p / "decoded.csv"
    generate(b, parsed)
    generate(parsed, p / "regenerated.bin")
    table = b.read_bytes()
    require(table == (p / "regenerated.bin").read_bytes(), "binary roundtrip")
    print(parsed.read_text().rstrip())
    parts = PartitionTable.from_binary(table)
    fields = [(x.name, x.type, x.subtype, x.offset, x.size) for x in parts]
    require(fields == expected, "partition fields")
    end = 0x9000
    for name, kind, subtype, start, size in fields:
        require(start >= end and size > 0 and not size % 4096, name + " overlap or size")
        require(start % (65536 if kind == 0 else 4096) == 0, name + " alignment")
        if start != end:
            print(f"Gap: 0x{end:x}..0x{start:x} exclusive, {(start-end)//1024} KiB")
        end = start + size
    require(end == 0xf60000 and 16*1024**2 - end == 640*1024, "flash bounds")
    print("PASS: roundtrip, partition fields, alignment, no overlap, 640 KiB tail")
    print("partition-table.bin SHA-256:", hashlib.sha256(table).hexdigest())
    boot = run("parttool.py", "-q", "--partition-table-file", b, "get_partition_info",
               "--partition-boot-default", "--info", "offset", "size")
    require(boot.split() == ["0x20000", "0x400000"], "boot-default")
    print("parttool default offset/size:", boot)
    bad = p / "bad.csv"
    bad.write_text(csv.replace("0x020000,", "0x01f000,"))
    generate(bad, p / "bad.bin", reject="align")
    bad.write_text(csv.replace("0x420000,", "0x410000,"))
    generate(bad, p / "bad.bin", reject="overlap")
    generate(sys.argv[1], p / "bad.bin", "8MB", reject="flash")
    for mode, folder in zip(["bench", "hermes", "core"], sys.argv[2:]):
        root = Path(folder)
        cfg = json.loads((root / "config" / "sdkconfig.json").read_text())
        require(bool(cfg.get("EH32_HERMES")) == (mode!="bench") and
                bool(cfg.get("EH32_CORE")) == (mode=="core"), mode + " features")
        require(cfg["IDF_TARGET"] == "esp32s3" and cfg["PARTITION_TABLE_CUSTOM"] and
                cfg["ESPTOOLPY_FLASHSIZE_16MB"] and cfg["PARTITION_TABLE_MD5"] and
                cfg["ESP_COREDUMP_ENABLE_TO_NONE"] and not cfg.get("BOOTLOADER_APP_ROLLBACK_ENABLE")
                and not cfg.get("BOOTLOADER_APP_ANTI_ROLLBACK"), mode + " config")
        flash = json.loads((root / "flasher_args.json").read_text())["flash_files"]
        require(flash == {"0x0":"bootloader/bootloader.bin", "0x8000":"partition_table/partition-table.bin",
                          "0x10000":"ota_data_initial.bin", "0x20000":"eh32_layers.bin"}, mode + " flash_files")
        require((root / flash["0x8000"]).read_bytes() == table, mode + " table differs")
        require((root / flash["0x10000"]).read_bytes() == b"\xff"*8192, mode + " otadata")
        require(0 < (root / flash["0x0"]).stat().st_size <= 0x8000, mode + " bootloader")
        image_size = (root / flash["0x20000"]).stat().st_size
        require(0 < image_size <= 0x400000, mode + " app size")
        print(f"PASS {mode}: config, bootloader, table, 8192 B FF otadata, flash_files; "
              f"app={image_size} B; margin={0x400000-image_size} B")
print("Offline only. No device boot or OTA/rollback tested.")
