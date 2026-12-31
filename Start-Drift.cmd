@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "host=x86_64"
if /i "%PROCESSOR_ARCHITECTURE%"=="ARM64" set "host=aarch64"
if /i "%PROCESSOR_ARCHITEW6432%"=="ARM64" set "host=aarch64"
set "arch=%host%"
set "hostcpu=x64"
if "%host%"=="aarch64" set "hostcpu=arm64"
set "buildOnly="
if /i "%~1"=="--build" set "buildOnly=1"
if defined buildOnly if /i "%~2"=="x64" set "arch=x86_64"
if defined buildOnly if /i "%~2"=="arm64" set "arch=aarch64"
set "cpu=x64"
if "%arch%"=="aarch64" set "cpu=arm64"
set "exe=Drift-%cpu%.exe"
if not defined buildOnly if exist "%exe%" goto launch
if not defined buildOnly goto extract
if not exist "source\Drift.cpp" goto extract
set "cache=Drift-build"
set "PSModulePath=%SystemRoot%\System32\WindowsPowerShell\v1.0\Modules;%PSModulePath%"
set "ps=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "curl=%SystemRoot%\System32\curl.exe"
set "tar=%SystemRoot%\System32\tar.exe"
set "tool=llvm-mingw-20261215-ucrt-%host%"
set "sha=3a8a99a53ba23f48e8f9c41214e3170a97aeb1b0b7d9dd2eb4e2c514669a2797"
if "%host%"=="aarch64" set "sha=229e7ee3a76c1a8a1814691508bbd1671976262f7b63b9c260aeac3bad047bc6"
set "url=https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/%tool%.zip"
set "zip=%cache%\%tool%.zip"
set "cc=%cache%\%tool%\bin\%arch%-w64-mingw32-clang++.exe"
set "nuget=https://api.nuget.org/v3-flatcontainer/microsoft.windows.cppwinrt/3.1.261203.4/microsoft.windows.cppwinrt.3.1.261203.4.nupkg"
set "candidate=%cache%\Drift-test-%cpu%.exe"
set "stage=creating a writable build folder"
if not exist "%cache%\." mkdir "%cache%"
if not exist "%cache%\." goto failed
>build.log echo Drift 0.11.0-beta.1 - Windows %cpu% - host %host%
if not exist build.log goto failed
echo Drift 0.11.0-beta.1  /  Windows %cpu%
echo Rebuilding from source. You can keep using your PC while it builds.
echo Build tools stay in Drift-build. No administrator access or PATH edits.
set "stage=checking Windows tools"
if not exist "%ps%" goto failed
if not exist "%tar%" goto failed
if not exist "%curl%" goto failed
if exist "%cache%\%tool%.ready" if exist "%cc%" goto probe
set "stage=downloading LLVM-MinGW from GitHub"
if exist "%zip%" goto verify
echo [1/5] Downloading the portable compiler from GitHub...
echo %url%
"%curl%" -q --fail --location --proto "=https" --proto-redir "=https" --connect-timeout 30 --retry 2 --progress-bar --output "%zip%.part" "%url%"
set "downloadResult=%errorlevel%"
if not "%downloadResult%"=="0" goto downloadFailed
move /y "%zip%.part" "%zip%" >nul
if errorlevel 1 goto failed
:verify
echo [2/5] Checking the compiler archive before extraction...
set "stage=verifying the LLVM-MinGW archive"
"%ps%" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $sum=(Get-FileHash -Algorithm SHA256 -LiteralPath $env:zip).Hash; Write-Output $sum; if ($sum -ne $env:sha) {exit 1}" >>build.log 2>&1
if not "%errorlevel%"=="0" goto badHash
echo Unpacking LLVM-MinGW...
set "stage=extracting LLVM-MinGW"
"%tar%" -xf "%zip%" -C "%cache%" >>build.log 2>&1
if errorlevel 1 goto failed
if not exist "%cc%" if exist "%cache%\%tool%\bin\clang++.exe" set "cc=%cache%\%tool%\bin\clang++.exe"
if not exist "%cc%" goto failed
:probe
set "stage=checking the private compiler"
"%cc%" --version >>build.log 2>&1
if not "%errorlevel%"=="0" goto failed
> "%cache%\%tool%.ready" echo %sha%
set "stage=getting Microsoft C++/WinRT from NuGet"
if exist "%cache%\projection.ready" if exist "%cache%\gen\winrt\Windows.Media.Control.h" if exist "%cache%\gen\winrt\Windows.Data.Json.h" goto compile
echo [3/5] Downloading Microsoft C++/WinRT and generating Windows headers...
"%curl%" -q --fail --location --proto "=https" --proto-redir "=https" --connect-timeout 30 --retry 2 --progress-bar --output "%cache%\cppwinrt.zip" "%nuget%"
set "downloadResult=%errorlevel%"
if not "%downloadResult%"=="0" goto downloadFailed
set "stage=extracting Microsoft C++/WinRT"
if not exist "%cache%\winrt\." mkdir "%cache%\winrt"
"%tar%" -xf "%cache%\cppwinrt.zip" -C "%cache%\winrt" >>build.log 2>&1
if errorlevel 1 goto failed
set "stage=generating headers from Windows metadata"
"%cache%\winrt\bin\cppwinrt.exe" -in "%SystemRoot%\System32\WinMetadata" -out "%CD%\%cache%\gen" >>build.log 2>&1
if not "%errorlevel%"=="0" goto failed
if not exist "%cache%\gen\winrt\Windows.Media.Control.h" goto failed
> "%cache%\projection.ready" echo 3.1.261203.4
:compile
set "stage=preparing Microsoft WebView2 SDK"
if not exist webview2.zip "%curl%" -q --fail --location --proto "=https" --proto-redir "=https" --connect-timeout 30 --retry 2 --output webview2.zip "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.4402.50/microsoft.web.webview2.1.0.4402.50.nupkg"
"%ps%" -NoProfile -NonInteractive -Command "if ((Get-FileHash -Algorithm SHA256 -LiteralPath webview2.zip).Hash -ne 'CE932A5FC2E49A050839434EEC3D31F8FF0B7CB8E2FFCC79CB541B256F4B1F2B'){exit 1}" >>build.log 2>&1
if errorlevel 1 goto failed
"%tar%" -xf webview2.zip -C "%cache%" build/native/include/WebView2.h runtimes/win-%hostcpu%/native/WebView2Loader.dll LICENSE.txt >>build.log 2>&1
if errorlevel 1 goto failed
copy /y "%cache%\build\native\include\WebView2.h" "source\WebView2.h" >nul || goto failed
copy /y "%cache%\runtimes\win-%hostcpu%\native\WebView2Loader.dll" . >nul || goto failed
copy /y "%cache%\LICENSE.txt" WebView2-LICENSE.txt >nul || goto failed
echo [4/5] Compiling and linking. This can take a few minutes...
set "stage=compiling resources"
"%cache%\%tool%\bin\%arch%-w64-mingw32-windres.exe" -I source "source\Drift.rc" -O coff -o "%cache%\Drift-%cpu%.res.o" >>build.log 2>&1
if errorlevel 1 goto failed
set "stage=compiling Rust layout"
set "layout="
if /i "%DRIFT_RUST%"=="off" goto nativeLayout
where.exe rustc.exe >nul 2>&1
if errorlevel 1 goto nativeLayout
set "rusttarget=%arch%-pc-windows-msvc"
set "rustlib="
for /f "delims=" %%D in ('rustc --print target-libdir --target %rusttarget% 2^>nul') do set "rustlib=%%D"
if not defined rustlib goto nativeLayout
if not exist "%rustlib%\libcore-*.rlib" goto nativeLayout
rustc --edition=2021 --crate-type=lib --emit=obj --target %rusttarget% -C panic=abort -O "source\rust\layout.rs" -o "%cache%\layout-%cpu%.o" >>build.log 2>&1
if errorlevel 1 goto failed
set "layout=-DDRIFT_RUST_LAYOUT %cache%\layout-%cpu%.o"
echo Layout backend Rust %rusttarget%
goto compileDrift
:nativeLayout
if /i "%DRIFT_RUST%"=="required" goto failed
echo Layout backend C++ fallback
:compileDrift
set "distribution="
if "%DRIFT_DISTRIBUTION%"=="1" set "distribution=-DDRIFT_DISTRIBUTION"
set "stage=compiling Drift"
"%cc%" --target=%arch%-w64-mingw32 -x c -O2 -c source\qr\scanner.c -o "%cache%\qr-%cpu%.o" >>build.log 2>&1
if errorlevel 1 exit /b 1
"%cc%" --target=%arch%-w64-mingw32 %layout% %distribution% -std=c++20 -fms-extensions -isystem "%cache%\gen" -O2 -Wall -Wextra -Wno-missing-field-initializers -DUNICODE -D_UNICODE -static -municode -mwindows -s "source\Drift.cpp" "source\qr\qrcodegen.cpp" "%cache%\qr-%cpu%.o" "%cache%\Drift-%cpu%.res.o" -o "%candidate%" -ldcomp -ld3dcompiler_47 -ld3d11 -ld2d1 -ldwrite -ldxgi -ldwmapi -lwindowscodecs -lole32 -luuid -lshell32 -lcomdlg32 -lshlwapi -luser32 -lgdi32 -loleaut32 -lruntimeobject -ladvapi32 -lpropsys -lwlanapi -liphlpapi -lpdh -lwinhttp -lsetupapi -lhid -lcrypt32 -lcfgmgr32 -lpsapi -lws2_32 >>build.log 2>&1
if not "%errorlevel%"=="0" goto failed
if not exist "%candidate%" goto failed
if not "%arch%"=="%host%" goto publish
echo [5/5] Running hidden checks on this PC...
set "stage=running the Windows checks"
start "" /wait "%CD%\%candidate%" --test
set "testResult=%errorlevel%"
if exist check.txt type check.txt >>build.log
if not "%testResult%"=="0" goto failed
:publish
set "stage=saving the EXE - close any running version before rebuilding"
copy /y "%candidate%" "%exe%" >nul
if errorlevel 1 goto failed
echo Ready: %exe%
if defined buildOnly goto success
:launch
set "stage=starting Drift"
if /i "%~1"=="--safe" (
    start "" "%CD%\%exe%" --safe
) else (
    start "" "%CD%\%exe%"
)
if errorlevel 1 goto failed
:success
popd
exit /b 0
:downloadFailed
echo Download failed with curl code %downloadResult%. Check the connection and try again.
>>build.log echo curl exit code %downloadResult%
goto failed
:badHash
echo The compiler ZIP failed verification. It was not extracted.
move /y "%zip%" "%zip%.invalid" >nul
goto failed
:extract
echo Please extract the entire ZIP before starting Drift.
goto stop
:failed
echo.
echo Drift stopped while %stage%.
if exist build.log >>build.log echo Failed while %stage%.
if exist build.log type build.log
if exist check.txt type check.txt
echo Please share build.log if the problem persists.
:stop
if not defined buildOnly pause
popd
exit /b 1
