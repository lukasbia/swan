param([Parameter(Mandatory=$true)][string]$Program,[string[]]$ArgumentList=@(),[int]$ExpectedExitCode=0,[int]$TimeoutSeconds=0)
$ErrorActionPreference='Stop'
if(-not(Test-Path -LiteralPath $Program)){throw "Test executable not found: $Program"}
$start=[Diagnostics.ProcessStartInfo]::new();$start.FileName=(Resolve-Path -LiteralPath $Program).Path;$start.UseShellExecute=$false;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
foreach($argument in $ArgumentList){[void]$start.ArgumentList.Add($argument)}
$p=[Diagnostics.Process]::new();$p.StartInfo=$start;[void]$p.Start();$outTask=$p.StandardOutput.ReadToEndAsync();$errTask=$p.StandardError.ReadToEndAsync()
if($TimeoutSeconds -gt 0){if(-not $p.WaitForExit($TimeoutSeconds*1000)){$p.Kill($true);throw "Test timed out: $Program"}}else{$p.WaitForExit()}
$out=$outTask.GetAwaiter().GetResult();$err=$errTask.GetAwaiter().GetResult();if($out){Write-Output $out};if($err){[Console]::Error.WriteLine($err)}
if($p.ExitCode -ne $ExpectedExitCode){throw "Expected exit $ExpectedExitCode, got $($p.ExitCode): $Program"}
