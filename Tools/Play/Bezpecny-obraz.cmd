@echo off
pushd "%~dp0"
"EternalArena.exe" -NoSound -NoSaveConfig -nosplash -d3d11 -SafeVideo -windowed -ResX=1280 -ResY=720
popd
