//go:build !windows

package secure

import (
	"fmt"
	"os"
)

// onlyForOwner: the file was made with mode 0600 already.
func onlyForOwner(path string) error { return os.Chmod(path, 0o600) }

func checkOwnerOnly(path string) error {
	info, err := os.Stat(path)
	if err != nil {
		return err
	}
	if mode := info.Mode().Perm(); mode&0o077 != 0 {
		return fmt.Errorf("others may read or change the key in %s (mode %04o): chmod 600 it, or delete it for a new key", path, mode)
	}
	return nil
}
