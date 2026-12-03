@echo off
rem build.bat <source.cpp> <output.exe> [extra cl flags]  -- compiles a team C++ bot with MSVC
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /O2 /std:c++17 /EHsc /w /I "%~dp0." %3 %4 %5 %6 /Fe:%2 /Fo:%TEMP%\ %1
