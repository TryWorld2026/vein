# Compares NTFS MFT scans against the Win32 directory walker on the same volume.
# Usage (run in an elevated PowerShell for the real MFT path):
#   powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -Root C:\
#   powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -Root C:\ -Strict
#   powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -Root C:\Users\me\src -Strict
# Non-elevated smoke check of the CLI and fallback contract:
#   powershell -ExecutionPolicy Bypass -File installer\verify-mft.ps1 -SkipAdminCheck -Runs 1

[CmdletBinding()]
param(
    [string]$Root = "",
    [string]$Exe = "",
    [int]$Runs = 2,
    [double]$RelTolerance = 0.01,
    # Raw MFT vs live walker differ ~0.16% on a busy Windows volume (root $MFT record, $Extend metadata, live churn).
    [double]$CountToleranceRatio = 0.003,
    [int]$ItemTolerance = -1,
    [switch]$Strict,
    [switch]$SkipAdminCheck,
    [string]$ReportJson = ""
)

$ErrorActionPreference = "Stop"

if ($Exe -eq "") {
    $Exe = Join-Path (Split-Path -Parent $PSScriptRoot) "vein.exe"
}
if (-not (Test-Path -LiteralPath $Exe)) {
    Write-Host "ERROR: Vein executable not found at $Exe. Build it first (installer\build.ps1 or blood build --release)." -ForegroundColor Red
    exit 1
}
$Exe = (Resolve-Path -LiteralPath $Exe).ProviderPath

if ($Root -eq "") { $Root = $env:SystemDrive + "\" }

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
$isAdmin = $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)

if (-not $isAdmin -and -not $SkipAdminCheck) {
    Write-Host "ERROR: Reading NTFS `$MFT directly requires an elevated token (current shell is not Administrator)." -ForegroundColor Yellow
    Write-Host "Re-open PowerShell as Administrator and run:" -ForegroundColor Yellow
    Write-Host "  powershell -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Root $Root" -ForegroundColor Yellow
    Write-Host "Or pass -SkipAdminCheck to verify walker-vs-walker CLI fallback behavior only." -ForegroundColor Yellow
    exit 2
}

function Invoke-VeinScan {
    param([bool]$Walker, [int]$Index)
    $modeArgs = if ($Walker) { @("--walker") } else { @("--mft") }
    $allArgs = @("--scan", $Root, "--json") + $modeArgs
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    # vein.exe is GUI-subsystem: PowerShell `&` redirection can return empty output and unset $LASTEXITCODE.
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Exe
    $argLine = ($allArgs | ForEach-Object {
        if ($_ -match '[\s"]') { '"' + (($_ -replace '(\\+)$', '$1$1') -replace '"', '\"') + '"' } else { $_ }
    }) -join ' '
    $psi.Arguments = $argLine
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8
    $psi.StandardErrorEncoding = [System.Text.Encoding]::UTF8
    $proc = [System.Diagnostics.Process]::Start($psi)
    $text = $proc.StandardOutput.ReadToEnd().Trim()
    $errText = $proc.StandardError.ReadToEnd()
    $proc.WaitForExit()
    $sw.Stop()
    $code = $proc.ExitCode
    if ($code -ne 0) {
        throw "vein scan failed (exit $code, walker=$Walker run=$Index): $errText $text"
    }
    $data = $text | ConvertFrom-Json
    return [PSCustomObject]@{
        Data = $data
        Ms = [math]::Round($sw.Elapsed.TotalMilliseconds, 1)
        Walker = $Walker
        Run = $Index
    }
}

function Test-Near {
    param([double]$A, [double]$B, [double]$Rel)
    $scale = [math]::Max([math]::Abs($A), [math]::Abs($B))
    if ($scale -eq 0) { return $true }
    return ([math]::Abs($A - $B) / $scale -le $Rel)
}

function Get-ItemsMap {
    param($Items)
    $map = @{}
    foreach ($it in $Items) { $map[[string]$it.path] = [double]$it.bytes }
    return $map
}

Write-Host "Vein MFT verification" -ForegroundColor Cyan
Write-Host "  Exe:  $Exe"
Write-Host "  Root: $Root"
Write-Host "  Runs: $Runs (admin=$isAdmin, strict=$Strict)"

$mftRuns = @()
$walkerRuns = @()

for ($i = 1; $i -le $Runs; $i++) {
    if (-not $SkipAdminCheck) {
        $m = Invoke-VeinScan -Walker $false -Index $i
        if ($m.Data.mode -ne "mft") {
            Write-Host "FAIL: expected mode 'mft' from normal scan, but got '$($m.Data.mode)' (MFT silently fell back to walker)." -ForegroundColor Red
            exit 1
        }
        $mftRuns += $m
        Write-Host ("  [MFT]    run {0}: {1} ms, {2} files, {3} folders, {4} bytes, {5} items" -f $i, $m.Ms, $m.Data.files, $m.Data.folders, $m.Data.bytes, $m.Data.items.Count)
    }
    $w = Invoke-VeinScan -Walker $true -Index $i
    if ($w.Data.mode -ne "walker") {
        Write-Host "FAIL: expected mode 'walker' from --walker scan, but got '$($w.Data.mode)'." -ForegroundColor Red
        exit 1
    }
    $walkerRuns += $w
    Write-Host ("  [Walker] run {0}: {1} ms, {2} files, {3} folders, {4} bytes, {5} items" -f $i, $w.Ms, $w.Data.files, $w.Data.folders, $w.Data.bytes, $w.Data.items.Count)
}

$refRun = $walkerRuns[-1]
$cmpRun = if ($SkipAdminCheck) { $mftRuns = $walkerRuns; $walkerRuns[0] } else { $mftRuns[-1] }
$cmp = $cmpRun.Data

$failures = @()
foreach ($field in @("files", "folders")) {
    $a = [double]$cmp.$field
    $b = [double]$refRun.Data.$field
    $tol = [math]::Max($CountToleranceRatio * [math]::Max($a, $b), 0)
    if ([math]::Abs($a - $b) -gt $tol) { $failures += "$field differs: scan=$a vs walker=$b (allowed ratio $CountToleranceRatio)" }
}
# MFT reads the raw volume and bypasses per-directory ACL denials, so `denied` naturally differs.
$da = [double]$cmp.denied; $db = [double]$refRun.Data.denied
$deniedTol = [math]::Max($CountToleranceRatio * [math]::Max($da, $db), 128)
if ([math]::Abs($da - $db) -gt $deniedTol) { $failures += "denied differs: scan=$da vs walker=$db (allowed $deniedTol)" }

foreach ($field in @("bytes", "bloat")) {
    if (-not (Test-Near ([double]$cmp.$field) ([double]$refRun.Data.$field) $RelTolerance)) {
        $failures += "$field differs beyond $RelTolerance relative tolerance: scan=$($cmp.$field) vs walker=$($refRun.Data.$field)"
    }
}

$itemTol = $ItemTolerance
if ($itemTol -lt 0) {
    $itemTol = if ($Strict) { 0 } else { [math]::Max(5, [int][math]::Ceiling(0.005 * $refRun.Data.items.Count)) }
}
$mapA = Get-ItemsMap $cmp.items
$mapB = Get-ItemsMap $refRun.Data.items
$missing = @()
$extra = @()
$sizeDiff = @()
foreach ($k in $mapB.Keys) {
    if (-not $mapA.ContainsKey($k)) { $missing += $k }
    elseif (-not (Test-Near $mapA[$k] $mapB[$k] $RelTolerance)) { $sizeDiff += $k }
}
foreach ($k in $mapA.Keys) {
    if (-not $mapB.ContainsKey($k)) { $extra += $k }
}
if ($missing.Count -gt $itemTol) {
    $s = ($missing | Select-Object -First 5) -join '; '
    $failures += "missing $($missing.Count) cleanup items vs walker (allowed $itemTol); samples: $s"
}
if ($extra.Count -gt $itemTol) {
    $s = ($extra | Select-Object -First 5) -join '; '
    $failures += "extra $($extra.Count) cleanup items vs walker (allowed $itemTol); samples: $s"
}
if ($sizeDiff.Count -gt $itemTol) {
    $s = ($sizeDiff | Select-Object -First 5) -join '; '
    $failures += "$($sizeDiff.Count) cleanup items changed size beyond $RelTolerance; samples: $s"
}

$mftAvg = if ($mftRuns.Count -gt 0) { ($mftRuns | Measure-Object -Property Ms -Average).Average } else { 0 }
$walkerAvg = ($walkerRuns | Measure-Object -Property Ms -Average).Average
$speedup = if ($mftAvg -gt 0) { $walkerAvg / $mftAvg } else { 0 }

Write-Host ""
Write-Host ("Comparison ({0}):" -f $(if ($SkipAdminCheck) { "walker vs walker" } else { "MFT vs walker" }))
$rows = @(
    [PSCustomObject]@{ Metric = "files";        Scan = $cmp.files;        Walker = $refRun.Data.files }
    [PSCustomObject]@{ Metric = "folders";      Scan = $cmp.folders;      Walker = $refRun.Data.folders }
    [PSCustomObject]@{ Metric = "bytes";        Scan = $cmp.bytes;        Walker = $refRun.Data.bytes }
    [PSCustomObject]@{ Metric = "bloat";        Scan = $cmp.bloat;        Walker = $refRun.Data.bloat }
    [PSCustomObject]@{ Metric = "items";        Scan = $cmp.items.Count;  Walker = $refRun.Data.items.Count }
    [PSCustomObject]@{ Metric = "avg wall ms";  Scan = [math]::Round($mftAvg, 1); Walker = [math]::Round($walkerAvg, 1) }
)
$rows | Format-Table -AutoSize | Out-String | Write-Host

if ($ReportJson -ne "") {
    $report = [PSCustomObject]@{
        root = $Root
        strict = [bool]$Strict
        skipAdminCheck = [bool]$SkipAdminCheck
        passed = ($failures.Count -eq 0)
        scanAvgMs = $mftAvg
        walkerAvgMs = $walkerAvg
        speedup = [math]::Round($speedup, 2)
        failures = $failures
        missingItems = $missing.Count
        extraItems = $extra.Count
        sizeDiffItems = $sizeDiff.Count
    }
    $dir = Split-Path -Parent $ReportJson
    if ($dir -and -not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
    $report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $ReportJson -Encoding UTF8
}

if ($failures.Count -gt 0) {
    Write-Host "FAIL:" -ForegroundColor Red
    foreach ($f in $failures) { Write-Host "  - $f" -ForegroundColor Red }
    exit 1
}

Write-Host ("PASS: results agree within tolerance. Average speedup: {0:N2}x ({1:N0} ms vs {2:N0} ms)." -f $speedup, $mftAvg, $walkerAvg) -ForegroundColor Green
exit 0
