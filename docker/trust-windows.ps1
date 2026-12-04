# One-time, administrator only: trust our CA on this PC and add the login hostname, so the WoW Forever
# client accepts the server.
#   powershell -File docker/trust-windows.ps1
#   powershell -File docker/trust-windows.ps1 -Remove    (undo)
param([switch]$Remove)
$ErrorActionPreference = 'Stop'
$root  = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$ca    = Join-Path $root 'docker\certs\ca.pem'
$hosts = "$env:SystemRoot\System32\drivers\etc\hosts"
$line  = '127.0.0.1 trinity.actual.battle.net'

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    $a = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"")
    if ($Remove) { $a += '-Remove' }
    Start-Process powershell.exe -Verb RunAs -Wait -ArgumentList $a
    exit
}

if ($Remove) {
    Get-ChildItem Cert:\LocalMachine\Root | Where-Object { $_.Subject -like '*WoW Forever Local CA*' } | Remove-Item -Force
    Set-Content $hosts (Get-Content $hosts | Where-Object { $_ -ne $line }) -Encoding ascii
    Write-Host 'Certificate and hosts line removed.'
    exit
}

if (-not (Test-Path $ca)) { throw "Missing $ca - run docker/scripts/make-certs.ps1 first" }
$cert = Import-Certificate -FilePath $ca -CertStoreLocation 'Cert:\LocalMachine\Root'
Write-Host ("CA installed: {0}" -f $cert.Thumbprint)

if ((Get-Content $hosts) -notcontains $line) {
    Add-Content $hosts $line -Encoding ascii
    Write-Host "hosts: added '$line'"
} else {
    Write-Host "hosts: '$line' already present"
}
Write-Host 'Done. Start the game through WoWForeverLauncher.exe (it injects the world key).'
