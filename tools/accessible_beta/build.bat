@echo off
rem Builds Fritzing and the speech test in release64, for 64-bit Windows.
rem Needs the libraries from get_libraries.ps1, and the compiler's commands.
setlocal
set "QT=%QT_ROOT%\6.8.3\msvc2022_64"
set "JOM=%QT_ROOT%\Tools\jom\jom.exe"
set "ROOT=%~dp0..\.."
for %%I in ("%ROOT%\..") do set "DEPS=%%~fI"
set "OUT=%ROOT%\release64"

call :make build || goto fail
"%QT%\bin\windeployqt.exe" --release --no-translations --no-compiler-runtime --verbose 0 "%OUT%\Fritzing.exe" || goto fail
copy /y "%DEPS%\libgit2-1.7.1\bin\git2.dll" "%OUT%" >nul || goto fail
copy /y "%DEPS%\quazip-6.8.3-1.4intuisphere\bin\quazip1-qt6.dll" "%OUT%" >nul || goto fail
copy /y "%DEPS%\ngspice-42\dll-vs\*.dll" "%OUT%" >nul || goto fail
xcopy /q /y /e /i "%DEPS%\ngspice-42\lib\ngspice" "%OUT%\ngspice" >nul || goto fail

call :make build-speech "CONFIG+=speechtest" || goto fail
copy /y "%QT%\bin\Qt6Test.dll" "%OUT%" >nul || goto fail
echo BUILD OK
exit /b 0

:make
if not exist "%ROOT%\%1" mkdir "%ROOT%\%1"
cd /d "%ROOT%\%1" || exit /b 1
"%QT%\bin\qmake.exe" ..\phoenix.pro "QMAKE_TARGET.arch=x86_64" %2 || exit /b 1
rem Generate headers first: the makefile names them by two different paths.
"%JOM%" /NOLOGO -f Makefile.Release compiler_uic_make_all compiler_moc_header_make_all compiler_rcc_make_all || exit /b 1
"%JOM%" /NOLOGO -f Makefile.Release || exit /b 1
exit /b 0

:fail
echo BUILD FAILED
exit /b 1
