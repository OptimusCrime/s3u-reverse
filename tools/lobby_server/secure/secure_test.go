package secure

import (
	"bytes"
	"crypto/tls"
	"io"
	"net"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strings"
	"testing"
)

func must(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

func TestFingerprintText(t *testing.T) {
	// SHA-256 of nothing, and its base32 made with Python's base64 module.
	f := Fingerprint{0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14, 0x9a, 0xfb, 0xf4, 0xc8, 0x99, 0x6f, 0xb9, 0x24,
		0x27, 0xae, 0x41, 0xe4, 0x64, 0x9b, 0x93, 0x4c, 0xa4, 0x95, 0x99, 0x1b, 0x78, 0x52, 0xb8, 0x55}
	const text = "4oym-iquy-7qob-jgx3-6tej-s35z-eqt2-4qpe-msnz-gtfe-swmr-w6cs-xbkq"
	if f.String() != text {
		t.Errorf("%s", f)
	}
	for _, ok := range []string{text, strings.ToUpper(text), strings.ReplaceAll(text, "-", "")} {
		if g, err := ParseFingerprint(ok); err != nil || g != f {
			t.Errorf("%s: %v %v", ok, g, err)
		}
	}
	for _, bad := range []string{"", "-", text[1:], text + "a", text[:len(text)-1] + "r", "0" + text[1:], text[:len(text)-1] + " "} {
		if _, err := ParseFingerprint(bad); err == nil {
			t.Errorf("%q was taken", bad)
		}
	}
}

func TestKeyFile(t *testing.T) {
	path := filepath.Join(t.TempDir(), "key.pem")
	first, made, err := LoadOrMake(path)
	must(t, err)
	if !made {
		t.Error("not made")
	}
	again, made, err := LoadOrMake(path)
	must(t, err)
	if made || again.Fingerprint != first.Fingerprint {
		t.Errorf("made again: %v, %s, was %s", made, again.Fingerprint, first.Fingerprint)
	}
	if runtime.GOOS == "windows" {
		// One entry, this user's: "PATH DOMAIN\user:(F)".
		out, err := exec.Command("icacls", path).Output()
		must(t, err)
		if n := strings.Count(string(out), ":("); n != 1 || !strings.Contains(string(out), ":(F)") {
			t.Errorf("%d have rights", n)
		}
	} else {
		info, err := os.Stat(path)
		must(t, err)
		if info.Mode().Perm() != 0o600 {
			t.Errorf("mode %v", info.Mode())
		}
		must(t, os.Chmod(path, 0o644))
		if _, _, err := LoadOrMake(path); err == nil {
			t.Error("a key everybody may read was taken")
		}
	}
	// Something else in the file: an error, and it stays.
	other := filepath.Join(t.TempDir(), "other")
	must(t, os.WriteFile(other, []byte("not a key"), 0o600))
	if _, _, err := LoadOrMake(other); err == nil {
		t.Error("taken for a key")
	}
	if data, _ := os.ReadFile(other); string(data) != "not a key" {
		t.Error("overwritten")
	}
}

// talk sends a text from a client to a server with this identity.
func talk(t *testing.T, id *Identity, client *tls.Config, text string) (string, error) {
	t.Helper()
	l, err := net.Listen("tcp4", "127.0.0.1:0")
	must(t, err)
	defer l.Close()
	got := make(chan string, 1)
	go func() {
		c, err := l.Accept()
		if err != nil {
			got <- ""
			return
		}
		b, _ := io.ReadAll(id.Server(c))
		c.Close()
		got <- string(b)
	}()
	c, err := tls.Dial("tcp4", l.Addr().String(), client)
	if err != nil {
		return <-got, err
	}
	_, err = c.Write([]byte(text))
	must(t, err)
	must(t, c.Close())
	return <-got, nil
}

func TestConnections(t *testing.T) {
	id, err := NewIdentity()
	must(t, err)
	other, err := NewIdentity()
	must(t, err)
	if got, err := talk(t, id, clientConfig(id.Fingerprint), "hello"); err != nil || got != "hello" {
		t.Errorf("%q %v", got, err)
	}
	if got, err := talk(t, id, clientConfig(other.Fingerprint), "hello"); err == nil || got != "" {
		t.Errorf("another key was taken: %q", got)
	}
	// Somebody who shows the server's certificate but hasn't its key.
	thief := *id
	thief.certificate.PrivateKey = other.certificate.PrivateKey
	if got, err := talk(t, &thief, clientConfig(id.Fingerprint), "hello"); err == nil || got != "" {
		t.Errorf("a certificate without its key was taken: %q", got)
	}
	old := clientConfig(id.Fingerprint)
	old.MinVersion, old.MaxVersion = tls.VersionTLS12, tls.VersionTLS12
	if _, err := talk(t, id, old, "hello"); err == nil {
		t.Error("TLS 1.2 was taken")
	}
	if bytes.Equal(id.Fingerprint[:], other.Fingerprint[:]) {
		t.Error("two keys are the same")
	}
}
