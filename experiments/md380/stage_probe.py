#!/usr/bin/env python3
"""Stage the MD-380 PC3 diagnostic in a disposable RadioFoundry checkout.
No flashing, stock codec extraction, or RF operations are performed.
"""
import argparse
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent

def replace_once(src, before, after):
    if src.count(before) != 1:
        raise ValueError(f"Expected exactly one anchor: {before!r}")
    return src.replace(before, after, 1)

def stage(root, check=False):
    board = root / "boards/md380"
    source = board / "pc3_probe.c"
    if source.exists():
        raise ValueError("Probe already staged; use a fresh disposable checkout")
    changes = {
        board / "md380.h": (
            '#include "spi_flash/spi_flash.h"\n',
            '#include "spi_flash/spi_flash.h"\n'
            '#ifdef MD380_PC3_PROBE\n'
            'void md380_pc3_probe_init(void);\n'
            'bool md380_pc3_probe_stats(uint32_t out[4]);\n'
            '#endif\n'),
        board / "board.c": (
            '\tmd380_power.init();\n',
            '\tmd380_power.init();\n'
            '#ifdef MD380_PC3_PROBE\n\tmd380_pc3_probe_init();\n#endif\n'),
        board / "diag_md380.c": (
            '\tout_t o = { buf, buf + len - 1 };\n',
            '\tout_t o = { buf, buf + len - 1 };\n'
            '#ifdef MD380_PC3_PROBE\n'
            '\tif (i < 2) {\n'
            '\t\tuint32_t v[4];\n'
            '\t\tif (!md380_pc3_probe_stats(v)) {\n'
            '\t\t\tput(&o, "PC3 not ready");\n'
            '\t\t} else if (i == 0) {\n'
            '\t\t\tput(&o, "PC3 dc "); put_u(&o, v[0]);\n'
            '\t\t\tput(&o, " pp "); put_u(&o, v[1]);\n'
            '\t\t} else {\n'
            '\t\t\tput(&o, "PC3 var "); put_u(&o, v[2]);\n'
            '\t\t\tput(&o, " clip "); put_u(&o, v[3]);\n'
            '\t\t}\n'
            "\t\t*o.p = '\\0';\n"
            '\t\treturn true;\n'
            '\t}\n\ti -= 2;\n#endif\n'),
    }
    # Validate every anchor before writing anything.
    pending = {p: replace_once(p.read_text(), *pair)
               for p, pair in changes.items()}
    pending[source] = (HERE / "pc3_probe.c").read_text()
    if not check:
        for p, data in pending.items():
            p.write_text(data)
    return sorted(str(p.relative_to(root)) for p in pending)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("radiofoundry", type=Path)
    p.add_argument("--check", action="store_true")
    p.add_argument("--build", action="store_true",
                   help="Build baseline and opt-in diagnostic; never flash")
    a = p.parse_args()
    if a.check and a.build:
        p.error("--check and --build are mutually exclusive")
    root = a.radiofoundry.resolve()
    base = ["make", "BOARD=md380", "BAND=uhf",
            "CONFIG_P25=n", "CONFIG_NXDN=n", "CONFIG_P25_TRUNK=n",
            "CONFIG_NET_APRSIS=n", "CONFIG_NET_KISS=n",
            "CONFIG_NET_USRP=n", "CONFIG_SNMP=n",
            "CONFIG_NET_WEBCTL=n", "CONFIG_NET_HTTP_GZIP=n",
            "CONFIG_DIAG=y"]
    if a.build:
        # Never run against a dirty checkout; it might be somebody's working tree.
        if subprocess.check_output(["git", "status", "--porcelain"], cwd=root, text=True).strip():
            p.error("--build requires a clean disposable RadioFoundry checkout")
        stage(root, check=True)
        subprocess.run(base + ["-j2"], cwd=root, check=True)
        subprocess.run(base + ["size"], cwd=root, check=True)
    for path in stage(root, check=a.check):
        print(("Checked " if a.check else "Staged ") + path)
    if a.build:
        probe = base + ["MD380_DEFS=-DMD380_PC3_PROBE"]
        subprocess.run(probe + ["-j2"], cwd=root, check=True)
        subprocess.run(probe + ["size"], cwd=root, check=True)

if __name__ == "__main__":
    main()
