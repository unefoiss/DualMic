# DualMic · Windows 1.3.2 + Mac 1.3.1

[简体中文](INSTALL.md) · [Release](https://github.com/unefoiss/DualMic/releases/tag/v1.3.2) · [Agent runbook](../AGENTS.md) · [Build](BUILD.md)

Share one Windows microphone with an Apple silicon Mac. Windows apps use the physical input directly. When a Mac app opens BlackHole 2ch for input, the receiver requests audio from Windows. When the last reader closes, DualMic stops sending. A Windows app can keep the physical microphone in use. The control connection remains available. No pre-recording or saved audio files.

**An app can keep its input open while muted.** Close the Sound input meter, meeting apps and recording browser tabs when testing idle mode. Hardware mute or quitting the sender is the safest way to ensure silence. A sleeping PC cannot supply audio.

## Choose the right path

| Current setup | Action |
| --- | --- |
| First installation | Install Windows first, transfer Mac-Pair privately, then install the Mac receiver. |
| Both ends on 1.2 | Run upgrade.command on Mac, then upgrade.cmd on Windows. The connection pauses between upgrades. |
| Mac 1.3 and Windows 1.3 or 1.3.1 | Run only upgrade.cmd on Windows. Keep the existing Mac app. Run `status.command` from the new Mac ZIP to see corrected idle wording without reinstalling. |
| Mac 1.3 and Windows 1.3.2 | No update needed. Check the input meter and your dictation app. |

The release tag is v1.3.2. The Windows sender and Mac receiver have different version numbers by design. Neither can exchange audio with a 1.2 peer. The native apps require no Python or compiler. The tray and status text are in Chinese.

## Reading the Windows tray

Hover or right-click for device use, local activity on the selected endpoint and Mac transmission. An idle Mac connection says nothing about local use. The observer checks active Windows audio sessions, excludes DualMic itself, and reports uncertainty when it cannot determine ownership. Some drivers may hide sessions. The status refers to sending, not confirmed Mac playback.

## Manual installation

Download [Windows x64](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/DualMic-1.3.2-Windows-x64.zip), [Mac arm64](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/DualMic-1.3.1-Mac-arm64.zip) and [SHA256SUMS.txt](https://github.com/unefoiss/DualMic/releases/download/v1.3.2/SHA256SUMS.txt). Verify the matching checksum. Run `Get-FileHash .\DualMic-1.3.2-Windows-x64.zip -Algorithm SHA256` in PowerShell or `shasum -a 256 DualMic-1.3.1-Mac-arm64.zip` in Terminal. Stop if verification fails. The Windows sender has no commercial signature. The Mac executable is ad hoc signed and not notarized. Keep OS security protections enabled.

### Windows 11 x64

1. Connect your microphone or wireless receiver. Verify the input level under Settings → System → Sound → Input. Allow desktop microphone access. With multiple inputs present, the sender favors USB microphones by name.
2. Extract the entire Windows ZIP and double-click **install.cmd**. The installer creates a local certificate pair, starts the app and registers it for sign-in. The install path is `%LOCALAPPDATA%\ShuangMai`. Internal file names retain the original identifier for compatibility.
3. Copy only **Mac-Pair** to your own Mac through a trusted private channel. The files one level above it belong to Windows. Never post keys or the installed app directory. You can use a personal USB drive.
4. Choose the physical mic in your Windows apps. Hover over the blue microphone in the notification area for status. The icon is static.

### Apple silicon Mac · macOS 14.2 or later

1. Install [BlackHole 2ch](https://existential.audio/blackhole/) separately. Review the license yourself and restart if requested. Other channel counts cannot substitute for 2ch.
2. Extract the Mac ZIP in Finder. Place the **Mac-Pair** folder containing me.crt, me.key and peer.crt directly beside **install.command** and **ShuangMai13**.
3. Run **install.command**. It checks the driver and audio callbacks before installing the user LaunchAgent. Approve local network and incoming connections as appropriate. The data directory is `~/Library/Application Support/ShuangMai`.
4. Set the Mac app's input to **BlackHole 2ch**. If it follows the system setting, select that device under System Settings → Sound → Input. Leave output on speakers or headphones. Close the input meter. Allow microphone access for your target app.

## Install with an agent

Give this prompt to a local agent on each machine, following the order in the table above.

> Deploy DualMic from https://github.com/unefoiss/DualMic/blob/v1.3.2/AGENTS.md on this machine. Detect an existing installation first. Verify SHA-256 before executing the appropriate installer or upgrade. Preserve credentials and speakers. Never show keys or upload pairing files. Let me handle driver licenses, OS prompts and any private transfer you cannot do locally. Check idle, capture, release and reconnection. Report any untested step.

The [runbook](../AGENTS.md) contains PowerShell and shell commands. The agent may automate one machine at a time. Transferring Mac-Pair and accepting OS permissions may still require you.

## Verify and troubleshoot

- **Idle → active → idle.** Open probe.command on the Mac. It should show zero when no app is reading, at least one during dictation and zero again when the last reader stops. Negative values indicate a detection error. Try a short phrase twice, with a three-second pause. Windows-only dictation does not trigger streaming.
- **Audio too quiet?** Right-click the Windows icon. Mac 原声 restores unity gain. Mac 增强 adds +6, +9 (default) or +12 dB to the Mac stream only. Local volume is unchanged.
- **No connection?** Check IPv4 peer access and client isolation. TCP 46753 carries encrypted data. UDP 46753 is for discovery. No public port forwarding is needed. To enter the Mac IP choose 手动填写 Mac IP, save only the address in Notepad, then choose 重新连接. 恢复自动发现 restores automatic discovery.
- **Late or missing speech?** Run status.command. Compare first-frame time, playback startup and silence insertion. A 10 ms frame or a receipt time is not the end-to-end latency. Initial hardware wake-up can miss speech before capture begins.
- **Connected but silent?** Test the physical device, then the Mac app's input. System input monitoring itself can wake the sender. Close that panel after the check.

## Maintenance

Upgrades expect a single paired Windows installation in the per-user folder or `D:\Programs\ShuangMai`. Mac upgrades expect a single original 1.2 LaunchAgent. Do not run first-time setup over an existing installation. After using upgrade scripts, use rollback.cmd first and rollback.command on Mac only if you also upgraded the Mac. Reverting to 1.2 restores continuous capture while connected.

To disable Windows autostart, uncheck 登录时自动启动 and choose 退出双麦. The Mac stop.command disables the LaunchAgent and keeps your pairing data. To restore a fresh installation use the terminal commands at the end of the [Chinese guide](INSTALL.md). Back up credentials before removing application directories. Restore your previous input. Other software may still need BlackHole.

DualMic is [MIT licensed](../LICENSE). [Mbed TLS](../core/MbedTLS-LICENSE.txt) is used under Apache 2.0. [SonoBus](https://github.com/sonosaurus/sonobus) inspired the use case. DualMic implements its own protocol. BlackHole is a separate installation.
