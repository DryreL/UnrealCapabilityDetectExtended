# Runs the CapabilityDetect automation tests; each retry runs only the tests that failed.
# Build the Editor target first.
param(
	[string]$EngineDir = 'D:\Program Files\Epic Games\UE_5.9',
	[int]$MaxAttempts = 3
)

$Project = Join-Path $PSScriptRoot 'CapabilityDetectDemo.uproject'
$Filter = 'CapabilityDetect.'

for ($Attempt = 1; $Attempt -le $MaxAttempts; $Attempt++) {
	$Report = Join-Path $PSScriptRoot "Saved\TestReport\$Attempt"
	Remove-Item $Report -Recurse -Force -ErrorAction SilentlyContinue

	Write-Host "Attempt ${Attempt}: $Filter"
	& "$EngineDir\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project `
		"-ExecCmds=Automation RunTests $Filter;Quit" '-TestExit=Automation Test Queue Empty' `
		"-ReportExportPath=$Report" -unattended -nopause -nosplash -RenderOffscreen -log | Out-Null

	if (-not (Test-Path "$Report\index.json")) { throw "No test report at $Report" }
	$Tests = (Get-Content "$Report\index.json" -Raw | ConvertFrom-Json).tests
	if (-not $Tests) { throw 'No tests were run' }
	$Tests | ForEach-Object { Write-Host ("  {0,-8} {1}" -f $_.state, $_.fullTestPath) }

	$Failed = @($Tests | Where-Object state -ne 'Success')
	if (-not $Failed) { Write-Host 'All tests passed.'; exit 0 }
	$Failed.entries.event | Where-Object type -eq 'Error' | ForEach-Object { Write-Host "  ! $($_.message)" }
	$Filter = ($Failed.fullTestPath) -join '+'
}
Write-Host "Still failing: $Filter"
exit 1
