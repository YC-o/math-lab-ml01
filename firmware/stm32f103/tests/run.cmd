@echo off
setlocal
pushd "%~dp0.."
if not defined VSCMD_VER (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat"
)
if not exist host-build mkdir host-build
set "out=host-build\v10-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto fail
echo Output: %out%
cd "%out%" || goto fail
set "files=..\..\tests\test.c ..\..\tests\relation.c ..\..\User\App.c ..\..\User\FunctionManager.c ..\..\User\RelationAnalyzer.c ..\..\User\Graph.c ..\..\User\MathEngine.c ..\..\User\Screen.c ..\..\Hardware\Encoder.c ..\..\Hardware\Key.c"
for %%n in (2 4) do for %%d in (1 -1) do (
  cl /nologo /std:c11 /W4 /WX /O2 /D_CRT_SECURE_NO_WARNINGS /I..\..\Hardware /I..\..\User /DEDGES_PER_CLICK=%%n /DENCODER_SIGN=%%d %files% /Fe:test%%n_%%d.exe || goto fail
  test%%n_%%d.exe || goto fail
)
python ..\..\tests\oracle.py .\test4_1.exe || goto fail
cl /nologo /std:c11 /W4 /WX /O2 /I..\..\tests\mock /I..\..\Hardware /I..\..\User ..\..\tests\bus.c ..\..\Hardware\OLED.c ..\..\User\Screen.c ..\..\User\App.c ..\..\User\FunctionManager.c ..\..\User\RelationAnalyzer.c ..\..\User\Graph.c ..\..\User\MathEngine.c /Fe:bus.exe || goto fail
bus.exe || goto fail
popd
exit /b 0
:fail
popd
exit /b 1
