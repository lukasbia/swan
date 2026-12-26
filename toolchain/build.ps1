param([string]$BuildDir='build',[string]$Configuration='Release',[string]$Target='',[string[]]$Targets=@(),[switch]$Sanitizers)
$ErrorActionPreference='Stop'
function Invoke-Native([string]$File,[string[]]$Arguments){& $File @Arguments;if($LASTEXITCODE -ne 0){throw "$File failed with exit code $LASTEXITCODE."}}
foreach($tool in @('cmake.exe','clang.exe','clang++.exe')){if(-not(Get-Command $tool -ErrorAction SilentlyContinue)){throw "$tool is not available on PATH."}}
if(-not(Get-Command 'ninja.exe' -ErrorAction SilentlyContinue)){
    if(-not(Get-Command 'python.exe' -ErrorAction SilentlyContinue)){throw 'Ninja is missing and Python is unavailable to install it.'}
    & python -m pip install --user ninja
    if($LASTEXITCODE -ne 0){throw 'Could not install Ninja with pip.'}
    $pythonScripts=& python -c "import sysconfig; print(sysconfig.get_path('scripts', 'nt_user'))"
    if(-not $pythonScripts -or -not(Test-Path (Join-Path $pythonScripts 'ninja.exe'))){throw 'Ninja installation did not create ninja.exe.'}
    $env:Path="$pythonScripts;$env:Path"
}
$configureArgs=@('-S','.','-B',$BuildDir,'-G','Ninja','-DCMAKE_C_COMPILER=clang','-DCMAKE_CXX_COMPILER=clang++',"-DCMAKE_BUILD_TYPE=$Configuration');if($Sanitizers){$configureArgs+='-DELANG_ENABLE_RUNTIME_SANITIZERS=ON'};Invoke-Native 'cmake' $configureArgs
$buildArgs=@('--build',$BuildDir,'--parallel','2');if($Target){$buildArgs+=@('--target',$Target)}elseif($Targets.Count -gt 0){$buildArgs+=@('--target')+$Targets};Invoke-Native 'cmake' $buildArgs
