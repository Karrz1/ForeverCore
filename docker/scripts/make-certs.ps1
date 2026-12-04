# Windows: issues the certificates into docker/certs through a throwaway alpine container (openssl inside).
#   powershell -File docker/scripts/make-certs.ps1
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$certs = Join-Path $root 'docker\certs'
New-Item -ItemType Directory -Force $certs | Out-Null

docker run --rm `
    -v "${certs}:/certs" `
    -v "${PSScriptRoot}:/scripts:ro" `
    -e OUT=/certs `
    alpine:3.20 `
    sh -c 'apk add --no-cache openssl >/dev/null && sh /scripts/make-certs.sh'
if ($LASTEXITCODE -ne 0) { throw "make-certs failed (exit $LASTEXITCODE)" }

Get-ChildItem $certs | Select-Object Name, Length | Format-Table -AutoSize
Write-Host 'Done. Now once as administrator: powershell -File docker/trust-windows.ps1' -ForegroundColor Green
