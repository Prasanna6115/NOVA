param(
    [switch]$WithVoicePackages
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command py.exe -ErrorAction SilentlyContinue)) {
    throw "Python Launcher for Windows was not found. Install Python 3.11 and enable the py launcher, then run this script again."
}

py -3.11 --version
if ($LASTEXITCODE -ne 0) {
    throw "Python 3.11 was not found. Install Python 3.11 before continuing."
}

if (-not (Test-Path -LiteralPath ".venv\Scripts\python.exe")) {
    py -3.11 -m venv .venv
    if ($LASTEXITCODE -ne 0) { throw "Could not create the virtual environment." }
}

$pythonPath = Join-Path (Get-Location) ".venv\Scripts\python.exe"
& $pythonPath -m pip install --upgrade pip
if ($LASTEXITCODE -ne 0) { throw "Could not update pip." }
& $pythonPath -m pip install -e .
if ($LASTEXITCODE -ne 0) { throw "Could not install NOVA's Python package." }

if ($WithVoicePackages) {
    & $pythonPath -m pip install -e ".[voice]"
    if ($LASTEXITCODE -ne 0) { throw "Could not install optional microphone and model packages." }
}

if (-not (Test-Path -LiteralPath "config\nova.json")) {
    Copy-Item -LiteralPath "config\nova.example.json" -Destination "config\nova.json"
}

Write-Host "NOVA Python setup is ready. No model weights or wake-word model were downloaded."
if (-not $WithVoicePackages) {
    Write-Host "For microphone and speech models, run: .\scripts\setup.ps1 -WithVoicePackages"
}

