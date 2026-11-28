@echo off
rem Paket 1 file: jalankan build.bat dulu. stage (windeployqt) -> zip -> tanam ke launcher -> release\QtPlotter.exe
setlocal
set HERE=%~dp0
set APP=%HERE%..\build\QtPlotter.exe
set W=%HERE%..\build\pack
set OUT=%HERE%..\..\release
set QTDIR=C:\Qt\6.11.1\msvc2022_64
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if exist "%W%\stage" rmdir /s /q "%W%\stage"
mkdir "%W%\stage" || exit /b 1
copy /y "%APP%" "%W%\stage\" >nul || exit /b 1
"%QTDIR%\bin\windeployqt.exe" --release --no-translations --no-opengl-sw --no-system-d3d-compiler --skip-plugin-types generic,networkinformation,tls,iconengines "%W%\stage\QtPlotter.exe" >nul || exit /b 1
rem runtime VC++ (tanpa perlu install vc_redist)
for %%F in (vcruntime140.dll vcruntime140_1.dll msvcp140.dll) do copy /y "%SystemRoot%\System32\%%F" "%W%\stage\" >nul || exit /b 1
if exist "%W%\app.zip" del "%W%\app.zip"
"%SystemRoot%\System32\tar.exe" -a -cf "%W%\app.zip" -C "%W%\stage" . || exit /b 1
cd /d "%W%"
echo 101 RCDATA "app.zip"> app.rc
rc.exe /nologo app.rc || exit /b 1
cl.exe /nologo /O2 /MT /EHsc /DUNICODE /D_UNICODE "%HERE%launcher.cpp" app.res /Fe:QtPlotter.exe /link /SUBSYSTEM:WINDOWS user32.lib || exit /b 1
if not exist "%OUT%" mkdir "%OUT%"
copy /y QtPlotter.exe "%OUT%\QtPlotter.exe" >nul || exit /b 1
echo SELESAI
