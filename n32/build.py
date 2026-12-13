"""Build Research Unix V6 for the stock N32 from its staged release RK05."""

import argparse
import base64
import hashlib
from html import escape
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory


HERE = Path(__file__).resolve().parent
RK05_SHA256 = "d93c291a8276f78447b90edd323dbea832b999064dc5afcb52ce418827409e7d"
FC32_SHA256 = "b5773357cf0fd1c7fb25ba029d2bec8b3f49bc5a8c4115170276ed6943b41671"


def read_disk(args):
    if args.disk:
        return args.disk.read_bytes()
    image = args.release.read_bytes()
    if hashlib.sha256(image).hexdigest() != FC32_SHA256:
        raise ValueError("expected the published v0.1.1 FS32-Unix-V6.fc32")
    header = struct.Struct("<4s5I")
    _, _, firmware, _, _, count = header.unpack_from(image)
    position = header.size + firmware
    for _ in range(count):
        name_size, file_size = struct.unpack_from("<HI", image, position)
        position += 6
        name = image[position:position + name_size]
        position += name_size
        if name == b"rk0.img":
            return image[position:position + file_size]
        position += file_size
    raise ValueError("the release cartridge does not contain rk0.img")


def build(args):
    machine = args.station.resolve() / "machine"
    sys.path.insert(0, str(machine))
    from build_n32 import pack_cartridge
    from build_portable import build as build_portable

    zig = Path(args.zig).resolve() if Path(args.zig).is_file() else args.zig
    if subprocess.check_output([zig, "version"], text=True).strip() != "0.13.0":
        raise ValueError("N32 requires Zig 0.13.0")
    rk05 = read_disk(args)
    if hashlib.sha256(rk05).hexdigest() != RK05_SHA256:
        raise ValueError("expected the published v0.1.1 RK05 image with the installed tools")
    sdk = machine / "n32"
    flags = [
        "-target", "mipsel-freestanding-none", "-mcpu=mips1+soft_float+noabicalls",
        "-mabi=32", "-msoft-float", "-mno-abicalls", "-G0", "-fno-pic", "-fno-pie",
        "-ffreestanding", "-fno-stack-protector", "-mno-check-zero-division",
        "-fno-jump-tables", "-mllvm", "-disable-mips-delay-filler", "-O2", "-Wall", "-Wextra",
        "-I", sdk, "-I", HERE,
    ]
    if args.trace:
        flags.append("-DN32_TRACE_TTY")
    with TemporaryDirectory(prefix="n32-unix-v6-") as temporary:
        scratch = Path(temporary)
        (scratch / "rk0.img").write_bytes(rk05)
        (scratch / "notices.txt").write_text(notices(), encoding="utf-8")
        (scratch / "Caldera-license.pdf").write_bytes(
            (HERE.parent / "reference/Caldera-license.pdf").read_bytes()
        )
        objects = []
        sources = [sdk / "crt0.S"] + [HERE / name for name in (
            "pdp11.c", "platform.c", "console.c", "terminal.c", "assets.S", "trap.S")]
        for source in sources:
            obj = scratch / source.with_suffix(".o").name
            subprocess.run([zig, "cc", *flags, "-c", source, "-o", obj], cwd=scratch, check=True)
            objects.append(obj)
        elf = scratch / "unix-v6.elf"
        subprocess.run([zig, "ld.lld", "-m", "elf32ltsmip", "-T", sdk / "cartridge.ld",
                        *objects, "-o", elf], cwd=scratch, check=True)
        image, instructions = pack_cartridge(elf.read_bytes())
    args.out.parent.mkdir(parents=True, exist_ok=True)
    cart = args.out.with_suffix(".n32")
    cart.write_bytes(image)
    if not args.trace:
        player = args.out.with_suffix(".html")
        build_portable(player, image)
        add_notices(player)
    print(f"{cart}: {len(image):,} bytes, {instructions:,} MIPS I instruction words")


def notices():
    root = HERE.parent
    files = ("NOTICE.md", "reference/LICENSE", "tools/LICENSE")
    return "\n\n".join((root / name).read_text(encoding="utf-8") for name in files)


def add_notices(player):
    page = player.read_text(encoding="utf-8")
    pdf = HERE.parent / "reference/Caldera-license.pdf"
    caldera = base64.b64encode(pdf.read_bytes()).decode("ascii")
    content = '<section hidden id="unix-licenses"><h1>Research Unix V6 licenses</h1><pre>'
    content += escape(notices()) + '</pre>'
    content += '<a download="Caldera-license.pdf" href="data:application/pdf;base64,'
    content += caldera + '">Caldera license PDF</a></section>'
    content += """<script>
if (location.hash === '#licenses') {
  const notices = document.querySelector('#unix-licenses');
  notices.hidden = false;
  notices.querySelector('pre').style.whiteSpace = 'pre-wrap';
  document.querySelector('#station').hidden = true;
}
</script>"""
    player.write_text(page.replace("</body>", content + "</body>", 1), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--disk", type=Path, help="rk0.img from the v0.1.1 FC32 release")
    source.add_argument("--release", type=Path, help="published v0.1.1 FS32-Unix-V6.fc32")
    parser.add_argument("--station", type=Path, default=HERE.parents[1] / "field-station-32")
    parser.add_argument("--zig", default=os.environ.get("ZIG", "zig"))
    parser.add_argument("--out", type=Path)
    parser.add_argument("--trace", action="store_true", help="emit a test cartridge with debug TTY output")
    args = parser.parse_args()
    if args.out is None:
        args.out = HERE / ("local/FS32-Unix-V6-trace" if args.trace else "local/FS32-Unix-V6")
    try:
        build(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"N32 Unix V6 build failed: {error}\n")


if __name__ == "__main__":
    main()
