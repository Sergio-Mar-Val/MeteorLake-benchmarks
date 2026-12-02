@echo off
setlocal
if not exist bin mkdir bin

set CC=gcc
set CFLAGS=-O2 -march=native -std=c11 -Wall -Wextra

echo Compiling with %CC% %CFLAGS% ...
%CC% %CFLAGS% src\bench_int_alu.c  -o bin\bench_int_alu.exe  || exit /b 1
%CC% %CFLAGS% src\bench_fp_fma.c   -o bin\bench_fp_fma.exe   || exit /b 1
%CC% %CFLAGS% src\bench_branch.c   -o bin\bench_branch.exe   || exit /b 1
%CC% %CFLAGS% src\bench_cache_bw.c -o bin\bench_cache_bw.exe || exit /b 1

echo Build complete. Binaries are in bin\
