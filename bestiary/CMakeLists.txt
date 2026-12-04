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

foreach(language IN ITEMS en it)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/locales/${language}.json" locale_hex HEX)
  string(REGEX REPLACE "(..)" "0x\\1,\n" locale_${language}_bytes "${locale_hex}")
endforeach()
configure_file(src/locale_defaults.hpp.in generated/locale_defaults.hpp @ONLY)

add_library(bestiary_core STATIC
  src/catalog.cpp
  src/locale.cpp
  src/portraits.cpp
  ../shared/owned-model-raster/raster.cpp
  ../robot-salvage/third_party/openrac/common/json.cpp
)
target_include_directories(bestiary_core PUBLIC src PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
  ../robot-salvage/third_party/openrac
)
target_compile_features(bestiary_core PUBLIC cxx_std_20)
target_link_libraries(bestiary_core PUBLIC ole32 shell32 windowscodecs)

openrac_add_mod(bestiary MANIFEST openrac-mod.json SOURCES src/mod.cpp)
target_link_libraries(bestiary PRIVATE bestiary_core)
get_target_property(package_dir bestiary OPENRAC_MOD_PACKAGE_DIR)
file(GLOB locale_files CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/locales/*.json")
foreach(locale_file IN LISTS locale_files)
  get_filename_component(locale_name "${locale_file}" NAME)
  configure_file("${locale_file}" "${package_dir}/locales/${locale_name}" COPYONLY)
endforeach()
configure_file(README.md "${package_dir}/README.md" COPYONLY)
configure_file(CATALOG.md "${package_dir}/README.catalog.md" COPYONLY)
configure_file(CHANGELOG.md "${package_dir}/CHANGELOG.md" COPYONLY)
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
