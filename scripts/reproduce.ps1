param(
    [ValidateSet('Quick','Tests','Ablation','All')][string]$Stage = 'Quick',
    [switch]$SkipBuild,
    [string]$Image = 'fourth-align:research'
)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
Set-Location -LiteralPath $repo
$docker = (Get-Command docker -ErrorAction Stop).Source
function Invoke-Docker { & $docker @args; if ($LASTEXITCODE -ne 0) { throw "Docker command failed with exit code $LASTEXITCODE" } }
$engine = & $docker version --format '{{.Server.Os}}'
if ($LASTEXITCODE -ne 0 -or $engine.Trim() -ne 'linux') { throw 'Start a reachable Linux Docker engine before running this script.' }
New-Item -ItemType Directory -Force results | Out-Null
$runName = 'reader-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + ([guid]::NewGuid().ToString('N').Substring(0,6))
$mount = "type=bind,source=$repo/results,target=/results"
Start-Transcript -Path (Join-Path $repo "results/$runName.log")
try {
    if (-not $SkipBuild) { Invoke-Docker build -t $Image . }
    if ($Stage -in 'Quick','All') { Invoke-Docker run --rm --mount $mount $Image scripts/reader_check.py --output "/results/$runName/quick" }
    if ($Stage -in 'Tests','All') { Invoke-Docker run --rm --mount $mount -e "ALIGN_TEST_RECORDS=/results/$runName/correctness" $Image -m unittest discover -s tests -v }
    if ($Stage -in 'Ablation','All') { Invoke-Docker run --rm --mount $mount $Image -m alignbench.ablation --output "/results/$runName/ablation" --parties 3 5 8 --sizes 64 256 1024 --repetitions 5 }
    Invoke-Docker run --rm --mount $mount $Image scripts/verify_evidence.py "/results/$runName" --output "/results/$runName/verification.json"
    Write-Output "Verified records: $repo/results/$runName"
} finally { Stop-Transcript }
