# Starts the Fritzing built in this folder.
# Usage: .\run.ps1 [sketch file]
param([string]$Sketch)

$dir = Join-Path $PSScriptRoot 'release64'
$exe = Join-Path $dir 'Fritzing.exe'
if (-not (Test-Path $exe)) {
    Write-Host 'Fritzing.exe was not found. Build it first with build\build.bat.'
    exit 1
}

$options = @{ FilePath = $exe; WorkingDirectory = $dir }
if ($Sketch) {
    $file = Resolve-Path -LiteralPath $Sketch -ErrorAction Stop
    $options.ArgumentList = '"' + $file.ProviderPath + '"'
}
Start-Process @options
Write-Host 'Fritzing is starting. It can take a few seconds to open.'
