// Package secure is the encryption of s3lobby's connections (docs/network_layer.md, "Encryption"): TLS 1.3 with a key
// the server makes itself. Nobody vouches for that key; the players get its fingerprint together with the address.
package secure

import (
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/rand"
	"crypto/sha256"
	"crypto/tls"
	"crypto/x509"
	"crypto/x509/pkix"
	"encoding/base32"
	"encoding/pem"
	"errors"
	"fmt"
	"io"
	"io/fs"
	"math/big"
	"net"
	"os"
	"strings"
	"time"
)

// Fingerprint is the SHA-256 of a public key (its SubjectPublicKeyInfo in DER).
type Fingerprint [sha256.Size]byte

// letters: a to z and 2 to 7, so there is no 0, 1 or 8 to take for an o, l or b.
var letters = base32.StdEncoding.WithPadding(base32.NoPadding)

const groupSize = 4

// String is the form for the players: 13 groups of four small letters and digits.
func (f Fingerprint) String() string {
	text := strings.ToLower(letters.EncodeToString(f[:]))
	var groups []string
	for ; len(text) > groupSize; text = text[groupSize:] {
		groups = append(groups, text[:groupSize])
	}
	return strings.Join(append(groups, text), "-")
}

// ParseFingerprint reads String's form; capital letters do too, and the hyphens may be missing.
func ParseFingerprint(text string) (f Fingerprint, err error) {
	b, err := letters.DecodeString(strings.ToUpper(strings.ReplaceAll(text, "-", "")))
	if err != nil || len(b) != len(f) {
		return f, errors.New("no fingerprint of a key: 52 letters and digits (a to z, 2 to 7), hyphens between them or not")
	}
	copy(f[:], b)
	if !strings.EqualFold(letters.EncodeToString(f[:]), strings.ReplaceAll(text, "-", "")) {
		return f, errors.New("no fingerprint of a key: its last letter can't be right") // (it holds only one bit)
	}
	return f, nil
}

// Identity is a server's key.
type Identity struct {
	certificate tls.Certificate
	Fingerprint Fingerprint
}

// NewIdentity makes a key that is kept nowhere.
func NewIdentity() (*Identity, error) {
	key, err := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	if err != nil {
		return nil, err
	}
	return identityOf(key)
}

// The certificate is only the envelope TLS wants for the key: it is made anew at each start, says nothing about the
// server and never expires. What counts is the key.
func identityOf(key *ecdsa.PrivateKey) (*Identity, error) {
	template := x509.Certificate{SerialNumber: big.NewInt(1), Subject: pkix.Name{CommonName: "s3lobby"},
		NotBefore: time.Date(2000, 1, 1, 0, 0, 0, 0, time.UTC), NotAfter: time.Date(9999, 12, 31, 23, 59, 59, 0, time.UTC)}
	der, err := x509.CreateCertificate(rand.Reader, &template, &template, &key.PublicKey, key)
	if err != nil {
		return nil, err
	}
	parsed, err := x509.ParseCertificate(der)
	if err != nil {
		return nil, err
	}
	return &Identity{certificate: tls.Certificate{Certificate: [][]byte{der}, PrivateKey: key, Leaf: parsed},
		Fingerprint: sha256.Sum256(parsed.RawSubjectPublicKeyInfo)}, nil
}

const keyBlock = "PRIVATE KEY"

// LoadOrMake reads the key in a file, or makes one there when there is no such file. A file that holds something else
// is an error and stays as it is: another key would lock out every player who has the fingerprint.
func LoadOrMake(path string) (id *Identity, made bool, err error) {
	id, err = load(path)
	if !errors.Is(err, fs.ErrNotExist) {
		return id, false, err
	}
	id, err = NewIdentity()
	if err != nil {
		return nil, false, err
	}
	der, err := x509.MarshalPKCS8PrivateKey(id.certificate.PrivateKey)
	if err != nil {
		return nil, false, err
	}
	// Written beside it first, so that a half-written key never stands there. Nobody else may read the file before
	// anything is in it.
	temporary := path + ".new"
	if err := os.Remove(temporary); err != nil && !errors.Is(err, fs.ErrNotExist) {
		return nil, false, err
	}
	file, err := os.OpenFile(temporary, os.O_WRONLY|os.O_CREATE|os.O_EXCL, 0o600)
	if err != nil {
		return nil, false, err
	}
	err = onlyForOwner(temporary)
	if err == nil {
		err = pem.Encode(file, &pem.Block{Type: keyBlock, Bytes: der})
	}
	if err == nil {
		err = file.Sync()
	}
	if closed := file.Close(); err == nil {
		err = closed
	}
	if err == nil {
		err = os.Rename(temporary, path)
	}
	if err != nil {
		_ = os.Remove(temporary)
		return nil, false, err
	}
	return id, true, nil
}

func load(path string) (*Identity, error) {
	data, err := os.ReadFile(path)
	if err != nil {
		return nil, err
	}
	if err := checkOwnerOnly(path); err != nil {
		return nil, err
	}
	block, _ := pem.Decode(data)
	if block == nil || block.Type != keyBlock {
		return nil, fmt.Errorf("%s holds no private key", path)
	}
	// (Never the parser's own words: they could quote the key.)
	parsed, err := x509.ParsePKCS8PrivateKey(block.Bytes)
	key, ok := parsed.(*ecdsa.PrivateKey)
	if err != nil || !ok || key.Curve != elliptic.P256() {
		return nil, fmt.Errorf("%s holds no private key of ours (ECDSA, P-256)", path)
	}
	return identityOf(key)
}

// ErrCutOff: the connection ended, and the other side had not said that it ends. (Package tls alone gives io.EOF for
// both, out of kindness to old web servers.)
var ErrCutOff = errors.New("the connection was cut off")

type wire struct{ net.Conn }

func (w wire) Read(b []byte) (int, error) {
	n, err := w.Conn.Read(b)
	if errors.Is(err, io.EOF) {
		err = ErrCutOff
	}
	return n, err
}

// Server is the listening side of a connection; the handshake comes with the first reading or writing.
func (id *Identity) Server(c net.Conn) *tls.Conn { return tls.Server(wire{c}, id.serverConfig()) }

// Dial connects to a server with this key.
func Dial(address string, want Fingerprint, timeout time.Duration) (*tls.Conn, error) {
	c, err := net.DialTimeout("tcp4", address, timeout)
	if err != nil {
		return nil, err
	}
	t := tls.Client(wire{c}, clientConfig(want))
	_ = t.SetDeadline(time.Now().Add(timeout))
	if err := t.Handshake(); err != nil {
		c.Close()
		return nil, err
	}
	_ = t.SetDeadline(time.Time{})
	return t, nil
}

func (id *Identity) serverConfig() *tls.Config {
	return &tls.Config{MinVersion: tls.VersionTLS13, Certificates: []tls.Certificate{id.certificate},
		SessionTicketsDisabled: true} // (a connection is made seldom: no need to take an old one up again)
}

// Only the key counts, not the names and dates in the certificate.
func clientConfig(want Fingerprint) *tls.Config {
	return &tls.Config{MinVersion: tls.VersionTLS13, InsecureSkipVerify: true,
		VerifyConnection: func(s tls.ConnectionState) error {
			if Fingerprint(sha256.Sum256(s.PeerCertificates[0].RawSubjectPublicKeyInfo)) != want {
				return errors.New("the server has another key than the fingerprint says")
			}
			return nil
		}}
}
