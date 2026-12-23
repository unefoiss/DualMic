package main

import (
	"bytes"
	"encoding/binary"
	"fyne.io/systray"
	"golang.org/x/sys/windows"
	"golang.org/x/sys/windows/registry"
	"image"
	"image/color"
	"image/png"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"syscall"
	"time"
)

func icon(active bool) []byte {
	pic := image.NewRGBA(image.Rect(0, 0, 64, 64))
	bg := color.RGBA{43, 83, 157, 255}
	if active {
		bg = color.RGBA{0, 143, 105, 255}
	}
	for x := 0; x < 64; x++ {
		for y := 0; y < 64; y++ {
			a, b := x-32, y-32
			if a*a+b*b < 990 {
				pic.Set(x, y, bg)
			}
			for i, r := range []int{9, 16, 24, 14, 8} {
				dx := x - 12 - i*10
				if dx*dx <= 10 && b*b < r*r {
					pic.Set(x, y, color.White)
				}
			}
		}
	}
	var data bytes.Buffer
	png.Encode(&data, pic)
	hdr := []byte{0, 0, 1, 0, 1, 0, 64, 64, 0, 0, 1, 0, 32, 0, 0, 0, 0, 0, 22, 0, 0, 0}
	binary.LittleEndian.PutUint32(hdr[14:], uint32(data.Len()))
	return append(hdr, data.Bytes()...)
}

const keyPath = `Software\Microsoft\Windows\CurrentVersion\Run`

func autorun(mode int) bool {
	k, e := registry.OpenKey(registry.CURRENT_USER, keyPath, registry.QUERY_VALUE|registry.SET_VALUE)
	if e != nil {
		return false
	}
	defer k.Close()
	exe, _ := os.Executable()
	path := "\"" + exe + "\""
	if mode == 1 {
		k.SetStringValue("ShuangMai", path)
	} else if mode == 0 {
		k.DeleteValue("ShuangMai")
	}
	p, _, _ := k.GetStringValue("ShuangMai")
	return p == path
}
func run() {
	if len(os.Args) == 2 && os.Args[1] == "--install" {
		autorun(1)
	}
	if len(os.Args) == 2 && os.Args[1] == "--disable-start" {
		autorun(0)
		return
	}
	mutex, e := windows.CreateMutex(nil, false, windows.StringToUTF16Ptr("Local\\ShuangMaiSenderV1"))
	if e != nil {
		return
	}
	defer windows.CloseHandle(mutex)
	systray.Run(func() {
		systray.SetIcon(icon(false))
		title := systray.AddMenuItem("双麦 · 正在启动", "")
		title.Disable()
		systray.AddSeparator()
		ip := systray.AddMenuItem("手动填写 Mac IP…", "保存后自动生效")
		auto := systray.AddMenuItem("恢复自动发现", "")
		diag := systray.AddMenuItem("查看发送节奏…", "")
		boot := systray.AddMenuItemCheckbox("登录时自动启动", "", autorun(-1))
		systray.AddSeparator()
		quit := systray.AddMenuItem("退出双麦", "")
		go sender()
		go func() {
			tick := time.NewTicker(time.Second)
			defer tick.Stop()
			prev := ""
			active := false
			for {
				select {
				case <-tick.C:
					s := status()
					if s != prev {
						title.SetTitle(s)
						systray.SetTooltip("双麦 · " + s)
						prev = s
					}
					a := strings.HasPrefix(s, "传送中")
					if a != active {
						systray.SetIcon(icon(a))
						active = a
					}
					if v := fixed(); v != "" {
						ip.SetTitle("修改 Mac IP · " + v)
					} else {
						ip.SetTitle("手动填写 Mac IP…")
					}
				case <-diag.ClickedCh:
					go exec.Command("notepad.exe", filepath.Join(base, "timing.txt")).Run()
				case <-ip.ClickedCh:
					go inputIP()
				case <-auto.ClickedCh:
					os.WriteFile(filepath.Join(base, "Mac-IP.txt"), nil, 0600)
				case <-boot.ClickedCh:
					n := 1
					if boot.Checked() {
						n = 0
					}
					if autorun(n) {
						boot.Check()
					} else {
						boot.Uncheck()
					}
				case <-quit.ClickedCh:
					state("已退出")
					systray.Quit()
					return
				}
			}
		}()
	}, func() {})
}

func inputIP() {
	const dialog = `
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$f=New-Object Windows.Forms.Form
$f.Text='双麦  ·  连接 Mac'
$f.ClientSize=New-Object Drawing.Size(422,175)
$f.Font=New-Object Drawing.Font('Microsoft YaHei UI',10)
$f.StartPosition='CenterScreen'
$f.FormBorderStyle='FixedDialog'
$f.MaximizeBox=$false
$f.MinimizeBox=$false
$f.TopMost=$true
$l=New-Object Windows.Forms.Label
$l.SetBounds(20,18,390,30)
$l.Text='输入 Mac 的局域网 IPv4 地址，留空则自动查找'
$t=New-Object Windows.Forms.TextBox
$t.SetBounds(22,56,376,32)
$t.Text=$env:SM_IP
$t.MaxLength=15
$ok=New-Object Windows.Forms.Button
$ok.SetBounds(293,115,105,35)
$ok.Text='保存并连接'
$ok.Add_Click({
$v=$t.Text.Trim()
if($v -ne '' -and ($v -notmatch '^\d{1,3}(\.\d{1,3}){3}$' -or !($v -as [ipaddress]) -or $v -notmatch '^(10\.|192\.168\.|172\.(1[6-9]|2[0-9]|3[01])\.|169\.254\.)')){
[void][Windows.Forms.MessageBox]::Show($f,'请填写局域网地址，例如 192.168.1.25。','双麦');return}
$f.DialogResult='OK'
})
$cancel=New-Object Windows.Forms.Button
$cancel.SetBounds(185,115,95,35)
$cancel.Text='取消'
$cancel.DialogResult='Cancel'
$f.Controls.AddRange(@($t,$l,$ok,$cancel))
$f.AcceptButton=$ok
$f.CancelButton=$cancel
if($f.ShowDialog() -eq 'OK'){[Console]::Write('='+$t.Text.Trim())}
`
	cmd := exec.Command(filepath.Join(os.Getenv("SystemRoot"), "System32", "WindowsPowerShell", "v1.0", "powershell.exe"), "-NoProfile", "-STA", "-Command", dialog)
	cmd.SysProcAttr = &syscall.SysProcAttr{HideWindow: true}
	cmd.Env = append(os.Environ(), "SM_IP="+fixed())
	if out, e := cmd.Output(); e == nil && len(out) > 0 && out[0] == '=' {
		os.WriteFile(filepath.Join(base, "Mac-IP.txt"), out[1:], 0600)
	}
}
