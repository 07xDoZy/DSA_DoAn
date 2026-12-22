@echo off
rem Mo giao dien web: tu build va tao du lieu mau neu chua co.
setlocal
chcp 65001 >nul
cd /d "%~dp0"
if not exist "build\Release\thu_vien_web.exe" call :build
if not exist "build\Release\thu_vien_web.exe" (
  echo Build khong thanh cong. Xem README.md, muc Cach chay.
  pause
  exit /b 1
)
if not exist "du_lieu\tai_lieu.csv" "build\Release\sinh_du_lieu.exe" du_lieu 2000 4000
"build\Release\thu_vien_web.exe" %*
pause
exit /b

:build
echo Lan dau chay: dang build, mat 1 den 2 phut.
set "CMAKE=cmake"
where cmake >nul 2>nul && goto :co_cmake
rem Chua co cmake trong PATH: tim ban di kem Visual Studio.
pushd "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer" 2>nul || goto :eof
for /f "delims=" %%i in ('.\vswhere.exe -latest -products * -find Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe') do set "CMAKE=%%i"
popd
:co_cmake
"%CMAKE%" -S . -B build && "%CMAKE%" --build build --config Release --target thu_vien_web sinh_du_lieu
goto :eof
