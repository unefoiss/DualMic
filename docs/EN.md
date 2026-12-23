# DualMic · One microphone, two computers

[简体中文](../README.md) · [Download v1.2.0](https://github.com/unefoiss/DualMic/releases/tag/v1.2.0) · [Install with an agent](#install-with-an-agent) · [Troubleshooting](#troubleshooting)

Plug a microphone into your Windows PC. Keep using it in Windows while your Mac receives the same audio over the local network. Start dictation in either app, or both at once. DualMic runs in the background and reconnects automatically.

**Privacy:** Once paired and connected, the sender streams continuously, even when neither app is listening. DualMic does not save recordings. Your apps may process or store audio separately. To stop transmission, use hardware mute or quit the Windows sender.

## What you need

- Windows 11 x64 with a microphone, plus an Apple silicon Mac. Audio travels from Windows to Mac only. Keep both machines awake and signed in.
- A shared IPv4 LAN. Ethernet, Wi-Fi and a computer hotspot all work when peers can reach each other.
- [BlackHole 2ch](https://existential.audio/blackhole/) on the Mac. This independent driver is installed separately. The packaged apps do not require Python, Go or a compiler.
- [Windows ZIP](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/DualMic-1.2.0-Windows-x64.zip), [Mac ZIP](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/DualMic-1.2.0-Mac-arm64.zip) and [checksums](https://github.com/unefoiss/DualMic/releases/download/v1.2.0/SHA256SUMS.txt). Download the release assets for installation. The automatic source archives are intended for developers.

The Windows build has no commercial publisher signature. The Mac binaries are ad hoc signed and have not been notarized by Apple. Keep security protections enabled. Stop if the source or checksum does not match. The app menus and status messages are currently in Chinese.

For compatibility, internal process names and data folders still use the original identifier `ShuangMai`.

## Manual installation

### 1. Windows sender

1. In PowerShell run `Get-FileHash .\DualMic-1.2.0-Windows-x64.zip -Algorithm SHA256` from your download directory. Compare the result with the matching line in SHA256SUMS.txt.
2. Connect a USB microphone or its wireless receiver. Check **Settings → System → Sound → Input**. Verify that the meter moves when you speak. Allow desktop microphone access and choose the same device in your Windows app.
3. Extract the entire Windows ZIP and double-click **install.cmd**. This creates a per-user installation under `%LOCALAPPDATA%\ShuangMai`, generates a new certificate pair locally and starts the tray app at sign-in. It stops if an existing installation or startup entry is detected.
4. Transfer only the generated **Mac-Pair** folder to your own Mac using trusted private storage. The three files are me.crt, me.key and peer.crt. The similarly named files one level up belong to Windows. Never share either set in a chat, repository or issue.
5. Look for the waveform icon in the notification area, including hidden icons. Blue means waiting. Green means streaming. With multiple devices attached the sender prefers USB microphones by name. Confirm the selected device in the tray.

### 2. Mac receiver

1. Run `shasum -a 256 DualMic-1.2.0-Mac-arm64.zip` and compare with the matching checksum. Install the official **BlackHole 2ch** driver if missing. Review the license and restart if prompted. Other channel counts do not substitute for 2ch.
2. Extract the entire Mac ZIP with Finder. Place **Mac-Pair** directly alongside **install.command**, ShuangMai12 and audio12.dylib. Double-click **install.command**.
3. The installer checks the pairing files and runs a short silent audio callback test. It installs to `~/Library/Application Support/ShuangMai` and creates a LaunchAgent for the current user. Respond to macOS local network or incoming connection prompts as appropriate.
4. In **System Settings → Sound → Input** select **BlackHole 2ch**. Leave the output on headphones or speakers. Allow your dictation app microphone access and select BlackHole 2ch or the system default in that app.
5. Double-click **status.command**. Speak for 30 seconds, pause for 10, then speak again. Verify the actual Mac input meter and try dictating the same sentence in both apps. Closing the status window leaves the receiver running.

## Install with an agent

Send the following prompt to a local agent on **Windows first**, then one on the **Mac**. They should run only the section for the current machine. Pairing still requires a trusted file transfer, and driver licenses or OS permissions may require your input.

> Deploy DualMic v1.2.0 on this machine using https://github.com/unefoiss/DualMic/blob/v1.2.0/AGENTS.md. Follow the platform-specific command block. Check for existing installs and validate the release checksum before running anything. Preserve existing credentials and speaker settings. Explain how to disable autostart. Never expose any credentials or change firewall or proxy settings. Ask me to transfer Mac-Pair privately if necessary, and let me handle driver licenses and system permissions. Report connection status, frame size and what still needs a real microphone test.

The [deployment runbook](../AGENTS.md) includes copyable PowerShell and shell blocks. The Windows installer accepts `install.cmd --agent` for unattended setup. On Mac, place Mac-Pair beside the installer and run `./install.command`. A paired sender does not need a second pairing run.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No connection | Verify peer access, including guest Wi-Fi isolation. Discovery uses UDP 46753. Audio uses TCP 46753. No public port forwarding is needed. |
| Discovery blocked | On Mac, find the active network's IPv4 address. Right-click the Windows tray icon, select 手动填写 Mac IP and save that address. 恢复自动发现 clears it. |
| Connected but silent | Check the physical mic, app permissions, and BlackHole **input**. A network receipt cannot verify audio output. Compare the received peak and playback callback peak in status.command. |
| Late or broken speech | Check 查看发送节奏 in Windows and status.command on Mac for increasing dropped frames or silence insertion. Try wired Ethernet. Frame size and network round trip are not end-to-end latency. |
| 20 ms instead of 10 ms | Legacy receivers without protocol negotiation use 20 ms frames. Check which version is running on each machine. |

## Stop, upgrade or roll back

**Fresh install:** In Windows, uncheck 登录时自动启动 and click 退出双麦. On Mac, run **stop.command** and restore your previous input. Both retain credentials. To restart Windows, open ShuangMai12.exe again and re-enable autostart. To reactivate Mac, use the two commands in the [restart section](INSTALL.md#停用卸载和升级). After stopping, you may remove the app directories if your credentials have been backed up securely. Keep BlackHole if other apps need it.

**Existing 1.0 or 1.1 deployments:** Legacy tools expect Windows at `D:\Programs\ShuangMai` and a single identifiable Mac LaunchAgent under the original per-user layout. Start **legacy-update.command** on Mac, verify audio from the old sender, then run **legacy-update.cmd** on Windows. To roll back, run **回退旧版.cmd** on Windows, then **回退旧版.command** on Mac. Keep a working installation if the path or startup job cannot be identified.

## Build and licensing

From a clean checkout on Windows x64 with Go 1.27.5, Zig 0.14.1 and Python 3.12 on PATH, run `go mod verify` and `python build.py`. Release archives and checksums are written to dist. See [build and tests](BUILD.md) for isolated test pairing, optional audio loopback tests and C buffer simulation.

Original DualMic code is available under the [MIT License](../LICENSE). [SonoBus](https://github.com/sonosaurus/sonobus) inspired the network audio use case. DualMic implements its own transport and playback and cannot join SonoBus sessions. [BlackHole](https://github.com/ExistentialAudio/BlackHole) is a separate driver. See [third-party notices](../licenses/).
