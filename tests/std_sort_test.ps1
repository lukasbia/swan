param([Parameter(Mandatory=$true)][string]$Program,[Parameter(Mandatory=$true)][string]$Source,[Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference='Stop'
& $Program -O2 $Source -o $Output
if($LASTEXITCODE -ne 0){throw "Sort example failed to compile (exit $LASTEXITCODE)."}
$p=Start-Process -FilePath $Output -NoNewWindow -PassThru -Wait
if($p.ExitCode -ne 0){throw "Sort runtime test failed (exit $($p.ExitCode))."}
