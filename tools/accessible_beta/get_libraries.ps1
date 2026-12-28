# Gets and builds the libraries Fritzing needs, in the folder that holds
# fritzing-app. For a computer that has none of them, such as GitHub's.
# Needs Visual Studio 2022, CMake, Ninja, 7-Zip, Python and Git.
# Qt goes into the folder in QT_ROOT.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$base = (Resolve-Path "$PSScriptRoot\..\..\..").Path.Replace('\', '/')
$work = "$base/libraries-work"
$qt = "$env:QT_ROOT/6.8.3/msvc2022_64".Replace('\', '/')
New-Item -ItemType Directory -Force $work | Out-Null

function Get-Checked($name, $url, $sha256) {
    curl.exe -fsSL --retry 5 --retry-all-errors -o "$work/$name" $url
    $got = (Get-FileHash "$work/$name" -Algorithm SHA256).Hash
    if ($got -ne $sha256) { throw "$name is not the expected file: $got" }
}

Get-Checked boost.7z https://archives.boost.io/release/1.85.0/source/boost_1_85_0.7z 16d16b9658753117c1434e5450c5eac194957f4b6d0b390b9d07900d37c115a4
Get-Checked svgpp.zip https://github.com/svgpp/svgpp/archive/refs/tags/v1.3.1.zip a8ca8f76cf093ee4ff0343693944066f304913729b2cb0962aed76f794430928
Get-Checked libgit2.zip https://github.com/libgit2/libgit2/archive/refs/tags/v1.7.1.zip f2d5622f538da8218c12f7d42aa66f44a5075965b52852579e4de75192cec215
Get-Checked ngspice.7z https://sourceforge.net/projects/ngspice/files/ng-spice-rework/old-releases/42/ngspice-42_dll_64.7z/download efdc6315a6adc4de957e408aac4db0b1bf63eaf74da5fcf48d1c911df92ab174
Get-Checked clipper.zip https://sourceforge.net/projects/polyclipping/files/clipper_ver6.4.2.zip/download a14320d82194807c4480ce59c98aa71cd4175a5156645c4e2b3edd330b930627
Get-Checked zlib.tar.gz https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz 9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
Get-Checked jom.zip https://download.qt.io/official_releases/jom/jom.zip 4c8af345586a9a08fbfd2f613fcac748226d91a75627aa3581b297dd513046fe

7z x -y "-o$base" "$work/boost.7z" boost_1_85_0/boost boost_1_85_0/LICENSE_1_0.txt | Out-Null
7z x -y "-o$base" "$work/svgpp.zip" | Out-Null
7z x -y "-o$work/ngspice" "$work/ngspice.7z" | Out-Null
Copy-Item "$work/ngspice/Spice64_dll" "$base/ngspice-42" -Recurse
7z x -y "-o$work" "$work/libgit2.zip" | Out-Null
7z x -y "-o$work/clipper" "$work/clipper.zip" | Out-Null
7z x -y "-o$env:QT_ROOT/Tools/jom" "$work/jom.zip" | Out-Null
& "$env:SystemRoot\System32\tar.exe" -xzf "$work/zlib.tar.gz" -C $work

# QuaZip as Fritzing needs it: https://github.com/stachenov/quazip/pull/199
git init -q "$work/quazip"
git -C "$work/quazip" fetch -q --depth 1 https://github.com/stachenov/quazip.git b6943c314188873f410dfaf8a21fc765adf17825
git -C "$work/quazip" checkout -q FETCH_HEAD

python -m pip install --quiet aqtinstall==3.3.0
python -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 -m qtserialport -O $env:QT_ROOT

function Build-Library($name, $source, $folder, $options) {
    cmake -S $source -B "$work/build-$name" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$folder" '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' @options
    cmake --build "$work/build-$name" --target install
}

Build-Library zlib "$work/zlib-1.3.1" "$work/zlib" @('-DZLIB_BUILD_EXAMPLES=OFF')
Build-Library libgit2 "$work/libgit2-1.7.1" "$base/libgit2-1.7.1" @('-DBUILD_SHARED_LIBS=ON', '-DSTATIC_CRT=OFF', '-DBUILD_TESTS=OFF', '-DBUILD_CLI=OFF')
Build-Library clipper "$work/clipper/cpp" "$base/Clipper1-6.4.2" @('-DBUILD_SHARED_LIBS=OFF')
Build-Library quazip "$work/quazip" "$base/quazip-6.8.3-1.4intuisphere" @(
    '-DBUILD_SHARED_LIBS=ON', '-DQUAZIP_QT_MAJOR_VERSION=6', '-DQUAZIP_USE_QT_ZLIB=OFF', '-DQUAZIP_BZIP2=OFF',
    '-DCMAKE_DISABLE_FIND_PACKAGE_Qt6Core5Compat=ON', "-DCMAKE_PREFIX_PATH=$qt",
    "-DZLIB_INCLUDE_DIR=$work/zlib/include", "-DZLIB_LIBRARY=$work/zlib/lib/zlibstatic.lib")
