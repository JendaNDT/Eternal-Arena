@echo off
pushd "%~dp0"
"EternalArena.exe" -NoSound -nosplash -NoMessaging -NoScreenMessages -NoSaveConfig -ArenaPhoto=8 -PrilivCheck -d3d11 -windowed -ResX=1920 -ResY=1080
popd
