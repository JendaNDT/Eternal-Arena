@echo off
setlocal
pushd "%~dp0" || exit /b 2
"EternalArena.exe" -NoSound -nosplash -NoMessaging -NoScreenMessages -NoSaveConfig -PrilivDemo -d3d11 -windowed -ResX=1280 -ResY=720 -UserDir="%LOCALAPPDATA%\EternalArena\Zkouska"
set "rc=%errorlevel%"
popd
exit /b %rc%
