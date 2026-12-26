param([string]$BuildDir='build',[string]$Configuration='Release',[string]$Target='')
$ErrorActionPreference='Stop'
function Invoke-Native([string]$File,[string[]]$Arguments){& $File @Arguments;if($LASTEXITCODE -ne 0){throw "$File failed with exit code $LASTEXITCODE."}}
foreach($tool in @('cmake.exe','clang.exe','clang++.exe','ninja.exe')){if(-not(Get-Command $tool -ErrorAction SilentlyContinue)){throw "$tool is not available on PATH."}}
Invoke-Native 'cmake' @('-S','.','-B',$BuildDir,'-G','Ninja','-DCMAKE_C_COMPILER=clang','-DCMAKE_CXX_COMPILER=clang++',"-DCMAKE_BUILD_TYPE=$Configuration")
$buildArgs=@('--build',$BuildDir,'--parallel','2');if($Target){$buildArgs+=@('--target',$Target)};Invoke-Native 'cmake' $buildArgs
