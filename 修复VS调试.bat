@echo off
chcp 65001 >nul
echo ============================================
echo   VS 调试环境一键修复脚本
echo   使用前请先完全关闭 Visual Studio！
echo ============================================
echo.

set "ROOT=%~dp0"
set "VSDIR=%ROOT%Game_Project\.vs"

tasklist /FI "IMAGENAME eq devenv.exe" 2>NUL | find /I "devenv.exe" >NUL
if not errorlevel 1 (
    echo [错误] 检测到 Visual Studio 仍在运行！
    echo 请先完全关闭 Visual Studio，再双击本脚本。
    echo.
    pause
    exit /b 1
)

echo [1/3] 删除旧的 .vs 缓存目录...
if exist "%VSDIR%" (
    rmdir /S /Q "%VSDIR%"
    echo       已删除: %VSDIR%
) else (
    echo       .vs 目录不存在，跳过。
)

echo [2/3] 清理 obj / Debug / Release 中间产物...
if exist "%ROOT%Game_Project\Game_Project\obj" rmdir /S /Q "%ROOT%Game_Project\Game_Project\obj"
if exist "%ROOT%Game_Project\Debug" rmdir /S /Q "%ROOT%Game_Project\Debug"
if exist "%ROOT%Game_Project\Release" rmdir /S /Q "%ROOT%Game_Project\Release"
if exist "%ROOT%Game_Project\x64" rmdir /S /Q "%ROOT%Game_Project\x64"
echo       已清理。

echo [3/3] 完成！
echo.
echo 现在请重新打开 Game_Project.slnx，
echo 工具栏选择 Debug / x64，生成解决方案后按 F5 调试。
echo.
pause
