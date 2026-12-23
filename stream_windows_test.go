package main

import (
	"crypto/tls"
	"encoding/binary"
	"io"
	"math"
	"net"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
	"unsafe"
)

func TestRoundTrip(t *testing.T) {
	win, e := config("../win", false)
	if e != nil {
		t.Fatal(e)
	}
	mac, e := config("../mac", true)
	if e != nil {
		t.Fatal(e)
	}
	other, e := config("../testwin", false)
	if e != nil {
		t.Fatal(e)
	}
	ln, e := tls.Listen("tcp4", "127.0.0.1:"+port, mac)
	if e != nil {
		t.Fatal(e)
	}
	defer ln.Close()
	peer := target{dst: net.IPv4(127, 0, 0, 1)}
	var signal frame
	signal[samples*2] = 1
	for i := 0; i < samples; i++ {
		binary.LittleEndian.PutUint16(signal[i*2:], uint16(int16(12000*math.Sin(2*math.Pi*float64(i)/48))))
	}
	for i := 0; i < 4; i++ {
		result := make(chan int, 1)
		go func() {
			c, e := ln.Accept()
			if e != nil {
				result <- -1
				return
			}
			defer c.Close()
			c.SetDeadline(time.Now().Add(3 * time.Second))
			if _, e := c.Write([]byte{1}); e != nil {
				result <- -1
				return
			}
			n := 0
			e = receive(c, func(f *frame) error {
				if *f != signal {
					return io.ErrUnexpectedEOF
				}
				var b [samples * 4]byte
				stereo(b[:], f)
				for j := 0; j < samples; j++ {
					if string(b[j*4:j*4+2]) != string(b[j*4+2:j*4+4]) || string(b[j*4:j*4+2]) != string(signal[j*2:j*2+2]) {
						return io.ErrUnexpectedEOF
					}
				}
				n++
				return nil
			})
			if e != io.EOF {
				result <- -2
				return
			}
			result <- n
		}()
		if i == 0 {
			c, e := connect(peer, other)
			if e == nil {
				c.Close()
				t.Fatal("unauthorized peer accepted")
			}
			<-result
			continue
		}
		c, e := connect(peer, win)
		if e != nil {
			t.Fatal(e)
		}
		for j := 0; j < 500; j++ {
			if e := transmit(c, &signal); e != nil {
				t.Fatal(e)
			}
		}
		c.Close()
		if n := <-result; n != 500 {
			t.Fatalf("got %d", n)
		}
	}
}
func TestDiscovery(t *testing.T) {
	for _, s := range []string{"192.168.20.11/24", "192.168.42.1/24", "10.2.3.4/16", "172.30.0.1/20"} {
		ip, n, _ := net.ParseCIDR(s)
		n.IP = ip
		bc := broadcast(n)
		if !n.Contains(bc) || bc.To4()[3] != 255 {
			t.Fatal(s)
		}
	}
	if unsafe.Sizeof(header{}) != 48 || unsafe.Sizeof(waveCaps{}) != 80 {
		t.Fatal("WinMM ABI")
	}
	id, name := mic()
	t.Logf("mic %d %s", id, name)
	if strings.Contains(name, "ToDesk") {
		t.Fatal(name)
	}
	base = t.TempDir()
	os.WriteFile(filepath.Join(base, "Mac-IP.txt"), []byte("\ufeff192.168.42.23\r\n"), 0600)
	if fixed() != "192.168.42.23" {
		t.Fatal("manual")
	}
}
func TestLAN(t *testing.T) {
	c, e := net.ListenUDP("udp4", &net.UDPAddr{Port: 46753})
	if e != nil {
		t.Fatal(e)
	}
	defer c.Close()
	go func() {
		var b [64]byte
		for {
			n, r, e := c.ReadFromUDP(b[:])
			if e != nil {
				return
			}
			if string(b[:n]) == find {
				c.WriteToUDP([]byte(here), r)
			}
		}
	}()
	l := discover()
	for _, a := range l {
		t.Log(a.src, a.dst, a.wired)
	}
	if len(l) == 0 {
		t.Error("no broadcast loopback")
	}
}
