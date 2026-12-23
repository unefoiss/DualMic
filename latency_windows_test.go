package main

import (
	"crypto/tls"
	"encoding/binary"
	"fmt"
	"io"
	"os"
	"sync/atomic"
	"testing"
	"time"
)

func TestFresh(t *testing.T) {
	var h freshness
	if !h.accept(250, 2500) {
		t.Fatal("initial")
	}
	discarded := 0
	for i := 1; i <= 300; i++ {
		if !h.accept(3000250, int64(2500+10000*i)) {
			discarded++
		}
	}
	if discarded < 290 || discarded >= 300 {
		t.Fatal(discarded)
	}
	if !h.accept(3010250, 3012500) {
		t.Fatal("did not recover")
	}
	t.Logf("%d stale frames filtered when simulating a 3s backlog", discarded)
}
func TestLive(t *testing.T) {
	mac, e := config("../mac", true)
	if e != nil {
		t.Fatal(e)
	}
	win, e := config("../win", false)
	if e != nil {
		t.Fatal(e)
	}
	ln, e := tls.Listen("tcp4", "127.0.0.1:0", mac)
	if e != nil {
		t.Fatal(e)
	}
	defer ln.Close()
	frames := make(chan int, 1)
	real := os.Getenv("TEST_REAL_AUDIO") == "1"
	go func() {
		c, err := ln.Accept()
		if err != nil {
			frames <- -1
			return
		}
		defer c.Close()
		ack := make(chan int64, 4)
		go sendAck(c, ack)
		defer close(ack)
		n := 0
		liveRead(c, func(f *frame, stamp int64) error {
			if !real && binary.LittleEndian.Uint32(f[:]) != uint32(n) {
				n = -99
				return io.ErrUnexpectedEOF
			}
			if n%10 == 0 {
				select {
				case ack <- stamp:
				default:
				}
			}
			if real && n%50 == 0 {
				fmt.Println("frame", n, time.Now().Format("15:04:05.000"))
			}
			n++
			if n == 300 {
				return io.EOF
			}
			return nil
		})
		frames <- n
	}()
	c, e := tls.Dial("tcp4", ln.Addr().String(), win)
	if e != nil {
		t.Fatal(e)
	}
	defer c.Close()
	if !fast(c) {
		t.Fatal("negotiation failed")
	}
	start := time.Now()
	if real {
		base = t.TempDir()
		id, name := mic()
		if id < 0 {
			t.Fatal("no mic")
		}
		go capture(c, id, name, "", "127.0.0.1")
	} else {
		var r atomic.Int64
		go responses(c, &r)
		for i := 0; i < 300; i++ {
			var f frame
			binary.LittleEndian.PutUint32(f[:], uint32(i))
			if e := sendLive(c, &f); e != nil {
				t.Fatal(e)
			}
		}
	}
	select {
	case n := <-frames:
		took := time.Since(start)
		if n != 300 {
			t.Fatal(n)
		}
		if real && took > 4500*time.Millisecond {
			t.Fatal(fmt.Sprint(took))
		}
		t.Logf("received %d ten-ms frames in %s", n, took)
	case <-time.After(6 * time.Second):
		t.Fatal("timeout")
	}
}
