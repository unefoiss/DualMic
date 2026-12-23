@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
set "APP=%LOCALAPPDATA%\ShuangMai"
echo 双麦 1.2 · 首次安装后将登录自启。托盘取消自启并退出即可停用。
if exist "%APP%" goto existing
reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v ShuangMai >nul 2>&1 && goto existing
if not exist "ShuangMai12.exe" goto failed
if not exist "pair.exe" goto failed
mkdir "%APP%\Mac-Pair" || goto failed
copy /b "ShuangMai12.exe" "%APP%\ShuangMai12.exe" >nul || goto failed
"pair.exe" "%APP%" "%APP%\Mac-Pair" || goto failed
start "" "%APP%\ShuangMai12.exe" --install
echo 请只把 Mac-Pair 文件夹安全复制到自己的 Mac。不要发到聊天或上传仓库。
echo %APP%\Mac-Pair
if /i "%~1"=="--agent" exit /b 0
start "" explorer.exe "%APP%"
pause
exit /b 0
:existing
echo 检测到已有安装目录或登录项，已停止。请勿覆盖原配对。
goto end
:failed
echo 安装未完成。请检查解压目录和写入权限，保留已生成的配对文件。
:end
if /i not "%~1"=="--agent" pause
exit /b 1
