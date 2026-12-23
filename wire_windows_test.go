package main

import (
	"crypto/tls"
	"io"
	"os"
	"sort"
	"testing"
	"time"
)

func TestCadence(t *testing.T) {
	if os.Getenv("TEST_REAL_AUDIO") != "1" {
		t.Skip("optional microphone loopback")
	}
	base = t.TempDir()
	for _, live := range []bool{false, true} {
		server, _ := config("../mac", true)
		client, _ := config("../win", false)
		if !live {
			server.NextProtos = nil
		}
		ln, e := tls.Listen("tcp4", "127.0.0.1:0", server)
		if e != nil {
			t.Fatal(e)
		}
		defer ln.Close()
		result := make(chan []time.Time, 1)
		go func() {
			c, e := ln.Accept()
			if e != nil {
				result <- nil
				return
			}
			defer c.Close()
			var times []time.Time
			collect := func(f *frame) error {
				if f[2*samples] != 1 {
					return io.ErrUnexpectedEOF
				}
				times = append(times, time.Now())
				if len(times) == 500 {
					return io.EOF
				}
				return nil
			}
			if live {
				liveRead(c, func(f *frame, stamp int64) error { return collect(f) })
			} else {
				receive(c, collect)
			}
			result <- times
		}()
		c, e := tls.Dial("tcp4", ln.Addr().String(), client)
		if e != nil {
			t.Fatal(e)
		}
		if fast(c) != live {
			t.Fatal("unexpected mode")
		}
		id, n := mic()
		if id < 0 {
			t.Fatal("no input")
		}
		done := make(chan struct{})
		go func() { capture(c, id, n, "", "loop"); close(done) }()
		select {
		case times := <-result:
			c.Close()
			<-done
			if len(times) != 500 {
				t.Fatalf("frames %d", len(times))
			}
			gaps := []float64{}
			bursts := 0
			for i := 1; i < len(times); i++ {
				d := float64(times[i].Sub(times[i-1])) / 1e6
				gaps = append(gaps, d)
				if d < 2 {
					bursts++
				}
			}
			sort.Float64s(gaps)
			m := len(gaps)
			t.Logf("10ms=%v frames=500 mean=%.3f p95=%.2f p99=%.2f max=%.2f bursts=%d", live, float64(times[m].Sub(times[0]))/1e6/float64(m), gaps[m*95/100], gaps[m*99/100], gaps[m-1], bursts)
		case <-time.After(16 * time.Second):
			c.Close()
			t.Fatal("timeout")
		}
	}
}
