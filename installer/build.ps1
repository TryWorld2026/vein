param(
    [string]$Version = "0.1.1",
    [string]$Iscc = ""
)
$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    & blood build -o vein.exe
    if ($LASTEXITCODE -ne 0) { throw "blood build failed ($LASTEXITCODE)" }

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
    Write-Output "Built $(Join-Path $root "dist\Vein-Setup-$Version.exe")"
}
finally {
    Pop-Location
}
