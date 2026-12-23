package main

import (
	"crypto/tls"
	"fmt"
	"github.com/ebitengine/purego"
	"net"
	"os"
	"path/filepath"
	"runtime"
	"time"
	"unsafe"
)

var audio struct {
	init, open, start func() int32
	stop              func()
	push              func(unsafe.Pointer, uint32)
	stats             func(*[9]uint32)
}

func loadAudio() error {
	exe, e := os.Executable()
	if e != nil {
		return e
	}
	h, e := purego.Dlopen(filepath.Join(filepath.Dir(exe), "audio12.dylib"), purego.RTLD_NOW)
	if e != nil {
		return e
	}
	purego.RegisterLibFunc(&audio.init, h, "sm_init")
	purego.RegisterLibFunc(&audio.open, h, "sm_open")
	purego.RegisterLibFunc(&audio.start, h, "sm_start")
	purego.RegisterLibFunc(&audio.stop, h, "sm_stop")
	purego.RegisterLibFunc(&audio.push, h, "sm_push")
	purego.RegisterLibFunc(&audio.stats, h, "sm_stats")
	if n := audio.init(); n != 0 {
		return fmt.Errorf("音频接口初始化失败 %d", n)
	}
	return nil
}
func handle(c *tls.Conn) {
	defer c.Close()
	ip := c.RemoteAddr().(*net.TCPAddr).IP
	if !local(ip) {
		return
	}
	c.SetDeadline(time.Now().Add(4 * time.Second))
	if c.Handshake() != nil || !occupied.CompareAndSwap(false, true) {
		return
	}
	defer occupied.Store(false)
	defer audio.stop()
	if n := audio.open(); n != 0 {
		state(fmt.Sprintf("无法绑定 BlackHole 2ch (%d)", n))
		return
	}
	c.SetDeadline(time.Time{})
	if _, e := c.Write([]byte{1}); e != nil {
		return
	}
	ack := make(chan int64, 2)
	defer close(ack)
	size := 960
	if fast(c) {
		size = 480
		go sendAck(c, ack)
	}
	var st [9]uint32
	var last uint32
	var maxGap time.Duration
	var prev, report, first time.Time
	var packets, peak, expired int
	started := false
	play := func(f *frame, stamp int64) error {
		if f[2*samples] == 0 {
			state("已配对，等待麦克风")
			return nil
		}
		now := time.Now()
		if !prev.IsZero() && now.Sub(prev) > maxGap {
			maxGap = now.Sub(prev)
		}
		prev = now
		if first.IsZero() {
			first = now
		}
		audio.push(unsafe.Pointer(&f[0]), uint32(size))
		runtime.KeepAlive(f)
		packets++
		if stamp > 0 && packets%25 == 1 {
			select {
			case ack <- stamp:
			default:
			}
		}
		for i := 0; i < size*2; i += 2 {
			v := int(int16(uint16(f[i]) | uint16(f[i+1])<<8))
			if v < 0 {
				v = -v
			}
			if v > peak {
				peak = v
			}
		}
		if !started {
			audio.stats(&st)
			if st[0] < 35 && now.Sub(first) < 90*time.Millisecond {
				return nil
			}
			if e := audio.start(); e != 0 {
				return fmt.Errorf("启动失败 %d", e)
			}
			started = true
			report = now
		}
		if now.Sub(report) >= time.Second {
			audio.stats(&st)
			if st[7] != 0 || st[6] == last {
				return fmt.Errorf("播放回调停滞 (%d)，正在重建", int32(st[7]))
			}
			state(fmt.Sprintf("双麦 1.2 · %s → BlackHole 2ch · %dms/帧\n接收峰值 %d · 回调峰值 %d · 待播 %dms · 预缓冲目标 %dms · 最大到包间隔 %dms\n本次连接累计：过期 %d 帧 · 丢弃 %d 次 / %dms · 欠载 %d 次 · 补静音 %dms · 回调 %d 次", ip, size/48, peak, st[8], st[0], st[5], maxGap.Milliseconds(), expired, st[1], st[2]/48, st[3], st[4]/48, st[6]))
			report = now
			last = st[6]
			maxGap = 0
			peak = 0
		}
		return nil
	}
	var e error
	if fast(c) {
		e = readTimed(c, play, &expired)
	} else {
		e = receive(c, func(f *frame) error { return play(f, 0) })
	}
	if e != nil {
		state("等待重连 · " + e.Error())
	}
}
