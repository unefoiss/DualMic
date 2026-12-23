package main

import (
	"crypto/tls"
	"encoding/binary"
	"io"
	"net"
	"sync/atomic"
	"time"
)

const liveID = "shuangmai/2"
const shortBytes = samples // 10ms 48 kHz mono int16
var origin = time.Now()

func monotonic() int64 { return time.Since(origin).Microseconds() }
func fast(c net.Conn) bool {
	t, ok := c.(*tls.Conn)
	return ok && t.ConnectionState().NegotiatedProtocol == liveID
}

type packet [8 + shortBytes + 1]byte

func sendLive(c net.Conn, f *frame) error {
	var p packet
	binary.LittleEndian.PutUint64(p[:], uint64(monotonic()))
	copy(p[8:], f[:shortBytes])
	p[len(p)-1] = f[2*samples]
	c.SetWriteDeadline(time.Now().Add(300 * time.Millisecond))
	_, err := c.Write(p[:])
	return err
}

type freshness struct {
	first    bool
	min      int64
	prev     int64
	rejected int64
}

func (h *freshness) accept(at, stamp int64) bool {
	offset := at - stamp
	if !h.first || offset < h.min {
		h.min = offset
		h.first = true
	} else if at > h.prev {
		h.min += (at - h.prev) / 1000
	}
	h.prev = at
	if offset-h.min < 90000 {
		h.rejected = 0
		return true
	}
	if h.rejected == 0 {
		h.rejected = at
	}
	if at-h.rejected > 250000 {
		h.min = offset
		h.rejected = 0
		return true
	}
	return false
}
func liveRead(c net.Conn, play func(*frame, int64) error) error {
	var dropped int
	return readTimed(c, play, &dropped)
}
func readTimed(c net.Conn, play func(*frame, int64) error, dropped *int) error {
	var p packet
	var f frame
	var h freshness
	for {
		c.SetReadDeadline(time.Now().Add(4 * time.Second))
		if _, e := io.ReadFull(c, p[:]); e != nil {
			return e
		}
		stamp := int64(binary.LittleEndian.Uint64(p[:8]))
		if !h.accept(monotonic(), stamp) {
			(*dropped)++
			continue
		}
		copy(f[:], p[8:8+shortBytes])
		f[samples*2] = p[len(p)-1]
		if e := play(&f, stamp); e != nil {
			return e
		}
	}
}
func responses(c net.Conn, delay *atomic.Int64) {
	var b [8]byte
	for {
		if _, e := io.ReadFull(c, b[:]); e != nil {
			return
		}
		delta := monotonic() - int64(binary.LittleEndian.Uint64(b[:]))
		if delta >= 0 {
			delay.Store(delta / 1000)
		}
	}
}
func sendAck(c net.Conn, ch <-chan int64) {
	var b [8]byte
	for stamp := range ch {
		binary.LittleEndian.PutUint64(b[:], uint64(stamp))
		c.SetWriteDeadline(time.Now().Add(500 * time.Millisecond))
		if _, e := c.Write(b[:]); e != nil {
			c.Close()
			return
		}
	}
}
