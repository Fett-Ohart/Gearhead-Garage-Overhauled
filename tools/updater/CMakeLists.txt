# The old-style updater (gh_updater / gh_updater.exe), built on its own so it doesn't need the game's shader tools.
#   cmake -S tools/updater -B /tmp/upd-linux -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel && ninja -C /tmp/upd-linux
#   cmake -S tools/updater -B /tmp/upd-win -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake
# Pass -DFETCHCONTENT_SOURCE_DIR_SDL3=<folder> to use a local SDL copy.
cmake_minimum_required(VERSION 3.24)
project(gh_updater LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(GH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
# the updater only draws 2D: leave out SDL's GPU/camera/joystick bits to keep it small
set(SDL_GPU OFF CACHE BOOL "" FORCE)
set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
set(SDL_JOYSTICK OFF CACHE BOOL "" FORCE)
set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
set(SDL_SENSOR OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
set(SDL_POWER OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.8
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SDL3)

set(SRC updater.cpp patch.cpp online.cpp stb_vorbis_impl.c)
if(WIN32)
  list(APPEND SRC updater.rc)
endif()
add_executable(gh_updater WIN32 ${SRC})
target_include_directories(gh_updater PRIVATE ${GH_ROOT}/third_party ${GH_ROOT}/third_party/stb)
target_link_libraries(gh_updater PRIVATE SDL3::SDL3-static)
if(WIN32)
  target_link_options(gh_updater PRIVATE -static -static-libgcc -static-libstdc++)
else()
  target_link_options(gh_updater PRIVATE -static-libgcc -static-libstdc++)
endif()
