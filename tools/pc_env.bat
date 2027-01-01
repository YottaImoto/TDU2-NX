@echo off
rem Sets up the Windows host toolchain for building ReXGlue projects on this machine:
rem   - MSVC headers/libs + Windows SDK (VS 2022 Community, vcvars64)
rem   - VS-bundled CMake and Ninja
rem   - LLVM clang driving the MSVC ABI (-target x86_64-pc-windows-msvc), linked with lld-link
rem Usage: call tools\pc_env.bat, then run cmake with %REX_CMAKE_COMPILERS%.
rem Port 1158 (kanelynch-nx, 2026-12-26): VSROOT, PYROOT and LLVM_BIN (no space in the last two) can be set before calling,
rem for a PC that has them elsewhere.
if "%VSROOT%"=="" set "VSROOT=C:\Program Files\Microsoft Visual Studio\2022\Community"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if "%PYROOT%"=="" set "PYROOT=C:\Users\yotta\AppData\Local\Python\pythoncore-3.14-64"
if "%LLVM_WIN%"=="" set "LLVM_WIN=C:\Program Files\LLVM\bin"
if "%LLVM_BIN%"=="" set "LLVM_BIN=C:/PROGRA~1/LLVM/bin"
set "PATH=%LLVM_WIN%;%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PYROOT%;%PATH%"
set REX_CMAKE_COMPILERS=-DCMAKE_C_COMPILER=%LLVM_BIN%/clang.exe -DCMAKE_CXX_COMPILER=%LLVM_BIN%/clang++.exe -DCMAKE_C_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_LINKER_TYPE=LLD -DCMAKE_RC_COMPILER=%LLVM_BIN%/llvm-rc.exe -DCMAKE_AR=%LLVM_BIN%/llvm-ar.exe "-DCMAKE_C_FLAGS=-march=x86-64-v2" "-DCMAKE_CXX_FLAGS=-march=x86-64-v2" -DPYTHON_EXECUTABLE=%PYROOT:\=/%/python.exe -DPython3_EXECUTABLE=%PYROOT:\=/%/python.exe
rem The code generator writes the loaded game image here (tools\post_codegen.py: ro_constants.py and the entry modes
rem of flush_mode_flow.py read it). Game data: never committed or distributed.
set "REXGLUE_DUMP_IMAGE=%~dp0..\out\renut_image.bin"
