package main

import (
	"crypto/tls"
	"golang.org/x/sys/windows"
	"io"
	"net"
	"os"
	"path/filepath"
	"strings"
	"time"
)

type target struct {
	src, dst net.IP
	wired    bool
}

func fixed() string {
	b, _ := os.ReadFile(filepath.Join(base, "Mac-IP.txt"))
	return strings.TrimSpace(strings.TrimPrefix(string(b), "\ufeff"))
}
func broadcast(n *net.IPNet) net.IP {
	ip := n.IP.To4()
	if ip == nil || len(n.Mask) != 4 || !local(ip) || ip.IsLoopback() {
		return nil
	}
	out := make(net.IP, 4)
	for i := range out {
		out[i] = ip[i] | ^n.Mask[i]
	}
	return out
}
func discover() []target {
	var first, other []target
	itfs, _ := net.Interfaces()
	ch := make(chan target, 64)
	count := 0
	for _, inf := range itfs {
		if inf.Flags&net.FlagUp == 0 || inf.Flags&net.FlagBroadcast == 0 {
			continue
		}
		var row windows.MibIfRow
		row.Index = uint32(inf.Index)
		windows.GetIfEntry(&row)
		addrs, _ := inf.Addrs()
		for _, a := range addrs {
			n, ok := a.(*net.IPNet)
			if !ok {
				continue
			}
			bc := broadcast(n)
			if bc == nil {
				continue
			}
			count++
			go func() {
				defer func() { ch <- target{} }()
				s, e := net.ListenUDP("udp4", &net.UDPAddr{IP: n.IP})
				if e != nil {
					return
				}
				defer s.Close()
				s.SetDeadline(time.Now().Add(650 * time.Millisecond))
				if _, e = s.WriteToUDP([]byte(find), &net.UDPAddr{IP: bc, Port: 46753}); e != nil {
					return
				}
				var b [64]byte
				for i := 0; i < 8; i++ {
					k, r, e := s.ReadFromUDP(b[:])
					if e != nil {
						return
					}
					if string(b[:k]) == here && n.Contains(r.IP) && local(r.IP) {
						ch <- target{n.IP, r.IP, row.Type == 6}
					}
				}
			}()
		}
	}
	for count > 0 {
		t := <-ch
		if t.dst == nil {
			count--
		} else if t.wired {
			first = append(first, t)
		} else {
			other = append(other, t)
		}
	}
	return append(first, other...)
}
func connect(t target, conf *tls.Config) (*tls.Conn, error) {
	d := net.Dialer{Timeout: 2 * time.Second, LocalAddr: &net.TCPAddr{IP: t.src}}
	c, e := tls.DialWithDialer(&d, "tcp4", net.JoinHostPort(t.dst.String(), port), conf)
	if e != nil {
		return nil, e
	}
	c.SetReadDeadline(time.Now().Add(4 * time.Second))
	var a [1]byte
	if _, e = io.ReadFull(c, a[:]); e != nil || a[0] != 1 {
		c.Close()
		return nil, io.ErrUnexpectedEOF
	}
	c.SetDeadline(time.Time{})
	if tcp, ok := c.NetConn().(*net.TCPConn); ok {
		tcp.SetNoDelay(true)
		tcp.SetWriteBuffer(8192)
	}
	return c, nil
}
func sender() {
	conf, e := config(base, false)
	if e != nil {
		state("配对文件缺失，请重新解压完整目录")
		return
	}
	for {
		addr := fixed()
		var list []target
		if addr != "" {
			ip := net.ParseIP(addr).To4()
			if ip == nil || !local(ip) {
				state("Mac IP 无效，请填写局域网 IPv4 或清空")
				time.Sleep(2 * time.Second)
				continue
			}
			list = append(list, target{dst: ip})
		}
		if id, _ := mic(); id < 0 {
			state("等待实体麦克风和 Mac")
		} else {
			state("正在寻找 Mac · " + addr)
		}
		list = append(list, discover()...)
		for _, t := range list {
			c, e := connect(t, conf)
			if e != nil {
				continue
			}
			sendAudio(c, addr, t.dst.String())
			c.Close()
			break
		}
		time.Sleep(1500 * time.Millisecond)
	}
}
