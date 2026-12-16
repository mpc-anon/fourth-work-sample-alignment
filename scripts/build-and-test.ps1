$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'reproduce.ps1') -Stage All @args
