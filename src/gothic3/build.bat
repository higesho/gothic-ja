@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\winmm.dll
set DEF=
if "%1"=="test" (
  set O=..\build\test
  set OUT=..\build\test\winmm.dll
  set DEF=/DG3JP_TEST
)
if not exist ..\build mkdir ..\build
if not exist %O% mkdir %O%
set MH=minhook\src\buffer.c minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c
if exist g3jp.rc (rc /nologo /fo %O%\g3jp.res g3jp.rc || exit /b 1) else (echo. > nul)
set RES=
if exist %O%\g3jp.res set RES=%O%\g3jp.res
cl /nologo /O2 /MT /W3 /utf-8 /LD /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ proxy.c g3jp.c loc.c wrap.c movsub.c test.c %MH% %RES% /Fe%OUT% /link /DEF:winmm.def kernel32.lib user32.lib gdi32.lib d3d9.lib dinput8.lib dxguid.lib || exit /b 1
