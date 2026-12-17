@echo off
cl /nologo /O2 /std:c17 /W4 /WX os_noise_bench.c /Fe:os_noise_bench.exe
if errorlevel 1 exit /b 1
os_noise_bench.exe
