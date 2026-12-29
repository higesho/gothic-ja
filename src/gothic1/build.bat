@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\wsock32.dll
set DEF=
if "%1"=="test" (
  set O=..\build\test
  set OUT=..\build\test\wsock32.dll
  set DEF=/DGJP_TEST
)
if not exist ..\build mkdir ..\build
if not exist %O% mkdir %O%
rc /nologo /fo %O%\gjp.res gjp.rc || exit /b 1
cl /nologo /O2 /MT /W3 /utf-8 /LD /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ proxy.c gjp.c vdf.c font.c movie.c test.c %O%\gjp.res /Fe%OUT% /link /DEF:proxy.def kernel32.lib user32.lib gdi32.lib dxguid.lib || exit /b 1
