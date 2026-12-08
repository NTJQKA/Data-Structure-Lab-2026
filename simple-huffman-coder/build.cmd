@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
rem Run in the Visual Studio x64 Native Tools Command Prompt.
rem HuffTree.cpp is included by main.cpp; do not compile it separately.
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /D_CRT_SECURE_NO_WARNINGS main.cpp file_encoder.cpp vs_console_utf8.cpp /Fo:build\ /Fe:build\huffman.exe
if errorlevel 1 exit /b 1
copy /y module.py build\module.py >nul
exit /b %errorlevel%
