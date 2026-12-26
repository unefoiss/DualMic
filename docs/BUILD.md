# DualMic 1.3 · 构建与测试 / Build and test

发布组合为 Windows 1.3.2 和 Mac 1.3.1。源码入口在 [core/](../core/)。仓库根目录的 Go 源文件、native 和 pair 是旧版 1.2 的参考实现，不参与本版构建。Do not use the legacy Go entry point for this release.

## 环境 / Toolchain

Windows x64 + [Zig 0.14.1](https://ziglang.org/download/) + Python 3.12. Neither Zig nor Python is required on the computers running the release. Use the [Mbed TLS 3.6.8 source archive](https://codeload.github.com/Mbed-TLS/mbedtls/tar.gz/refs/tags/mbedtls-3.6.8) under Apache 2.0. Extract outside this repository.

从项目根目录的 PowerShell 运行。使用新的依赖目录，勿覆盖已有内容。

```powershell
$ErrorActionPreference='Stop'
$stage = Join-Path $env:TEMP ('DualMic-build-'+[guid]::NewGuid())
New-Item -ItemType Directory $stage | Out-Null
$src = Join-Path $stage 'mbedtls.tar.gz'
Invoke-WebRequest -UseBasicParsing 'https://codeload.github.com/Mbed-TLS/mbedtls/tar.gz/refs/tags/mbedtls-3.6.8' -OutFile $src
if ((Get-FileHash $src).Hash -ne '245C192DB137C25224B02F72C06F77144D1F2F29823648A022E20FC159B45260') { throw 'Unexpected archive' }
tar.exe -xzf $src -C $stage --strip-components=1
$env:MBEDTLS_DIR=$stage
python build.py
```

Outputs appear under dist. Packages include the application, setup scripts, guides and license notices. Windows also includes a one-time pairing tool. The builder explicitly selects files and excludes live credentials. Only use --package-only when dist already contains trusted, verified release binaries.

## 实现 / Architecture

- Windows uses WinMM at 48 kHz, mono 16-bit PCM. Each frame carries 480 samples. The static microphone icon is embedded using dualmic.rc. Mac-only gain defaults to +9 dB, with a soft knee to limit overload.
- Mac uses CoreAudio process input scopes on macOS 14.2+. The receiver checks both active input and BlackHole 2ch membership, excluding itself. The first reader starts a session. The last reader stops it. Idle traffic carries control data only.
- TLS 1.3 uses mutual certificates and peer matching. Each new session gets a distinct ID to discard late packets. TCP/UDP 46753 serve transport and discovery. An absent control signal expires after about 900 ms. Windows 1.3.2 retries temporary write stalls. The Mac binary continues using its 1.3 transport header.
- Mac output uses four 5 ms audio buffers, an adaptive ring buffer, silence on underflow and old-sample discard above 100 ms. The sender and receiver do not pre-record. First-frame, network receipt and audible latency are different measurements.

## 状态检查 / Status

The status layer uses Core Audio for read-only session enumeration on the WinMM endpoint. The capture handle and successful frame writes are separate signals. The Windows local row only describes visible activity on that endpoint. The observer does not record audio or send usage information over the network. A stale observation is reported as unknown. Build from this source tree in isolation. Release only the files selected by the builder.

## 测试 / Tests

```powershell
zig cc -std=c11 -O1 core/test_activity.c -o .build/activity.exe
.build/activity.exe
zig cc -std=c11 -O2 core/test.c -o .build/ring.exe
zig cc -std=c11 -O2 core/test_demand.c -o .build/demand.exe
zig cc -std=c11 -Oz "-I$env:MBEDTLS_DIR/include" core/loop_test.c .build/win.a -lws2_32 -lbcrypt -ladvapi32 -o .build/loop.exe
.build/ring.exe
.build/demand.exe
```

在独立临时目录执行 dist/pair.exe 生成一次性测试配对。在 Mac-Pair 内执行 loop.exe server，随后在其上级目录运行 loop.exe。程序路径请用绝对路径。不要在真实安装目录测试。

Use disposable credentials only. Run the server in the generated Mac-Pair directory and the client in its parent. The loopback fixture simulates the microphone, application state and playback. It covers 31 sessions including multiple readers and idle release. Confirm device detection on a real Mac using probe.command. Test dictation on both machines before claiming hardware compatibility.
