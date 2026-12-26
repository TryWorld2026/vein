param(
    [string]$Version = "0.1.11",
    [string]$Iscc = ""
)
$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    & blood build -o vein.exe
    if ($LASTEXITCODE -ne 0) { throw "blood build failed ($LASTEXITCODE)" }

    & (Join-Path $PSScriptRoot "stamp-version.ps1") -Exe (Join-Path $root "vein.exe") -Version $Version

    $candidates = @(
        $Iscc,
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
        "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
        (Get-Command iscc.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -ErrorAction SilentlyContinue)
    ) | Where-Object { $_ -and (Test-Path $_) }

    if (-not $candidates) {
        throw "ISCC.exe not found. Install Inno Setup 6 or pass -Iscc <path>."
    }
    $compiler = $candidates | Select-Object -First 1
    & $compiler "/DMyAppVersion=$Version" (Join-Path $root "installer\vein.iss")
    if ($LASTEXITCODE -ne 0) { throw "ISCC failed ($LASTEXITCODE)" }

    $setup = Join-Path $root "dist\Vein-Setup-$Version.exe"
    $assets = @(
        @{ Path = (Join-Path $root "vein.exe"); Name = "vein.exe" },
        @{ Path = $setup; Name = "Vein-Setup-$Version.exe" }
    )
    $lines = foreach ($asset in $assets) {
        $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $asset.Path).Hash.ToLowerInvariant()
        "$hash  $($asset.Name)"
    }
    $sumPath = Join-Path $root "dist\SHA256SUMS.txt"
    [System.IO.File]::WriteAllText($sumPath, (($lines -join "`n") + "`n"), [System.Text.Encoding]::ASCII)
    Write-Output "Built $setup"
    Write-Output "Wrote $(Join-Path $root "dist\SHA256SUMS.txt")"
}
finally {
    Pop-Location
}
