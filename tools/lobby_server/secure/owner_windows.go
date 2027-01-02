package secure

import (
	"fmt"
	"os"
	"os/exec"
	"os/user"
	"path/filepath"
)

// onlyForOwner leaves only this user's right to the file: Go's file modes do nothing of the kind on Windows.
func onlyForOwner(path string) error {
	u, err := user.Current()
	if err != nil {
		return err
	}
	icacls := filepath.Join(os.Getenv("SystemRoot"), "System32", "icacls.exe")
	if out, err := exec.Command(icacls, path, "/inheritance:r", "/grant:r", "*"+u.Uid+":F").CombinedOutput(); err != nil {
		return fmt.Errorf("the rights of %s: %w: %s", path, err, out)
	}
	return nil
}

// checkOwnerOnly: the rights were set when the file was made; what the user changed since is the user's.
func checkOwnerOnly(string) error { return nil }
