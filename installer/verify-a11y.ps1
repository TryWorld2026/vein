# Verifies the Windows UI Automation (UIA) accessibility contract of Vein end to end.
#
# What it checks against the real window (isolated %LOCALAPPDATA%, VEIN_LANG=en):
#   1. the window root exposes its title, and every Button has a non-empty accessible name;
#   2. the language button (UIA InvokePattern) flips the UI and the accessible names refresh live;
#   3. while a drive scan is running (busy state), the Overview "Subfolder MFT" toggle still
#      receives UIA Invoke and flips its label + persisted setting (regression guard for the
#      busy-state whitelist in App.act that once dropped Msg.ToggleSubMft);
#   4. Cancel scan stops the scan and the window closes cleanly.
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File installer\verify-a11y.ps1
#   powershell -ExecutionPolicy Bypass -File installer\verify-a11y.ps1 -Exe C:\path\to\vein.exe
# Exit codes: 0 pass, 1 failure, 2 setup error (missing exe, no window).

[CmdletBinding()]
param(
    [string]$Exe = "",
    [int]$TimeoutSec = 45,
    [switch]$KeepTemp
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

if ($Exe -eq "") {
    $Exe = Join-Path (Split-Path -Parent $PSScriptRoot) "vein.exe"
}
if (-not (Test-Path -LiteralPath $Exe)) {
    Write-Host "ERROR: Vein executable not found at $Exe. Build it first (installer\build.ps1 or blood build)." -ForegroundColor Red
    exit 2
}
$Exe = (Resolve-Path -LiteralPath $Exe).ProviderPath

$script:checks = 0
$script:failures = @()
$script:root = $null
$script:proc = $null
$script:tempRoot = ""

function Check {
    param([bool]$Condition, [string]$Message)
    $script:checks += 1
    if ($Condition) {
        Write-Host "  [ok]   $Message" -ForegroundColor Green
    } else {
        Write-Host "  [FAIL] $Message" -ForegroundColor Red
        $script:failures += $Message
    }
}

function Get-Buttons {
    param([System.Windows.Automation.AutomationElement]$Root)
    $out = @()
    if (-not $Root) { return $out }
    try {
        $cond = New-Object System.Windows.Automation.PropertyCondition(
            [System.Windows.Automation.AutomationElement]::ControlTypeProperty,
            [System.Windows.Automation.ControlType]::Button)
        $found = $Root.FindAll([System.Windows.Automation.TreeScope]::Descendants, $cond)
        foreach ($el in $found) {
            try {
                $out += [PSCustomObject]@{
                    Name = [string]$el.Current.Name
                    Enabled = [bool]$el.Current.IsEnabled
                    Element = $el
                }
            } catch { }
        }
    } catch { }
    return $out
}

function Wait-Button {
    param([string[]]$Names, [int]$Timeout = 15, [switch]$Absent)
    $deadline = (Get-Date).AddSeconds($Timeout)
    while ((Get-Date) -lt $deadline) {
        $hit = Get-Buttons $script:root | Where-Object { $Names -contains $_.Name } | Select-Object -First 1
        if ($Absent) {
            if (-not $hit) { return $true }
        } elseif ($hit) {
            return $hit
        }
        Start-Sleep -Milliseconds 150
    }
    if ($Absent) { return $false }
    return $null
}

function Invoke-Button {
    param($Button, [string]$What)
    if (-not $Button) {
        Check $false "button '$What' is present in the UIA tree"
        return $false
    }
    $pattern = $null
    if (-not $Button.Element.TryGetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern, [ref]$pattern)) {
        Check $false "button '$($Button.Name)' supports UIA InvokePattern"
        return $false
    }
    try {
        $pattern.Invoke()
        return $true
    } catch {
        Check $false "UIA Invoke on '$($Button.Name)' succeeded ($($_.Exception.Message))"
        return $false
    }
}

function Invoke-NamedButton {
    param([string[]]$Names, [int]$Timeout = 15)
    $btn = Wait-Button -Names $Names -Timeout $Timeout
    if (-not $btn) {
        Check $false "button $($Names -join ' / ') becomes available"
        return $false
    }
    return (Invoke-Button -Button $btn -What ($Names -join ' / '))
}

function Get-SettingsText {
    $path = Join-Path $script:tempRoot "Vein\settings.txt"
    if (-not (Test-Path -LiteralPath $path)) { return "" }
    try { return (Get-Content -LiteralPath $path -Raw -ErrorAction Stop) } catch { return "" }
}

Write-Host "Vein accessibility (UIA) verification" -ForegroundColor Cyan
Write-Host "  Exe: $Exe"

$script:tempRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("vein-a11y-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force -Path $script:tempRoot | Out-Null

$existing = Get-Process -Name "vein" -ErrorAction SilentlyContinue
if ($existing) {
    Write-Host "  Note: $($existing.Count) other vein.exe process(es) are running; this test uses the window it launches itself." -ForegroundColor Yellow
}

try {
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $Exe
    $psi.UseShellExecute = $false
    $psi.WorkingDirectory = $script:tempRoot
    # Isolated settings dir + deterministic English labels.
    $psi.EnvironmentVariables["LOCALAPPDATA"] = $script:tempRoot
    $psi.EnvironmentVariables["VEIN_LANG"] = "en"
    $script:proc = [System.Diagnostics.Process]::Start($psi)

    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    $hwnd = [IntPtr]::Zero
    while ((Get-Date) -lt $deadline) {
        if ($script:proc.HasExited) { break }
        $script:proc.Refresh()
        if ($script:proc.MainWindowHandle -ne [IntPtr]::Zero) { $hwnd = $script:proc.MainWindowHandle; break }
        Start-Sleep -Milliseconds 150
    }
    if ($hwnd -eq [IntPtr]::Zero) {
        Write-Host "ERROR: the Vein window did not appear within $TimeoutSec s (interactive desktop required)." -ForegroundColor Red
        exit 2
    }
    $script:root = [System.Windows.Automation.AutomationElement]::FromHandle($hwnd)

    # 1. Window root + accessible names.
    $title = [string]$script:root.Current.Name
    Check ($title -match "Vein") "window exposes its title '$title'"

    $langBtn = Wait-Button -Names @("中文") -Timeout 15
    Check ($null -ne $langBtn) "English overview shows the language button '中文'"
    if ($null -eq $langBtn) { throw "UI did not become ready" }

    # The a11y tree is rebuilt while the first scan streams progress text; give a transient
    # mid-update read a couple of retries before calling an unnamed button a defect.
    $buttons = @()
    $unnamed = @()
    $deadline = (Get-Date).AddSeconds(3)
    do {
        $buttons = Get-Buttons $script:root
        $unnamed = @($buttons | Where-Object { [string]::IsNullOrWhiteSpace($_.Name) })
        if ($unnamed.Count -eq 0) { break }
        Start-Sleep -Milliseconds 200
    } while ((Get-Date) -lt $deadline)
    $named = @($buttons | Where-Object { -not [string]::IsNullOrWhiteSpace($_.Name) })
    Check ($buttons.Count -ge 3) "overview exposes $($buttons.Count) buttons to UIA"
    Check ($unnamed.Count -eq 0) "every button has a non-empty accessible name ($($named.Count)/$($buttons.Count))"
    if ($unnamed.Count -gt 0) {
        $list = ($buttons | ForEach-Object { if ([string]::IsNullOrWhiteSpace($_.Name)) { '<unnamed>' } else { $_.Name } }) -join ' | '
        Write-Host "    buttons: $list" -ForegroundColor Yellow
        foreach ($u in $unnamed) {
            try {
                $r = $u.Element.Current.BoundingRectangle
                $parent = [System.Windows.Automation.TreeWalker]::ControlViewWalker.GetParent($u.Element)
                $pk = ""
                if ($parent) {
                    try { $pk = "$($parent.Current.ControlType.ProgrammaticName) name='$($parent.Current.Name)' id=$($parent.Current.AutomationId)" } catch { $pk = "<parent unavailable>" }
                }
                Write-Host ("    unnamed: enabled={0} offscreen={1} rect={2},{3} {4}x{5} parent=({6})" -f $u.Enabled, $u.Element.Current.IsOffscreen, [math]::Round($r.X), [math]::Round($r.Y), [math]::Round($r.Width), [math]::Round($r.Height), $pk) -ForegroundColor Yellow
            } catch { }
        }
    }

    # 2. Language switch through UIA Invoke; names must refresh on the same window.
    $switched = Invoke-Button -Button $langBtn -What "中文"
    if ($switched) {
        $enBtn = Wait-Button -Names @("EN") -Timeout 5
        Check ($null -ne $enBtn) "Invoke '中文' switches labels to Chinese live (button 'EN' appears)"
        $zhBrowse = Wait-Button -Names @("浏览") -Timeout 5
        Check ($null -ne $zhBrowse) "Chinese labels reach the UIA tree (button '浏览' appears)"
        if ($enBtn) {
            $back = Invoke-Button -Button $enBtn -What "EN"
            if ($back) {
                $zhBtn = Wait-Button -Names @("中文") -Timeout 5
                Check ($null -ne $zhBtn) "Invoke 'EN' switches labels back to English live (button '中文' appears)"
            }
        }
    }

    # 3. Busy-state regression: drive scan running, Overview toggle must still respond to UIA.
    $started = Invoke-NamedButton -Names @("Browse") -Timeout 10
    if ($started) {
        $cancelBtn = Wait-Button -Names @("Cancel scan") -Timeout 20
        Check ($null -ne $cancelBtn) "Invoke 'Browse' starts a drive scan ('Cancel scan' button appears)"
        if ($cancelBtn) {
            $onOverview = Invoke-NamedButton -Names @("Overview") -Timeout 10
            Check $onOverview "Invoke 'Overview' works while scanning"
            $mftBtn = Wait-Button -Names @("Subfolder MFT: Off", "Subfolder MFT: On") -Timeout 5
            Check ($null -ne $mftBtn) "Overview shows the 'Subfolder MFT' toggle during the scan"
            if ($mftBtn -and ($mftBtn.Name -eq "Subfolder MFT: Off")) {
                Check ($null -ne (Wait-Button -Names @("Cancel scan") -Timeout 1)) "scan is still running when the toggle is invoked"
                $toggled = Invoke-Button -Button $mftBtn -What "Subfolder MFT: Off"
                if ($toggled) {
                    $onBtn = Wait-Button -Names @("Subfolder MFT: On") -Timeout 5
                    Check ($null -ne $onBtn) "UIA Invoke flips 'Subfolder MFT: Off' to 'On' while busy"
                    Check ($null -ne (Wait-Button -Names @("Cancel scan") -Timeout 1)) "scan is still running right after the toggle"
                    if ($onBtn) {
                        $back = Invoke-Button -Button $onBtn -What "Subfolder MFT: On"
                        if ($back) {
                            $offBtn = Wait-Button -Names @("Subfolder MFT: Off") -Timeout 5
                            Check ($null -ne $offBtn) "UIA Invoke flips 'Subfolder MFT: On' back to 'Off' while busy"
                        }
                    }
                }
                $deadline = (Get-Date).AddSeconds(3)
                $settingsOk = $false
                while ((Get-Date) -lt $deadline) {
                    if ((Get-SettingsText) -match "sub_mft=0") { $settingsOk = $true; break }
                    Start-Sleep -Milliseconds 150
                }
                Check $settingsOk "Subfolder MFT choice persists to the isolated settings.txt (sub_mft=0)"
            } else {
                Check $false "Subfolder MFT starts from 'Off' in a clean profile"
            }
            # 4. Cancel the scan and close.
            $cancelled = Invoke-NamedButton -Names @("Cancel scan") -Timeout 5
            if ($cancelled) {
                $gone = Wait-Button -Names @("Cancel scan") -Absent -Timeout 15
                Check $gone "Invoke 'Cancel scan' stops the scan ('Cancel scan' disappears)"
            }
        }
    }

    $closed = $false
    try {
        if (-not $script:proc.HasExited) {
            [void]$script:proc.CloseMainWindow()
            # A background update check can hold the worker join on slow networks (WinHTTP timeouts add up to
            # resolve 10 s + connect 10 s + send 20 s + receive 30 s, plus per-address retries on multi-homed hosts).
            $closed = $script:proc.WaitForExit(120000)
            if (-not $closed) { $script:proc.Kill() }
        } else { $closed = $true }
    } catch { }
    Check $closed "window closes cleanly"
} catch {
    Write-Host "  [FAIL] unexpected error: $($_.Exception.Message)" -ForegroundColor Red
    $script:failures += $_.Exception.Message
} finally {
    try { if ($script:proc -and -not $script:proc.HasExited) { $script:proc.Kill(); $script:proc.WaitForExit(3000) | Out-Null } } catch { }
    if (-not $KeepTemp) {
        try { Remove-Item -Recurse -Force -LiteralPath $script:tempRoot -ErrorAction SilentlyContinue } catch { }
    } else {
        Write-Host "  temp kept: $($script:tempRoot)"
    }
}

Write-Host ""
if ($script:failures.Count -gt 0) {
    Write-Host "FAIL: $($script:failures.Count) of $($script:checks) checks failed:" -ForegroundColor Red
    foreach ($f in $script:failures) { Write-Host "  - $f" -ForegroundColor Red }
    exit 1
}
Write-Host "PASS: $($script:checks) accessibility checks passed." -ForegroundColor Green
exit 0
