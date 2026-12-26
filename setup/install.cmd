@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
set "DM_HOME=%LOCALAPPDATA%\ShuangMai"
echo 双麦 DualMic · Windows 1.3.2
echo 登录后自动启动，托盘取消自启并退出即可停用。/ To undo, disable autostart and quit in the tray.
if exist "%DM_HOME%" goto existing
if exist "D:\Programs\ShuangMai\me.crt" goto existing
reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v ShuangMai >nul 2>&1 && goto existing
if not exist "ShuangMai13.exe" goto failed
if not exist "pair.exe" goto failed
mkdir "%DM_HOME%" || goto failed
copy /b "ShuangMai13.exe" "%DM_HOME%\ShuangMai13.exe" >nul || goto failed
pushd "%DM_HOME%" || goto failed
"%~dp0pair.exe"
set "PAIR_RESULT=%ERRORLEVEL%"
popd
if not "%PAIR_RESULT%"=="0" goto failed
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $exe=Join-Path $env:DM_HOME 'ShuangMai13.exe';$p=Start-Process -FilePath $exe -WindowStyle Hidden -PassThru;Start-Sleep 2;if($p.HasExited){throw 'Start failed'};New-ItemProperty -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name ShuangMai -Value ([char]34+$exe+[char]34) -PropertyType String | Out-Null"
if errorlevel 1 goto failed
echo 只把 Mac-Pair 目录私下转给自己的 Mac。/ Transfer only Mac-Pair to your Mac privately.
echo %DM_HOME%\Mac-Pair
if /i "%~1"=="--agent" exit /b 0
start "" explorer.exe "%DM_HOME%"
pause
exit /b 0
:existing
echo 已有安装，未替换。请检查版本。/ Existing install detected. Check the version first.
goto end
:failed
echo 未完成，保留已生成的文件。/ Setup incomplete. Keep any existing credentials.
:end
if /i not "%~1"=="--agent" pause
exit /b 1
