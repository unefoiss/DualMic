"""Build clean, unpaired DualMic 1.2 release archives on Windows."""
import hashlib
import os
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parent
DIST = ROOT / "dist"
VER = "1.2.0"

def build():
    os.chdir(ROOT)
    DIST.mkdir(exist_ok=True)
    env = dict(os.environ, CGO_ENABLED="0")
    def go(system, arch, output, source, gui=False):
        flags = "-s -w" + (" -H=windowsgui" if gui else "")
        subprocess.run(["go", "build", "-buildvcs=false", "-trimpath",
                        "-ldflags="+flags, "-o", "dist/"+output, source],
                       env=dict(env, GOOS=system, GOARCH=arch), check=True)
    go("windows", "amd64", "ShuangMai12.exe", ".", True)
    go("windows", "amd64", "pair.exe", "./pair")
    go("darwin", "arm64", "ShuangMai12", ".")
    subprocess.run(["zig", "cc", "-target", "aarch64-macos.12.0", "-std=c11",
                    "-dynamiclib", "-O2", "-g0", "-s", "-Wall", "-Werror",
                    "-Wl,-install_name,@loader_path/audio12.dylib", "-o",
                    "dist/audio12.dylib", "native/audio.c"], check=True)
    common = {name:ROOT/name for name in ("LICENSE","README.md","AGENTS.md")}
    for folder in ("docs","licenses"):
        for path in (ROOT/folder).glob("*.md" if folder=="docs" else "*.txt"):
            common[path.relative_to(ROOT).as_posix()] = path
    sums = []
    for osname, files in [
        ("Windows-x64", {"ShuangMai12.exe":DIST/"ShuangMai12.exe",
          "pair.exe":DIST/"pair.exe","install.cmd":ROOT/"setup/install.cmd",
          "legacy-update.cmd":ROOT/"upgrade/Windows.cmd","回退旧版.cmd":ROOT/"upgrade/Windows.cmd"}),
        ("Mac-arm64", {"ShuangMai12":DIST/"ShuangMai12", "audio12.dylib":DIST/"audio12.dylib",
          "install.command":ROOT/"setup/install.command","stop.command":ROOT/"setup/stop.command",
          "status.command":ROOT/"upgrade/状态.command","legacy-update.command":ROOT/"upgrade/Mac.command",
          "回退旧版.command":ROOT/"upgrade/Mac.command"})]:
        folder = "DualMic-"+VER+"-"+osname
        target = DIST/(folder+".zip")
        with zipfile.ZipFile(target,"w") as z:
            for name,path in sorted({**common, **files}.items()):
                buf = path.read_bytes()
                if name.endswith(".cmd"):
                    buf = buf.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
                if name.endswith(".command"):
                    buf = buf.replace(b"\r\n", b"\n")
                assert b"-----BEGIN " + b"PRIVATE KEY-----" not in buf
                info = zipfile.ZipInfo(folder+"/"+name, (2026,12,23,0,0,0))
                info.create_system = 3
                run = name.endswith((".command",".dylib")) or name=="ShuangMai12"
                info.external_attr = (0o100755 if run else 0o100644) << 16
                z.writestr(info,buf,compress_type=zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(target) as z:
            assert z.testzip() is None
        sums.append(hashlib.sha256(target.read_bytes()).hexdigest()+"  "+target.name)
    (DIST/"SHA256SUMS.txt").write_bytes(("\n".join(sums)+"\n").encode("ascii"))
    print(*sums, sep="\n")

if __name__ == "__main__":
    build()
