param([Parameter(Mandatory=$true)][string]$Program,[Parameter(Mandatory=$true)][string]$Source,[Parameter(Mandatory=$true)][string]$Output,[Parameter(Mandatory=$true)][string]$Stdlib)
$ErrorActionPreference='Stop'
& $Program -I $Stdlib $Source -o $Output
if($LASTEXITCODE -ne 0){throw "e UI example failed to compile/link (exit $LASTEXITCODE)."}
$env:SWAN_RUNTIME_CAPABILITIES='ui'
& $Output
if($LASTEXITCODE -ne 0){throw "e UI example failed at runtime (exit $LASTEXITCODE)."}
