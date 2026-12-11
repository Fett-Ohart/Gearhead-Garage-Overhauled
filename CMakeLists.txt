cmake_minimum_required(VERSION 3.24)
project(gearhead LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(GH_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(GH_TESTS "Build the tests" ON)

# SDL3, built from source and linked statically so the game is one self-contained program.
# Pass -DFETCHCONTENT_SOURCE_DIR_SDL3=<folder> to use a local copy instead of downloading.
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.8
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SDL3)

if(GH_SANITIZE AND NOT WIN32)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

set(GH_CORE_SOURCES src/options.cpp src/assets.cpp src/draw2d.cpp src/ui.cpp src/settings.cpp)

add_executable(gearhead WIN32 src/main.cpp ${GH_CORE_SOURCES})
target_include_directories(gearhead PRIVATE src third_party)
target_link_libraries(gearhead PRIVATE SDL3::SDL3-static)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(gearhead PRIVATE -Wall -Wextra)
endif()
if(MINGW)
  target_link_options(gearhead PRIVATE -static -static-libgcc -static-libstdc++)
endif()

if(GH_TESTS)
  enable_testing()
  add_executable(gh_tests tests/test_main.cpp ${GH_CORE_SOURCES})
  target_include_directories(gh_tests PRIVATE src tests third_party)
  target_link_libraries(gh_tests PRIVATE SDL3::SDL3-static)
  target_compile_definitions(gh_tests PRIVATE GH_DEFAULT_ASSETS="${CMAKE_SOURCE_DIR}/assets/out")
  add_test(NAME unit COMMAND gh_tests)
endif()
