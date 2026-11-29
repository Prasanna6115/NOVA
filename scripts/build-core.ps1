param(
    [switch]$RunTests
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake was not found. Install CMake and a C++17 compiler (for example, Visual Studio Build Tools with Desktop development with C++), then retry."
}

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw "C++ configure step failed." }
cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { throw "C++ build failed." }

if ($RunTests) {
    ctest --test-dir build -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "C++ unit checks failed." }
}

