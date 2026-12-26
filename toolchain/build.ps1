param(
    [string]$BuildDir = 'build',
    [string]$Configuration = 'Release',
    [string]$Target = '',
    [string[]]$Targets = @(),
    [switch]$Sanitizers
)

$ErrorActionPreference = 'Stop'

function Invoke-Native {
    param(
        [Parameter(Mandatory)][string]$File,
        [Parameter(Mandatory)][string[]]$Arguments
    )

    & $File @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$File failed with exit code $LASTEXITCODE."
    }
}

foreach ($tool in @('cmake.exe', 'clang.exe', 'clang++.exe')) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "$tool is not available on PATH."
    }
}

if (-not (Get-Command 'ninja.exe' -ErrorAction SilentlyContinue)) {
    if (-not (Get-Command 'python.exe' -ErrorAction SilentlyContinue)) {
        throw 'Ninja is missing and Python is unavailable to install it.'
    }

    Invoke-Native 'python' @('-m', 'pip', 'install', '--user', 'ninja')
    $pythonScripts = & python -c "import sysconfig; print(sysconfig.get_path('scripts', 'nt_user'))"
    if ($LASTEXITCODE -ne 0 -or -not $pythonScripts) {
        throw 'Could not locate the Python user scripts directory.'
    }

    $ninjaPath = Join-Path $pythonScripts 'ninja.exe'
    if (-not (Test-Path $ninjaPath)) {
        throw "Ninja installation did not create $ninjaPath."
    }

    $env:Path = "$pythonScripts;$env:Path"
}

$configureArgs = @(
    '-S', '.',
    '-B', $BuildDir,
    '-G', 'Ninja',
    '-DCMAKE_C_COMPILER=clang',
    '-DCMAKE_CXX_COMPILER=clang++',
    "-DCMAKE_BUILD_TYPE=$Configuration"
)

if ($Sanitizers) {
    $configureArgs += '-DELANG_ENABLE_RUNTIME_SANITIZERS=ON'
}

Invoke-Native 'cmake' $configureArgs

$buildArgs = @('--build', $BuildDir, '--parallel', '2')
if ($Target) {
    $buildArgs += @('--target', $Target)
}
elseif ($Targets.Count -gt 0) {
    $buildArgs += '--target'
    $buildArgs += $Targets
}

Invoke-Native 'cmake' $buildArgs
