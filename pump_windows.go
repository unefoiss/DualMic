package main

import (
	"net"
	"sync/atomic"
	"time"
)

type slicePCM struct {
	pcm   frame
	ready time.Time
}
type pump struct {
	fifo                                                 chan slicePCM
	done                                                 chan struct{}
	expired, pressure, count, burst, maxAge, maxInterval atomic.Int64
}

func greatest(p *atomic.Int64, n int64) {
	for v := p.Load(); v < n; v = p.Load() {
		if p.CompareAndSwap(v, n) {
			break
		}
	}
}
func newPump(c net.Conn, live bool) *pump {
	p := &pump{fifo: make(chan slicePCM, 3), done: make(chan struct{})}
	go func() {
		defer close(p.done)
		write := transmit
		step := 20 * time.Millisecond
		if live {
			write = sendLive
			step /= 2
		}
		var previous time.Time
		for s := range p.fifo {
			now := time.Now()
			if now.Sub(s.ready) > 3*step {
				p.expired.Add(1)
				continue
			}
			// A delayed driver wake-up must not cause a network burst.
			if !previous.IsZero() && now.Sub(previous) < step*3/4 {
				time.Sleep(step*3/4 - now.Sub(previous))
				now = time.Now()
			}
			if now.Sub(s.ready) > 3*step {
				p.expired.Add(1)
				continue
			}
			greatest(&p.maxAge, now.Sub(s.ready).Microseconds())
			if !previous.IsZero() {
				gap := now.Sub(previous)
				greatest(&p.maxInterval, gap.Microseconds())
				if gap < step/2 {
					p.burst.Add(1)
				}
			}
			previous = now
			if write(c, &s.pcm) != nil {
				return
			}
			p.count.Add(1)
		}
	}()
	return p
}
func (p *pump) offer(s slicePCM) bool {
	select {
	case <-p.done:
		return false
	default:
	}
	select {
	case p.fifo <- s:
		return true
	default:
	}
	select {
	case <-p.fifo:
		p.pressure.Add(1)
	default:
	}
	select {
	case p.fifo <- s:
		return true
	case <-p.done:
		return false
	}
}
