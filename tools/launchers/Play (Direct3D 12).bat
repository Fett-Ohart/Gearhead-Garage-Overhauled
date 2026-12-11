@echo off
rem Starts the game on Direct3D 12 instead of Vulkan (to test that path). gearhead.exe on its own picks by itself.
cd /d "%~dp0"
set SDL_GPU_DRIVER=direct3d12
start "" gearhead.exe
