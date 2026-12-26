param([Parameter(Mandatory=$true)][string]$Program,[Parameter(Mandatory=$true)][string]$Source,[Parameter(Mandatory=$true)][int]$ExpectedExit)
$ErrorActionPreference='Stop'
$start=[Diagnostics.ProcessStartInfo]::new();$start.FileName=(Resolve-Path -LiteralPath $Program).Path;$start.UseShellExecute=$false;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true;[void]$start.ArgumentList.Add($Source)
$p=[Diagnostics.Process]::new();$p.StartInfo=$start;[void]$p.Start();$outTask=$p.StandardOutput.ReadToEndAsync();$errTask=$p.StandardError.ReadToEndAsync();$p.WaitForExit()
$out=$outTask.GetAwaiter().GetResult();$err=$errTask.GetAwaiter().GetResult()
if($p.ExitCode -ne $ExpectedExit){throw ("Expected exit "+$ExpectedExit+", got "+$p.ExitCode+". stdout: "+$out+". stderr: "+$err)}
if($ExpectedExit -eq 1 -and $err -notmatch 'invalid\.e:[0-9]+:[0-9]+: error:'){throw ("Expected source-positioned diagnostic. stderr: "+$err)}
if($ExpectedExit -eq 2 -and $Source -notmatch '^-' -and $err -notmatch 'cannot open'){throw ("Expected file-open diagnostic. stderr: "+$err)}
