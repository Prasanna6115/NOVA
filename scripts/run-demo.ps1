$ErrorActionPreference = "Stop"

$pythonPath = Join-Path (Get-Location) ".venv\Scripts\python.exe"
$corePath = Join-Path (Get-Location) "build\Release\nova-core.exe"
if (-not (Test-Path -LiteralPath $corePath)) {
    $corePath = Join-Path (Get-Location) "build\nova-core.exe"
}
if (-not (Test-Path -LiteralPath $pythonPath)) { throw "Run .\scripts\setup.ps1 first." }
if (-not (Test-Path -LiteralPath $corePath)) { throw "Run .\scripts\build-core.ps1 first." }

$logDir = Join-Path (Get-Location) "logs"
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$coreOut = Join-Path $logDir "core-demo.out.log"
$coreErr = Join-Path $logDir "core-demo.err.log"
$coreProcess = Start-Process -FilePath $corePath -WindowStyle Hidden -PassThru -RedirectStandardOutput $coreOut -RedirectStandardError $coreErr

try {
    $ready = $false
    for ($attempt = 0; $attempt -lt 30; $attempt++) {
        $coreProcess.Refresh()
        if ($coreProcess.HasExited) { throw "NOVA core stopped during startup. See logs\core-demo.err.log." }
        try {
            $probe = [System.Net.Sockets.TcpClient]::new()
            $probe.Connect("127.0.0.1", 8765)
            $probe.Close()
            $ready = $true
            break
        } catch {
            Start-Sleep -Milliseconds 150
        }
    }
    if (-not $ready) { throw "NOVA core did not start. See logs\core-demo.err.log." }
    & $pythonPath -m nova_voice --demo
    if ($LASTEXITCODE -ne 0) { throw "NOVA IPC demo did not complete successfully." }
} finally {
    if (-not $coreProcess.HasExited) {
        Stop-Process -Id $coreProcess.Id -Force
    }
    $coreProcess.WaitForExit()
}

