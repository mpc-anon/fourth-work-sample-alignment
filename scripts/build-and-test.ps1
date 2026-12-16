$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$docker = 'C:\Program Files\Docker\Docker\resources\bin\docker.exe'
Set-Location -LiteralPath $repo
New-Item -ItemType Directory -Force (Join-Path $repo 'results') | Out-Null
Start-Transcript -Path (Join-Path $repo ('results/build-test-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.log'))
try {
function Invoke-Docker { & $docker @args; if ($LASTEXITCODE -ne 0) { throw "Docker failed: $LASTEXITCODE" } }
Invoke-Docker build -t fourth-align:research .
New-Item -ItemType Directory -Force results | Out-Null
Invoke-Docker run --rm --mount "type=bind,source=$repo/results,target=/results" -e ALIGN_TEST_RECORDS=/results/correctness fourth-align:research -m unittest discover -s tests -v
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
Invoke-Docker run --rm --mount "type=bind,source=$repo/results,target=/results" fourth-align:research -m alignbench.suite --output "/results/correctness-$stamp" --parties 3 4 5 --sizes 8 --repetitions 1 --correctness-only
Invoke-Docker run --rm --mount "type=bind,source=$repo/results,target=/results" fourth-align:research -m alignbench.suite --output "/results/timing-$stamp" --parties 3 4 5 --sizes 16 64 256 --repetitions 3

} finally { Stop-Transcript }
