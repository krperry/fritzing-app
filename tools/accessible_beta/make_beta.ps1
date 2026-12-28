# Makes an installer for testers, from the Fritzing already built in release64.
# Usage: tools\accessible_beta\make_beta.ps1 -Version beta1
param([Parameter(Mandatory)][ValidatePattern('^[\w.-]+$')][string]$Version)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$built = "$root\release64"
$parts = (Resolve-Path "$root\..\fritzing-parts").Path
$out = "$root\build\beta"
$stage = "$out\stage"
$iscc = @('C:\tools\Inno Setup 6', "${env:ProgramFiles(x86)}\Inno Setup 6", "$env:LOCALAPPDATA\Programs\Inno Setup 6") |
    ForEach-Object { "$_\ISCC.exe" } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 was not found.' }
$qt = if ($env:QT_ROOT) { $env:QT_ROOT } else { 'C:\Qt' }
$lrelease = "$qt\6.8.3\msvc2022_64\bin\lrelease.exe"
if (-not (Test-Path $lrelease)) { throw 'lrelease.exe from Qt was not found.' }
$crt = Get-ChildItem "$env:ProgramFiles\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT" | Select-Object -Last 1
if (-not $crt) { throw 'The Visual C++ runtime files were not found.' }

if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory $stage | Out-Null

# The program, without the compiler's leftovers and the test files
Copy-Item "$built\Fritzing.exe" $stage
Get-ChildItem "$built\*.dll" -Exclude Qt6Test.dll | Copy-Item -Destination $stage
foreach ($folder in 'generic', 'iconengines', 'imageformats', 'networkinformation', 'ngspice', 'platforms', 'styles', 'tls') {
    Copy-Item "$built\$folder" $stage -Recurse
}
New-Item -ItemType Directory "$stage\sqldrivers" | Out-Null
Copy-Item "$built\sqldrivers\qsqlite.dll" "$stage\sqldrivers"
Remove-Item "$stage\platforms\qoffscreen.dll" -ErrorAction Ignore
Copy-Item "$($crt.FullName)\*.dll" $stage

Copy-Item "$root\sketches", "$root\help" $stage -Recurse
New-Item -ItemType Directory "$stage\translations" | Out-Null
Get-ChildItem "$root\translations\*.ts" | ForEach-Object {
    & $lrelease -silent -removeidentical $_.FullName -qm "$stage\translations\$($_.BaseName).qm"
}
Copy-Item "$root\LICENSE*", "$root\license-openssl-ssleay.txt", "$PSScriptRoot\README.txt", "$root\tutorial.md" $stage
Copy-Item "$root\tutorial.md" $out

# A fresh copy of the parts, so that nothing local or personal goes along.
# Its line endings must not depend on the settings of this computer, or
# Fritzing would think that the parts were changed.
git -c core.autocrlf=false clone --quiet --no-hardlinks --single-branch --branch develop $parts "$stage\fritzing-parts"
git -C "$stage\fritzing-parts" config core.autocrlf false
git -C "$stage\fritzing-parts" remote set-url origin https://github.com/fritzing/fritzing-parts.git
Remove-Item "$stage\fritzing-parts\.git\logs", "$stage\fritzing-parts\.git\hooks" -Recurse -Force
Copy-Item "$parts\parts.db" "$stage\fritzing-parts"

# The source code, which the license says must be offered with the program
$list = "$out\source.txt"
Push-Location $root
try {
    git ls-files --cached --others --exclude-standard | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Set-Content $list
    Remove-Item "$stage\source.zip" -ErrorAction Ignore
    & "$env:SystemRoot\System32\tar.exe" -a -c -f "$stage\source.zip" -T $list
}
finally { Pop-Location }

# Inno Setup leaves out hidden folders, and .git is one
(Get-Item "$stage\fritzing-parts\.git" -Force).Attributes = 'Directory'
Get-ChildItem $stage -Recurse -Force -File | Where-Object IsReadOnly | ForEach-Object { $_.IsReadOnly = $false }
python "$PSScriptRoot\remove_user_name.py" $stage
& $iscc /Q "/DStage=$stage" "/DOutput=$out" "/DVersion=$Version" "$PSScriptRoot\installer.iss"
Get-Item "$out\Fritzing-Accessible-Beta-$Version-Setup.exe" | Select-Object FullName, @{ n = 'MB'; e = { [math]::Round($_.Length / 1MB) } }
