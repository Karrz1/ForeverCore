# Windows: the same as fetch-db.sh, but inside a throwaway container — nothing but Docker is needed.
#   powershell -File docker/scripts/fetch-db.ps1
param(
    [string]$UpstreamRepo = 'Karrz1/ForeverCore',
    [string]$UpstreamRef  = 'forever-bots'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path

Write-Host 'Downloading databases and schemas into docker/db/init (curl + p7zip in alpine)...' -ForegroundColor Cyan
docker run --rm `
    -v "${root}:/work" -w /work `
    -e UPSTREAM_REPO=$UpstreamRepo -e UPSTREAM_REF=$UpstreamRef `
    alpine:3.20 `
    sh -c 'apk add --no-cache curl p7zip >/dev/null && sh docker/scripts/fetch-db.sh'
if ($LASTEXITCODE -ne 0) { throw "fetch-db failed (exit $LASTEXITCODE)" }

Get-ChildItem (Join-Path $root 'docker\db\init') | Select-Object Name, @{n='MB';e={[math]::Round($_.Length/1MB,1)}} | Format-Table -AutoSize
Write-Host 'Done. Next: docker compose up -d' -ForegroundColor Green
