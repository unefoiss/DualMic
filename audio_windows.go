package main

import (
	"fmt"
	"golang.org/x/sys/windows"
	"net"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"sync/atomic"
	"time"
	"unsafe"
)

var mm = windows.NewLazySystemDLL("winmm.dll")
var num = mm.NewProc("waveInGetNumDevs")
var caps = mm.NewProc("waveInGetDevCapsW")
var open = mm.NewProc("waveInOpen")
var prepare = mm.NewProc("waveInPrepareHeader")
var add = mm.NewProc("waveInAddBuffer")
var start = mm.NewProc("waveInStart")
var reset = mm.NewProc("waveInReset")
var unprepare = mm.NewProc("waveInUnprepareHeader")
var closeIn = mm.NewProc("waveInClose")

type waveCaps struct {
	mid, pid           uint16
	version            uint32
	name               [32]uint16
	formats            uint32
	channels, reserved uint16
}
type header struct {
	data           *byte
	size, recorded uint32
	user           uintptr
	flags, loops   uint32
	next, reserved uintptr
}
type format struct {
	tag, channels      uint16
	rate, bytes        uint32
	align, bits, extra uint16
}

func mic() (int, string) {
	n, _, _ := num.Call()
	best := -1
	name := ""
	top := 0
	for i := 0; i < int(n); i++ {
		var info waveCaps
		r, _, _ := caps.Call(uintptr(i), uintptr(unsafe.Pointer(&info)), unsafe.Sizeof(info))
		if r != 0 {
			continue
		}
		s := windows.UTF16ToString(info.name[:])
		l := strings.ToLower(s)
		if strings.Contains(l, "todesk") || strings.Contains(l, "virtual") || strings.Contains(l, "stereo mix") || strings.Contains(l, "立体声混音") || strings.Contains(l, "线性输入") || strings.Contains(l, "line in") || strings.Contains(l, "cable output") {
			continue
		}
		score := 1
		if strings.Contains(l, "麦克风") || strings.Contains(l, "mic") {
			score += 2
		}
		if strings.Contains(l, "usb") {
			score++
		}
		if score > top {
			best = i
			top = score
			name = s
		}
	}
	return best, name
}
func sendAudio(c net.Conn, addr, peer string) {
	for fixed() == addr {
		id, name := mic()
		if id < 0 {
			state("已连 Mac " + peer + " · 等待实体麦克风")
			var blank frame
			write := transmit
			if fast(c) {
				write = sendLive
			}
			if write(c, &blank) != nil {
				return
			}
			time.Sleep(time.Second)
			continue
		}
		code := capture(c, id, name, addr, peer)
		if code == 0 {
			return
		}
		state(fmt.Sprintf("麦克风不可用 (%d) · 请检查权限或占用", code))
		time.Sleep(2 * time.Second)
		return
	}
}
func capture(c net.Conn, id int, name, addr, peer string) uintptr {
	ev, e := windows.CreateEvent(nil, 0, 0, nil)
	if e != nil {
		return 100
	}
	defer windows.CloseHandle(ev)
	f := format{1, 1, 48000, 96000, 2, 16, 0}
	var h uintptr
	r, _, _ := open.Call(uintptr(unsafe.Pointer(&h)), uintptr(id), uintptr(unsafe.Pointer(&f)), uintptr(ev), 0, 0x50000)
	if r != 0 {
		return r
	}
	live := fast(c)
	length := samples * 2
	var delay atomic.Int64
	if live {
		length = shortBytes
		go responses(c, &delay)
	}
	var headers [6]header
	var frames [6]frame
	var p runtime.Pinner
	p.Pin(&frames)
	p.Pin(&headers)
	done := 0
	size := unsafe.Sizeof(header{})
	defer func() {
		reset.Call(h)
		for i := 0; i < done; i++ {
			unprepare.Call(h, uintptr(unsafe.Pointer(&headers[i])), size)
		}
		closeIn.Call(h)
		p.Unpin()
	}()
	for i := range headers {
		headers[i].data = &frames[i][0]
		headers[i].size = uint32(length)
		frames[i][samples*2] = 1
		ptr := uintptr(unsafe.Pointer(&headers[i]))
		r, _, _ = prepare.Call(h, ptr, size)
		if r != 0 {
			return r
		}
		done++
		r, _, _ = add.Call(h, ptr, size)
		if r != 0 {
			return r
		}
	}
	r, _, _ = start.Call(h)
	if r != 0 {
		return r
	}
	lastCheck := time.Time{}
	lastData := time.Now()
	pump := newPump(c, live)
	defer close(pump.fifo)
	var peak int
	var oldest, interval time.Duration
	var batches int
	prev := time.Time{}
	var skipped int
	for i := 0; ; {
		b := &headers[i]
		if b.flags&1 == 0 {
			windows.WaitForSingleObject(ev, 200)
			if time.Since(lastData) > 2*time.Second {
				return 0
			}
			continue
		}
		lastData = time.Now()
		if b.recorded != uint32(length) {
			return 0
		}

		if !prev.IsZero() {
			interval = lastData.Sub(prev)
			if interval > oldest {
				oldest = interval
			}
			if interval < 2*time.Millisecond {
				batches++
			}
		}
		prev = lastData
		pcm := slicePCM{pcm: frames[i], ready: lastData}
		// Give the driver its buffer back before any network or file work.
		stale := headers[(i+2)%len(headers)].flags&1 != 0
		b.recorded = 0
		r, _, _ = add.Call(h, uintptr(unsafe.Pointer(b)), size)
		if r != 0 {
			return r
		}
		if stale {
			skipped++
		} else if !pump.offer(pcm) {
			return 0
		}
		for j := 0; j < length; j += 2 {
			v := int(int16(uint16(pcm.pcm[j]) | uint16(pcm.pcm[j+1])<<8))
			if v < 0 {
				v = -v
			}
			if v > peak {
				peak = v
			}
		}
		if time.Since(lastCheck) > time.Second {
			if !lastCheck.IsZero() {
				idx, s := mic()
				if idx != id || s != name || fixed() != addr {
					return 0
				}
			}
			mode := "兼容 20ms"
			if live {
				mode = fmt.Sprintf("10ms · 回执 %dms", delay.Load())
			}
			state(fmt.Sprintf("传送中 · 1.2 · %s · %s · %s · 峰值 %d", peer, mode, name, peak))
			diag := fmt.Sprintf("%s  采集最大间隔 %.1fms · 发送最大间隔 %.1fms · 等待最久 %.1fms · 累计发送 %d 帧 · 采集连发 %d · 发送连发 %d · 采集跳过 %d · 队列挤出 %d · 过期 %d", time.Now().Format("15:04:05"), float64(oldest.Microseconds())/1000, float64(pump.maxInterval.Swap(0))/1000, float64(pump.maxAge.Swap(0))/1000, pump.count.Load(), batches, pump.burst.Load(), skipped, pump.pressure.Load(), pump.expired.Load())
			os.WriteFile(filepath.Join(base, "timing.txt"), []byte(diag), 0600)
			lastCheck = time.Now()
			oldest = 0
			peak = 0
		}
		i = (i + 1) % len(headers)
	}
}
