"""DualMic 1.3 release builder. Windows host, Zig 0.14.1, Python 3.12.
Supply an unpacked Mbed TLS 3.6.8 using MBEDTLS_DIR. Never package an installation folder.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import os
import re
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)
OUT, OBJ, SRC = ROOT/"dist", ROOT/".build", ROOT/"core"
ZIG = os.environ.get("ZIG", "zig")
TLS = Path(os.environ.get("MBEDTLS_DIR", "../mbedtls-3.6.8")).resolve()
WIN, MAC = "1.3.2", "1.3.1"
TARGET = {"win":"x86_64-windows-gnu", "mac":"aarch64-macos.12.0"}

def run(*args, cwd=ROOT):
    if args[0] == "cc":
        # Keep machine-specific build paths out of __FILE__ diagnostic strings.
        args = ("cc", f"-ffile-prefix-map={TLS}=mbedtls", f"-ffile-prefix-map={ROOT}=DualMic", *args[1:])
    subprocess.run([ZIG, *args], check=True, cwd=cwd)

def library(system):
    folder = OBJ/system
    folder.mkdir(parents=True, exist_ok=True)
    def cc(p):
        obj = folder/(p.stem+".o")
        run("cc","-target",TARGET[system],"-Oz","-std=c11","-g0","-ffunction-sections",
            "-fdata-sections","-I"+str(TLS/"include"),"-I"+str(TLS/"library"),"-c",p,"-o",obj)
        return obj
    sources = sorted((TLS/"library").glob("*.c"))
    if not sources:
        raise SystemExit("Set MBEDTLS_DIR to the unpacked Mbed TLS 3.6.8 directory")
    with ThreadPoolExecutor(6) as pool:
        objects = list(pool.map(cc,sources))
    archive = OBJ/(system+".a")
    if archive.exists():
        archive.unlink()
    run("ar","rcs",archive,*objects)

def compile_apps():
    for system in TARGET:
        library(system)
    run("rc","dualmic.rc",OBJ/"dualmic.res",cwd=SRC)
    flags = ["-Oz","-g0","-s","-std=c11","-I"+str(TLS/"include")]
    libs = [OBJ/"win.a","-lws2_32","-lbcrypt","-ladvapi32"]
    run("cc",*flags,SRC/"sender.c",OBJ/"dualmic.res",*libs,"-lwinmm","-liphlpapi",
        "-luser32","-lshell32","-lole32","-luuid","-Wl,--subsystem,windows","-o",OUT/"ShuangMai132.exe")
    run("cc",*flags,SRC/"pair.c",*libs,"-o",OUT/"pair.exe")
    run("cc","-target",TARGET["mac"],*flags,SRC/"receiver.c",OBJ/"mac.a","-o",OUT/"ShuangMai13")

def package():
    sums = []
    common = {name:ROOT/name for name in ("LICENSE","README.md","AGENTS.md")}
    common["MbedTLS-LICENSE.txt"] = SRC/"MbedTLS-LICENSE.txt"
    for file in ("BUILD.md","EN.md","INSTALL.md"):
        common["docs/"+file]=ROOT/"docs"/file
    for version,platform,items in [
      (WIN,"Windows-x64",{
        "ShuangMai13.exe":OUT/"ShuangMai132.exe","pair.exe":OUT/"pair.exe",
        "install.cmd":ROOT/"setup/install.cmd","upgrade.cmd":ROOT/"upgrade/Windows.cmd",
        "rollback.cmd":ROOT/"upgrade/Windows.cmd"}),
      (MAC,"Mac-arm64",{
        "ShuangMai13":OUT/"ShuangMai13","install.command":ROOT/"setup/install.command",
        "stop.command":ROOT/"setup/stop.command","upgrade.command":ROOT/"upgrade/Mac.command",
        "rollback.command":ROOT/"upgrade/Mac.command","status.command":ROOT/"upgrade/状态.command",
        "probe.command":ROOT/"upgrade/检测输入.command"})]:
        folder = f"DualMic-{version}-{platform}"
        target = OUT/(folder+".zip")
        with zipfile.ZipFile(target, "w") as z:
            for name, file in sorted({**common, **items}.items()):
                buf = file.read_bytes()
                if name.endswith((".md",".txt",".cmd",".command")) or name=="LICENSE":
                    buf=buf.replace(b"\r\n",b"\n")
                    if name.endswith(".cmd"):
                        buf=buf.replace(b"\n",b"\r\n")
                if re.search(rb"-----BEGIN (?:EC |RSA |ENCRYPTED )?PRIVATE KEY-----\s+[A-Za-z0-9+/=]{32,}",buf):
                    raise ValueError("Unexpected key in "+name)
                info=zipfile.ZipInfo(folder+"/"+name,(2026,12,24,0,0,0))
                info.create_system=3
                info.external_attr=(0o100755 if name=="ShuangMai13" or name.endswith(".command") else 0o100644)<<16
                z.writestr(info,buf,compress_type=zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(target) as z:
            if z.testzip() or sum(i.file_size for i in z.infolist())>=2_000_000:
                raise ValueError("Archive check failed")
        sums.append(hashlib.sha256(target.read_bytes()).hexdigest()+"  "+target.name)
    (OUT/"SHA256SUMS.txt").write_bytes(("\n".join(sums)+"\n").encode("ascii"))
    print(*sums,sep="\n")

if __name__=="__main__":
    OUT.mkdir(exist_ok=True)
    if "--package-only" not in sys.argv:
        compile_apps()
    package()
