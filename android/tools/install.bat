@echo off
rem Installs the Spotlight test APK over adb and pre-grants the permissions the island
rem needs, so the phone never goes through the browser installer (where Play Protect's
rem sideload gate lives).
rem
rem    install.bat [C:\path\to\spotlight-android-test.apk]
rem
rem Requires adb with USB debugging enabled on the phone.
setlocal enabledelayedexpansion

set "PKG=com.spotlight.island"
set "LISTENER=%PKG%/%PKG%.service.IslandNotificationService%"
set "APK=%~1"
if "%APK%"=="" set "APK=%USERPROFILE%\Downloads\spotlight-android-test.apk"

where adb >nul 2>&1 || (echo error: adb not found. Install Android platform-tools and add it to PATH. & exit /b 1)
if not exist "%APK%" (echo error: APK not found: %APK% & echo Pass the path as the first argument. & exit /b 1)

echo.
echo == Devices
adb devices | findstr /r /c:"device$" >nul || (echo error: no device found. Unlock the phone and accept the USB debugging prompt. & exit /b 1)

echo.
echo == Installing %APK%
set "OUT="
for /f "delims=" %%L in ('adb install -r -d "%APK%" 2^>^&1') do (
    echo %%L
    set "OUT=!OUT!%%L "
)

echo !OUT! | findstr /c:"INSTALL_FAILED_UPDATE_INCOMPATIBLE" >nul
if not errorlevel 1 (
    echo.
    echo == Signature changed - removing the old build first
    adb uninstall %PKG% >nul 2>&1
    adb install -d "%APK%" || (echo error: install failed after uninstall & exit /b 1)
) else (
    echo !OUT! | findstr /c:"Success" >nul || (echo error: install failed - see the output above & exit /b 1)
)

echo.
echo == Granting permissions
adb shell pm grant %PKG% android.permission.POST_NOTIFICATIONS >nul 2>&1 && echo   notifications: granted || echo   notifications: grant by hand in the app
adb shell appops set %PKG% SYSTEM_ALERT_WINDOW allow >nul 2>&1 && echo   display over other apps: granted || echo   display over other apps: grant by hand in Settings
adb shell cmd notification allow_listener %LISTENER% >nul 2>&1 && echo   notification access: granted || echo   notification access: grant by hand in Settings

echo.
echo == Launching
adb shell am start -n %PKG%/.MainActivity >nul 2>&1

echo.
echo Done.
endlocal
