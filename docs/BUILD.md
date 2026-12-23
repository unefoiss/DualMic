# 从源码构建与测试

## 环境

发布包在 Windows x64 上构建，使用 Go 1.27.5、Zig 0.14.1 和 Python 3.12。Python 仅用于开发时打包。使用官方发行版，把 go、zig、python 放入 PATH，进入项目根目录。

```powershell
go mod download
go mod verify
python build.py
```

在 dist 里得到两份未配对的 ZIP 和 SHA256SUMS.txt。Windows 包内的 pair.exe 在安装时生成当前设备专用材料。Mac 主程序为 arm64 Mach-O，audio12.dylib 由 Zig 编译 C 源码并在运行时加载系统音频框架。包内不含 BlackHole。安装方法见 [手动指南](INSTALL.md)。

## 测试

以下命令在一次性的工作目录中运行，项目位于该目录的 src 子目录，命令从 src 执行。测试使用上级的四个独立目录，若这些位置已有内容请换一个工作目录。不要使用真实安装证书。

```powershell
$ErrorActionPreference = 'Stop'
$env:CGO_ENABLED = '0'
New-Item -ItemType Directory ../win,../mac,../testwin,../testmac
go run ./pair ../win ../mac
go run ./pair ../testwin ../testmac
go test -count=1 -v ./...
go vet ./...
zig cc -std=c11 -O2 -o ../ringtest.exe native/test.c
../ringtest.exe
```

网络测试会使用本地 TCP 和 UDP 46753。可选实机采集测试会短时打开麦克风，将声音经本机 TLS 回环传输，仅打印计时。

```powershell
$env:TEST_REAL_AUDIO='1'
go test -count=1 -run TestCadence -v .
Remove-Item Env:TEST_REAL_AUDIO
```

## 音频路径

1. WinMM 采集 48 kHz、16 位单声道 PCM。采集与发送分离，发送队列最多 3 帧。发送滞后时优先保留新数据。
2. TLS 1.3 双向证书验证。协商 shuangmai/2 时每帧为 8 字节小端单调时间戳、960 字节 PCM、1 字节状态。无 ALPN 时兼容每帧 1920 字节 PCM 加状态。接收端的时间戳回执用于诊断。
3. Mac 接收端把音频写入单生产者、单消费者环形缓冲。C 回调向 BlackHole 2ch 提供左右声道相同的音频。每个缓冲 5 毫秒，持续排队 4 个缓冲。预缓冲初始 35 毫秒，根据欠载和稳定时间在 25 至 70 毫秒调整。超过 100 毫秒积压时只保留约 65 毫秒。欠载时补静音并重新预缓冲。
4. 待播深度、采集间隔、网络回执各自只反映一部分。音频设备、系统调度和应用都会影响体感延迟。

在一组 Windows 11 无线麦克风测试中，两种协议各用 500 帧回环，平均到达间隔为 10.000 和 20.000 毫秒。模拟时钟偏差、抖动和 250 毫秒断流后可恢复。上述结果不代表每台设备的实测延迟。
