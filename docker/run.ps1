<#
.SYNOPSIS
  Run a command inside the claudecodeclang image with the project mounted at /work.
.EXAMPLE
  .\docker\run.ps1 cmake --preset unit
  .\docker\run.ps1 versions
#>
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
docker run --rm -v "${root}:/work" -w /work claudecodeclang @args
exit $LASTEXITCODE
