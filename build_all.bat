@echo off
setlocal enableextensions

set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "CPP=%ROOT%\implementation-cpp"

set "ANDROID_IN=%ROOT%\original.xapk"
if not exist "%ANDROID_IN%" set "ANDROID_IN=%ROOT%\original.apk"
set "ANDROID_OUT=%ROOT%\GridlessDreams.apk"
set "IOS_IN=%ROOT%\original.ipa"
set "IOS_OUT=%ROOT%\GridlessDreams.ipa"

set "ORIGDIR=%CD%"
cd /d "%CPP%"

echo [build_all] 1/4  Android build
call build-android.bat
if errorlevel 1 goto fail

echo [build_all] 2/4  iOS build (WSL)
wsl bash build-ios.sh
if errorlevel 1 goto fail

cd /d "%ORIGDIR%"

echo [build_all] 3/4  Package Android
python "%ROOT%\scripts\package.py" "%ANDROID_IN%" -o "%ANDROID_OUT%" --lib "%CPP%\output\libutskmod.so"
if errorlevel 1 goto fail

echo [build_all] 4/4  Package iOS
python "%ROOT%\scripts\package.py" "%IOS_IN%" -o "%IOS_OUT%" --lib "%CPP%\output\libutskmod.dylib"
if errorlevel 1 goto fail

echo [build_all] done: %ANDROID_OUT% , %IOS_OUT%
endlocal
exit /b 0

:fail
echo [build_all] ERROR: a step failed
cd /d "%ORIGDIR%"
endlocal
exit /b 1
