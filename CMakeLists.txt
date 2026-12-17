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

set(GH_CORE_SOURCES src/options.cpp src/assets.cpp src/draw2d.cpp src/layout.cpp src/wideplans.cpp src/ui.cpp src/settings.cpp src/model.cpp src/material.cpp src/scene.cpp src/paint.cpp src/cardef.cpp src/autocar.cpp src/font.cpp src/pick.cpp src/stance.cpp src/autoparts.cpp src/tyregen.cpp src/workshop.cpp src/mechanic.cpp src/dialog.cpp src/signin.cpp src/catalog.cpp src/jobs.cpp src/junkyard.cpp src/auction.cpp src/jobgen.cpp src/painttex.cpp src/decals.cpp src/audio.cpp src/logfile.cpp src/editor.cpp src/import.cpp src/gamemenu.cpp src/changes.cpp src/career.cpp src/modeler.cpp src/keys.cpp src/saves.cpp src/records.cpp src/achievements.cpp src/styleunlock.cpp src/bay.cpp src/engine_sound.cpp src/place_sound.cpp src/kit.cpp src/partlib.cpp src/upgrades.cpp src/dyno.cpp src/outdoor.cpp src/holidaydeco.cpp src/lotlist.cpp src/hitch.cpp src/haul.cpp src/haulmap.cpp src/sellpile.cpp src/storeroom.cpp src/stocksheet.cpp src/wishlist.cpp src/storescene.cpp src/storeshed.cpp src/trades.cpp src/recap.cpp src/intro.cpp src/service.cpp src/yardstock.cpp src/yardscene.cpp src/truckyard.cpp src/showroom.cpp src/lotpeople.cpp src/lot_trailer.cpp src/buyers.cpp src/bikestand.cpp src/kinds.cpp src/standard.cpp src/people.cpp src/personmaker.cpp src/manual.cpp src/tooltips.cpp src/talk.cpp src/diagnose.cpp src/storyfaces.cpp src/babble.cpp src/naughty.cpp src/shopbays.cpp src/calendar.cpp src/bills.cpp src/economy.cpp src/careersim.cpp src/carshow.cpp src/staff.cpp src/crew.cpp src/shopplans.cpp src/sites.cpp src/locations.cpp src/ranks.cpp src/office.cpp src/wallpaper.cpp src/flips.cpp src/unlocks.cpp src/keepsakes.cpp src/rarehires.cpp src/rival.cpp src/rarefinds.cpp src/crewproject.cpp src/gifwrite.cpp src/paintunlock.cpp src/carlook.cpp src/painttaste.cpp src/paintlayers.cpp src/logbook.cpp src/keypicture.cpp src/egghunt.cpp src/ndkit.cpp src/ndlayout.cpp src/ndscreens.cpp src/ndmap.cpp src/photofilm.cpp src/gamepad.cpp)

# Shaders: GLSL compiled to SPIR-V at build time and built into the program (glslangValidator).
find_program(GLSLANG glslangValidator REQUIRED)
set(GH_SHADER_HEADERS)
# model_shade.glsl is the shading shared by model.frag (original look) and look3.frag (Enhanced look 3).
foreach(sh model.vert model.frag look3.frag post.vert post.frag shadow.frag)
  string(REPLACE "." "_" var ${sh})
  set(out ${CMAKE_BINARY_DIR}/shaders/${sh}.h)
  add_custom_command(OUTPUT ${out}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders
    COMMAND ${GLSLANG} -V --quiet --vn ${var}_spv_words -o ${out}.raw ${CMAKE_SOURCE_DIR}/shaders/${sh}
    COMMAND ${GLSLANG} -V --quiet -o ${out}.raw.spv ${CMAKE_SOURCE_DIR}/shaders/${sh}
    COMMAND ${CMAKE_COMMAND} -DIN=${out}.raw -DOUT=${out} -DVAR=${var}_spv -P ${CMAKE_SOURCE_DIR}/cmake/wrap_spirv.cmake
    DEPENDS ${CMAKE_SOURCE_DIR}/shaders/${sh} ${CMAKE_SOURCE_DIR}/shaders/model_shade.glsl ${CMAKE_SOURCE_DIR}/cmake/wrap_spirv.cmake
    VERBATIM)
  list(APPEND GH_SHADER_HEADERS ${out})
endforeach()
# Look 3's shaders for Direct3D 12 are not written by hand: spirv-cross turns the SPIR-V above into HLSL (shader
# model 5.1, SDL GPU's register spaces come from the descriptor sets), built in as text and compiled when the game
# starts, like model.hlsl. Only the Windows build needs them (the Linux build always has Vulkan).
if(WIN32)
  find_program(SPIRV_CROSS spirv-cross REQUIRED)
  foreach(sh model.vert look3.frag post.vert post.frag shadow.frag)
    string(REPLACE "." "_" var ${sh})
    set(out ${CMAKE_BINARY_DIR}/shaders/${sh}.hlsl.h)
    set(stage frag)
    if(sh MATCHES "\\.vert$")
      set(stage vert)
    endif()
    add_custom_command(OUTPUT ${out}
      COMMAND ${SPIRV_CROSS} ${CMAKE_BINARY_DIR}/shaders/${sh}.h.raw.spv --hlsl --shader-model 51 --output ${out}.hlsl
      COMMAND ${GLSLANG} -D --quiet -e main -S ${stage} -V -o ${out}.check ${out}.hlsl
      COMMAND ${CMAKE_COMMAND} -DIN=${out}.hlsl -DOUT=${out} -DVAR=${var}_hlsl -DNAME=${sh}.hlsl -P ${CMAKE_SOURCE_DIR}/cmake/wrap_text.cmake
      DEPENDS ${CMAKE_BINARY_DIR}/shaders/${sh}.h ${CMAKE_SOURCE_DIR}/cmake/wrap_text.cmake
      VERBATIM)
    list(APPEND GH_SHADER_HEADERS ${out})
  endforeach()
endif()
# The same shaders in HLSL for Direct3D 12 (Windows without Vulkan): built in as text, compiled when the game
# starts. glslangValidator checks the HLSL at build time so a typo shows here rather than on a Windows PC.
set(out ${CMAKE_BINARY_DIR}/shaders/model.hlsl.h)
add_custom_command(OUTPUT ${out}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders
  COMMAND ${GLSLANG} -D --quiet -e VSMain -S vert -V -o ${out}.vs.check ${CMAKE_SOURCE_DIR}/shaders/model.hlsl
  COMMAND ${GLSLANG} -D --quiet -e PSMain -S frag -V -o ${out}.ps.check ${CMAKE_SOURCE_DIR}/shaders/model.hlsl
  COMMAND ${CMAKE_COMMAND} -DIN=${CMAKE_SOURCE_DIR}/shaders/model.hlsl -DOUT=${out} -DVAR=model_hlsl -DNAME=model.hlsl -P ${CMAKE_SOURCE_DIR}/cmake/wrap_text.cmake
  DEPENDS ${CMAKE_SOURCE_DIR}/shaders/model.hlsl ${CMAKE_SOURCE_DIR}/cmake/wrap_text.cmake
  VERBATIM)
list(APPEND GH_SHADER_HEADERS ${out})
add_custom_target(gh_shaders DEPENDS ${GH_SHADER_HEADERS})

set(GH_WIN_RESOURCES)
if(WIN32)
  enable_language(RC)
  set(GH_WIN_RESOURCES src/win/gearhead.rc)  # icon, version info, manifest (DPI aware, UTF-8 code page)
endif()
add_executable(gearhead WIN32 src/main.cpp src/render3d.cpp src/feltface.cpp src/feltportraits.cpp ${GH_CORE_SOURCES} ${GH_WIN_RESOURCES})
target_include_directories(gearhead PRIVATE src third_party ${CMAKE_BINARY_DIR})
add_dependencies(gearhead gh_shaders)
target_link_libraries(gearhead PRIVATE SDL3::SDL3-static)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(gearhead PRIVATE -Wall -Wextra)
endif()
if(MINGW)
  target_link_options(gearhead PRIVATE -static -static-libgcc -static-libstdc++)
endif()

if(GH_TESTS)
  enable_testing()
  add_executable(gh_tests tests/test_main.cpp src/feltface.cpp ${GH_CORE_SOURCES})
  target_include_directories(gh_tests PRIVATE src tests third_party)
  target_link_libraries(gh_tests PRIVATE SDL3::SDL3-static)
  set(GH_TEST_ASSETS "${CMAKE_SOURCE_DIR}/assets/out" CACHE PATH "Asset pack the unit tests load")
  target_compile_definitions(gh_tests PRIVATE GH_DEFAULT_ASSETS="${GH_TEST_ASSETS}" GH_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME unit COMMAND gh_tests)
  if(MINGW)  # gh_tests.exe goes in the Windows test kit, so it needs no MinGW DLLs either
    target_link_options(gh_tests PRIVATE -static -static-libgcc -static-libstdc++)
  endif()
  if(NOT MINGW)  # career pacing check: gh_pacesim <assets> [1 = add Chapter 2 stand-ins]
    add_executable(gh_talk tools/talk_tool.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_talk PRIVATE src third_party)
    target_link_libraries(gh_talk PRIVATE SDL3::SDL3-static)
    add_executable(gh_pacesim tools/pacesim.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_pacesim PRIVATE src third_party)
    target_link_libraries(gh_pacesim PRIVATE SDL3::SDL3-static)
    # career bot (gap check P1, economy B1): gh_careerbot <assets> [careers] [owner] [december] [crew] [profile]; src/careersim.h
    add_executable(gh_careerbot tools/careerbot.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_careerbot PRIVATE src third_party)
    target_link_libraries(gh_careerbot PRIVATE SDL3::SDL3-static)
    # picture sheets of the Enhanced 3D people (src/people.h): gh_people_sheet out.png [crowd|staff|poses|lot] [seed];
    # felt face test frames: gh_people_sheet felt <pack> <model.gltf> <out dir> [size] [fps]
    add_executable(gh_people_sheet tools/people_sheet.cpp tools/felt_demo.cpp src/feltface.cpp src/render3d.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_people_sheet PRIVATE src third_party ${CMAKE_BINARY_DIR})
    add_dependencies(gh_people_sheet gh_shaders)
    target_link_libraries(gh_people_sheet PRIVATE SDL3::SDL3-static)
    # picture sheets of the holiday dressing (src/holidaydeco.h): gh_holiday_sheet pack out.png [lot] [holiday ...]
    # pictures of a vehicle with chosen parts fitted: gh_part_sheet pack out.png folder ids yaw pitch dist [focus] [nobody]
    add_executable(gh_part_sheet tools/part_sheet.cpp src/render3d.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_part_sheet PRIVATE src third_party ${CMAKE_BINARY_DIR})
    add_dependencies(gh_part_sheet gh_shaders)
    target_link_libraries(gh_part_sheet PRIVATE SDL3::SDL3-static)
    add_executable(gh_holiday_sheet tools/holiday_sheet.cpp src/render3d.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_holiday_sheet PRIVATE src third_party ${CMAKE_BINARY_DIR})
    add_dependencies(gh_holiday_sheet gh_shaders)
    target_link_libraries(gh_holiday_sheet PRIVATE SDL3::SDL3-static)
    # remodel helper: gh_remodel export|make (see tools/remodel_cli.cpp)
    add_executable(gh_remodel tools/remodel_cli.cpp ${GH_CORE_SOURCES})
    target_include_directories(gh_remodel PRIVATE src third_party)
    target_link_libraries(gh_remodel PRIVATE SDL3::SDL3-static)
  endif()
endif()
