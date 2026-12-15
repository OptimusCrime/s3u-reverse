# Adds Windows Firewall rules for the game programs the checks start, so
# that Windows does not ask about each new one (it asks once per path).
# Incoming connections are allowed from this machine's local network only.
#
# Run in a PowerShell opened with "Run as administrator":
#   powershell -ExecutionPolicy Bypass -File tools\allow_firewall.ps1
# Options: -List shows the programs and changes nothing (no administrator
# needed); -Remove deletes the rules this script made, and no others.

param([switch]$List, [switch]$Remove)

$ErrorActionPreference = 'Stop'
$group = 's3re development'
$root = Split-Path -Parent $PSScriptRoot

$programs = @(Join-Path $root 'Settlers3Ultimate\S3.EXE')
foreach ($config in 'Debug', 'Release') {
    foreach ($copy in '', '-guest', '-guest2', '-guest3') {
        $programs += Join-Path $root "build\x86\bin\$config$copy\s3re_host.exe"
        $programs += Join-Path $root "build\x86-direct\bin\$config$copy\s3re.exe"
    }
}

if ($List) { $programs; return }

$identity = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
if (-not $identity.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host 'This needs a PowerShell opened with "Run as administrator".'
    exit 1
}

Get-NetFirewallRule -Group $group -ErrorAction SilentlyContinue | Remove-NetFirewallRule
if ($Remove) { Write-Host 'Rules removed.'; return }

foreach ($program in $programs) {
    foreach ($protocol in 'TCP', 'UDP') {
        New-NetFirewallRule -DisplayName "s3re: $($program.Substring($root.Length + 1)) ($protocol)" -Group $group `
            -Direction Inbound -Action Allow -Program $program -Protocol $protocol `
            -RemoteAddress LocalSubnet -Profile Any | Out-Null
    }
}
Write-Host "$($programs.Count) programs allowed (local network only)."
