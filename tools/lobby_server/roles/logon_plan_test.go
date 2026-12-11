package roles

import "testing"

func TestLogonPlan(t *testing.T) {
	plan, err := ParseLogonPlan("hold, version,no-servers,refuse:3")
	if err != nil {
		t.Fatal(err)
	}
	want := []string{LogonHold, LogonVersion, LogonNoServers, "refuse:3", LogonOK, LogonOK}
	for i, w := range want {
		if got := plan.Start(); got != w {
			t.Fatalf("attempt %d: %q, want %q", i, got, w)
		}
		if got := plan.Current(); got != w {
			t.Fatalf("attempt %d: current %q, want %q", i, got, w)
		}
	}
	if RefuseCode("refuse:3") != 3 || RefuseCode(LogonOK) != 0 {
		t.Fatal("RefuseCode")
	}
	for _, bad := range []string{"refuse:7", "refuse:102", "refuse:x", "later"} {
		if _, err := ParseLogonPlan(bad); err == nil {
			t.Fatalf("%q accepted", bad)
		}
	}
	var none *LogonPlan
	if none.Start() != LogonOK || none.Current() != LogonOK {
		t.Fatal("nil plan")
	}
}
