package main

import (
	"crypto/tls"
	"crypto/x509"
	"errors"
	"fmt"
	"io"
	"net"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"time"
)

const port = "46753"
const find = "SM1-find"
const here = "SM1-here"
const samples = 960

type frame [samples*2 + 1]byte

var base string
var lock sync.Mutex
var last string
var since time.Time

func main() {
	exe, _ := os.Executable()
	base = filepath.Dir(exe)
	if os.Getenv("SM_DATA") != "" {
		base = os.Getenv("SM_DATA")
	}
	run()
}
func state(s string) {
	lock.Lock()
	defer lock.Unlock()
	if last == s && time.Since(since) < 10*time.Second {
		return
	}
	last = s
	since = time.Now()
	os.WriteFile(filepath.Join(base, "status.txt"), []byte(time.Now().Format("2006-01-02 15:04:05")+"  "+s+"\n"), 0600)
}
func status() string { lock.Lock(); defer lock.Unlock(); return last }
func config(dir string, server bool) (*tls.Config, error) {
	own, err := tls.LoadX509KeyPair(filepath.Join(dir, "me.crt"), filepath.Join(dir, "me.key"))
	if err != nil {
		return nil, err
	}
	pem, err := os.ReadFile(filepath.Join(dir, "peer.crt"))
	if err != nil {
		return nil, err
	}
	pool := x509.NewCertPool()
	if !pool.AppendCertsFromPEM(pem) {
		return nil, errors.New("配对证书无效")
	}
	conf := &tls.Config{Certificates: []tls.Certificate{own}, MinVersion: tls.VersionTLS13, NextProtos: []string{liveID}}
	if server {
		conf.ClientCAs = pool
		conf.ClientAuth = tls.RequireAndVerifyClientCert
	} else {
		conf.RootCAs = pool
		conf.ServerName = "receiver.local"
	}
	return conf, nil
}
func local(ip net.IP) bool { return ip.IsPrivate() || ip.IsLinkLocalUnicast() || ip.IsLoopback() }
func transmit(c net.Conn, f *frame) error {
	c.SetWriteDeadline(time.Now().Add(300 * time.Millisecond))
	_, err := c.Write(f[:])
	return err
}
func receive(c net.Conn, out func(*frame) error) error {
	var f frame
	for {
		c.SetReadDeadline(time.Now().Add(4 * time.Second))
		if _, err := io.ReadFull(c, f[:]); err != nil {
			return err
		}
		if err := out(&f); err != nil {
			return err
		}
	}
}
func stereo(dst []byte, f *frame) {
	for i := 0; i < samples; i++ {
		dst[4*i] = f[2*i]
		dst[4*i+1] = f[2*i+1]
		dst[4*i+2] = f[2*i]
		dst[4*i+3] = f[2*i+1]
	}
}
func level(f *frame) string {
	peak := 0
	for i := 0; i < samples*2; i += 2 {
		v := int(int16(uint16(f[i]) | uint16(f[i+1])<<8))
		if v < 0 {
			v = -v
		}
		if v > peak {
			peak = v
		}
	}
	n := 0
	for peak > 40 {
		n++
		peak /= 2
	}
	return fmt.Sprintf("%s%s", strings.Repeat("▮", n), strings.Repeat("·", 10-n))
}
