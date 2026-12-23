package main

import (
	"crypto/tls"
	"net"
	"os"
	"sync/atomic"
	"time"
)

func advertise() {
	for {
		s, e := net.ListenUDP("udp4", &net.UDPAddr{Port: 46753})
		if e != nil {
			time.Sleep(3 * time.Second)
			continue
		}
		var b [64]byte
		for {
			k, r, e := s.ReadFromUDP(b[:])
			if e != nil {
				break
			}
			if local(r.IP) && string(b[:k]) == find {
				s.WriteToUDP([]byte(here), r)
			}
		}
		s.Close()
	}
}

var occupied atomic.Bool

func run() {
	conf, e := config(base, true)
	if e != nil {
		state("配对文件异常")
		os.Exit(1)
	}
	if e := loadAudio(); e != nil {
		state(e.Error())
		os.Exit(1)
	}
	if len(os.Args) > 1 && os.Args[1] == "--check" {
		if e := audio.open(); e != 0 {
			os.Exit(2)
		}
		if audio.start() != 0 {
			audio.stop()
			os.Exit(3)
		}
		var before, after [9]uint32
		time.Sleep(500 * time.Millisecond)
		audio.stats(&before)
		time.Sleep(2500 * time.Millisecond)
		audio.stats(&after)
		audio.stop()
		if after[7] != 0 || after[6] <= before[6]+100 {
			os.Exit(4)
		}
		return
	}
	ln, e := tls.Listen("tcp4", ":"+port, conf)
	if e != nil {
		state("端口已占用，请检查双麦是否已启动")
		os.Exit(1)
	}
	state("等待 Windows 连接")
	go advertise()
	for {
		c, e := ln.Accept()
		if e != nil {
			time.Sleep(time.Second)
			continue
		}
		go handle(c.(*tls.Conn))
	}
}
