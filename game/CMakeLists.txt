set(_src ${PROJECT_SOURCE_DIR}/src)
set(_sources ${_src}/crazytaxi.cpp ${_src}/widescreen.cpp ${_src}/drawdistance.cpp ${_src}/achievements.cpp
    ${_src}/retroachievements.cpp)
if(CT_LINK_GAME)
  list(APPEND _sources ${_src}/devtools.cpp)
else()
  list(APPEND _sources ${_src}/builder.cpp ${_src}/gamelib_host.cpp)
endif()
dreamcomp_add_port(crazytaxi
  TITLE "Crazy Taxi"
  OUTPUT_NAME CrazyTaxiRecomp
  LAUNCHER_DIR ${PROJECT_SOURCE_DIR}/launcher
  ICON ${PROJECT_SOURCE_DIR}/res/icon_256.png
  ICON_ICO ${PROJECT_SOURCE_DIR}/res/icon.ico
  SOURCES ${_sources})
if(NOT TARGET crazytaxi_boot)
  return()
endif()
target_include_directories(crazytaxi_boot PRIVATE ${_src} ${PROJECT_SOURCE_DIR}/gamelib)
target_compile_definitions(crazytaxi_boot PRIVATE CT_VERSION="${PROJECT_VERSION}")
target_link_libraries(crazytaxi_boot PRIVATE rl_achievements)
target_include_directories(crazytaxi_boot PRIVATE ${PROJECT_SOURCE_DIR}/lib/recomp_achievements/third_party/rcheevos/src/util)  # md5.h
set(CT_RA_TEST_HOST "" CACHE STRING "Development: a stand-in for retroachievements.org (tools/ra_test_server.py)")
if(CT_RA_TEST_HOST)
  target_compile_definitions(crazytaxi_boot PRIVATE CT_RA_TEST_HOST="${CT_RA_TEST_HOST}")
endif()
if(CT_LINK_GAME)
  return()
endif()
target_compile_definitions(crazytaxi_boot PRIVATE CT_GAME_LIBRARY)
target_link_libraries(crazytaxi_boot PRIVATE ${CMAKE_DL_LIBS})

# builder/ beside the program: everything src/builder.cpp needs. translator.id changes with the translator's
# own sources, so a changed translator rebuilds the game code even within one version.
set(_b $<TARGET_FILE_DIR:crazytaxi_boot>/builder)
set(_rt ${DREAMCOMP_DIR}/engine/runtime/include/dream/runtime)
file(GLOB_RECURSE _tsrc CONFIGURE_DEPENDS ${DREAMCOMP_DIR}/engine/translator/src/*.cpp
     ${DREAMCOMP_DIR}/engine/translator/include/*.h)
set(_all "")
foreach(f IN LISTS _tsrc)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${f})
  file(SHA256 ${f} _h)
  string(APPEND _all ${_h})
endforeach()
string(SHA256 _id "${_all}")
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/translator.id CONTENT "${_id}\n")
add_custom_target(crazytaxi_builder ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory ${_b}/include/dream/runtime/sh4 ${_b}/gamelib
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:dream-translate> ${CMAKE_CURRENT_BINARY_DIR}/translator.id ${_b}
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PROJECT_SOURCE_DIR}/gamelib/gamelib_abi.h ${PROJECT_SOURCE_DIR}/gamelib/gamelib.cpp ${_b}/gamelib
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_rt}/memory.h ${_rt}/fenv.h ${_b}/include/dream/runtime
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_rt}/sh4/abi.h ${_rt}/sh4/ctx.h ${_rt}/sh4/ops.h ${_b}/include/dream/runtime/sh4
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/crazytaxi.toml $<TARGET_FILE_DIR:crazytaxi_boot>
  DEPENDS dream-translate
  VERBATIM)
add_dependencies(crazytaxi_boot crazytaxi_builder)
if(WIN32)
  # What the Windows program compiles and links with; the zig that cross-compiles this build is the same version.
  add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/builder/winlib/link.args
    COMMAND python3 ${PROJECT_SOURCE_DIR}/tools/make_winlibs.py ${PROJECT_SOURCE_DIR}/build/zig/zig ${CMAKE_CURRENT_BINARY_DIR}/builder/winlib
    DEPENDS ${PROJECT_SOURCE_DIR}/tools/make_winlibs.py VERBATIM)
  add_custom_target(crazytaxi_winlib DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/builder/winlib/link.args)
  add_dependencies(crazytaxi_builder crazytaxi_winlib)
endif()
if(CT_ZIG_DIR)
  # A link in the build tree; tools/package.sh copies it for real.
  add_custom_command(TARGET crazytaxi_builder POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E create_symlink ${CT_ZIG_DIR} ${_b}/zig VERBATIM)
endif()
