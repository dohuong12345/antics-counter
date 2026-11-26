$ErrorActionPreference = "Stop"

if (-not $env:GEODE_SDK) {
    throw "GEODE_SDK is not set. Install Geode SDK v6.0.0 and set GEODE_SDK to its folder."
}

if (-not (Get-Command geode -ErrorAction SilentlyContinue)) {
    throw "Geode CLI was not found. Install the Geode CLI v4+ and reopen PowerShell."
}

geode build
if ($LASTEXITCODE -ne 0) {
    throw "Geode build failed with exit code $LASTEXITCODE"
}

Write-Host "Geode build command completed. Check the build folder for the .geode package."
