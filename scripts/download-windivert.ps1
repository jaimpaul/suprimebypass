# download-windivert.ps1
Write-Host "Downloading WinDivert SDK..." -ForegroundColor Green

$url = "https://github.com/basil00/Divert/releases/download/v2.2.0/windivert-2.2.0.zip"
$output = "windivert.zip"

Invoke-WebRequest -Uri $url -OutFile $output

Write-Host "Extracting..." -ForegroundColor Green
Expand-Archive -Path $output -DestinationPath "third_party" -Force

Remove-Item $output

Write-Host "WinDivert SDK downloaded to third_party/windivert" -ForegroundColor Green