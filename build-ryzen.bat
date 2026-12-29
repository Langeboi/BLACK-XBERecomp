@echo off
rem build.bat tuned for a Ryzen 3000 (Zen 2), with the RTX 3080 4K settings on the first build.
rem -ffp-contract=off: Zen 2 has fused multiply-add, which would round the game's maths differently from the console's.
setlocal
cd /d "%~dp0"
set "BLACK_CMAKE_ARGS=-DCMAKE_C_FLAGS="-march=znver2 -ffp-contract=off" -DCMAKE_CXX_FLAGS="-march=znver2 -ffp-contract=off""
if not exist out\build\release mkdir out\build\release
if not exist out\build\release\black.toml copy profiles\rtx3080-4k.toml out\build\release\black.toml >nul
call "%~dp0build.bat"
