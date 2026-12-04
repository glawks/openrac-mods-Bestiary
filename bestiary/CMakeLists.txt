# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(OpenRACBestiary LANGUAGES CXX)
  find_package(OpenRACMod 1.43 REQUIRED)
  include(CTest)
endif()

if(NOT OPENRAC_MOD_PLATFORM STREQUAL "windows-x86_64")
  message(FATAL_ERROR "Bestiary currently targets Windows x64.")
endif()

add_library(bestiary_core STATIC
  src/catalog.cpp
  src/portraits.cpp
  ../shared/owned-model-raster/raster.cpp
  ../robot-salvage/third_party/openrac/common/json.cpp
)
target_include_directories(bestiary_core PUBLIC src PRIVATE ../robot-salvage/third_party/openrac)
target_compile_features(bestiary_core PUBLIC cxx_std_20)
target_link_libraries(bestiary_core PUBLIC ole32 shell32 windowscodecs)

openrac_add_mod(bestiary MANIFEST openrac-mod.json SOURCES src/mod.cpp)
target_link_libraries(bestiary PRIVATE bestiary_core)
get_target_property(package_dir bestiary OPENRAC_MOD_PACKAGE_DIR)
configure_file(README.md "${package_dir}/README.md" COPYONLY)
configure_file(CATALOG.md "${package_dir}/README.catalog.md" COPYONLY)
configure_file(../LICENSE "${package_dir}/LICENSE" COPYONLY)
if(MSVC)
  target_compile_options(bestiary_core PRIVATE /W4 /EHsc /utf-8)
  target_compile_options(bestiary PRIVATE /W4 /EHsc /utf-8)
endif()

if(BUILD_TESTING)
  add_executable(bestiary_test tests/bestiary_test.cpp src/mod.cpp)
  target_link_libraries(bestiary_test PRIVATE bestiary_core OpenRAC::mod)
  target_compile_definitions(bestiary_test PRIVATE OPENRAC_MOD_TARGET_MINOR=43)
  if(MSVC)
    target_compile_options(bestiary_test PRIVATE /W4 /EHsc /utf-8)
  endif()
  add_test(NAME bestiary_menu COMMAND bestiary_test)
endif()
