@REM Build for Visual Studio compiler. Run your copy of vcvars32.bat or vcvarsall.bat to setup command-line compiler.
@REM D3D11 only - everything it links ships with the Windows SDK, so the legacy DirectX SDK
@REM (DXSDK_DIR) is no longer on the include or library path.
@REM /SUBSYSTEM:WINDOWS builds a GUI app, so no console window opens when the exe is launched.
@set OUT_DIR=Release
@set OUT_EXE=Neverlose
@set INCLUDES=/I..\.. /I..\..\backends
@set SOURCES=main.cpp gui.cpp blur.cpp shader_bg.cpp spotify.cpp gifbg.cpp ..\..\backends\imgui_impl_dx11.cpp ..\..\backends\imgui_impl_win32.cpp ..\..\imgui*.cpp
@set LIBS=d3d11.lib dxgi.lib d3dcompiler.lib windowscodecs.lib WindowsApp.lib
mkdir %OUT_DIR%
cl /nologo /Zi /MD /O2 /EHsc /std:c++17 /utf-8 %INCLUDES% /D UNICODE /D _UNICODE %SOURCES% /Fe%OUT_DIR%/%OUT_EXE%.exe /Fo%OUT_DIR%/ /link %LIBS% /SUBSYSTEM:WINDOWS
