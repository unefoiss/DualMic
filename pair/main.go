package main

import (
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/rand"
	"crypto/x509"
	"crypto/x509/pkix"
	"encoding/pem"
	"math/big"
	"os"
	"path/filepath"
	"time"
)

func check(e error) {
	if e != nil {
		panic(e)
	}
}
func save(path, tag string, b []byte) {
	f, e := os.OpenFile(path, os.O_WRONLY|os.O_CREATE|os.O_EXCL, 0600)
	check(e)
	defer f.Close()
	check(pem.Encode(f, &pem.Block{Type: tag, Bytes: b}))
}
func main() {
	for i, dir := range os.Args[1:3] {
		key, e := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
		check(e)
		name := []string{"sender.local", "receiver.local"}[i]
		cert := x509.Certificate{Subject: pkix.Name{CommonName: name}, SerialNumber: big.NewInt(int64(i + 1)), NotBefore: time.Date(2024, 1, 1, 0, 0, 0, 0, time.UTC), NotAfter: time.Date(2046, 1, 1, 0, 0, 0, 0, time.UTC), DNSNames: []string{name}, KeyUsage: x509.KeyUsageDigitalSignature, ExtKeyUsage: []x509.ExtKeyUsage{x509.ExtKeyUsageClientAuth, x509.ExtKeyUsageServerAuth}}
		b, e := x509.CreateCertificate(rand.Reader, &cert, &cert, &key.PublicKey, key)
		check(e)
		k, e := x509.MarshalPKCS8PrivateKey(key)
		check(e)
		save(filepath.Join(dir, "me.key"), "PRIVATE KEY", k)
		save(filepath.Join(dir, "me.crt"), "CERTIFICATE", b)
		save(filepath.Join(os.Args[2-i], "peer.crt"), "CERTIFICATE", b)
	}
}
