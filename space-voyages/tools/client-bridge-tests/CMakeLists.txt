cmake_minimum_required(VERSION 3.20)
project(space_voyages_client_bridge_tests LANGUAGES CXX)
include(CTest)
if(NOT EXISTS "${OPENRAC_CLIENT_SOURCE}/port/game/common/space_scene.cpp")
 message(FATAL_ERROR "OPENRAC_CLIENT_SOURCE must name the pinned client with the scene transport applied")
endif()
foreach(subject IN ITEMS lease pacing pcm)
 add_executable(scene_${subject}_test ${subject}_test.cpp)
 target_compile_features(scene_${subject}_test PRIVATE cxx_std_20)
 target_include_directories(scene_${subject}_test PRIVATE
  "${OPENRAC_CLIENT_SOURCE}/port" "${OPENRAC_CLIENT_SOURCE}/port/tests"
  "${OPENRAC_CLIENT_SOURCE}/port/game/common"
  "${OPENRAC_CLIENT_SOURCE}/port/game/common/include"
  "${OPENRAC_CLIENT_SOURCE}/sdk/include")
 add_test(NAME scene_${subject} COMMAND scene_${subject}_test)
endforeach()
target_sources(scene_pcm_test PRIVATE "${OPENRAC_CLIENT_SOURCE}/port/audio/transient_pcm.cpp")
