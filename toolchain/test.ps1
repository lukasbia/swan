param([string]$BuildDir='build',[string]$Filter='',[switch]$Exclude)
$ErrorActionPreference='Stop'
if(-not(Test-Path (Join-Path $BuildDir 'CTestTestfile.cmake'))){throw "CTest configuration not found in $BuildDir. Run toolchain/build.ps1 first."}
$ctestArgs=@('--test-dir',$BuildDir,'--output-on-failure');if($Filter){if($Exclude){$ctestArgs+=@('-E',$Filter)}else{$ctestArgs+=@('-R',$Filter)}}
& ctest @ctestArgs;if($LASTEXITCODE -ne 0){throw "CTest failed with exit code $LASTEXITCODE."}
