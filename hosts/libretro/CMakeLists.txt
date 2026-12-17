# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# hosts/libretro - the libretro host adapter (phase 14; LR-01, LR-02). Built only when DUOSPOOL_BUILD_LIBRETRO is on (the gate and
# sanitize presets turn it on). duospool_libretro is a loadable MODULE over the public archive; the headless libretro_harness loads it
# with dlopen and links only ${CMAKE_DL_LIBS} and the project-owned src/core/sha256.c, never the core or the module, so the harness
# proves frontend-style loadability. The harness and its adapter diagnostic are test artifacts, built only when DUOSPOOL_LIBRETRO_TEST
# is on, so a product module exports no harness-only symbol. The inherited gate flags (warnings as errors) apply to both targets;
# nothing here restates them.

add_library(duospool_libretro MODULE libretro.c)
target_link_libraries(duospool_libretro PRIVATE duospool)
target_include_directories(duospool_libretro PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(duospool_libretro PROPERTIES
  PREFIX ""
  C_VISIBILITY_PRESET hidden)
# DS_BENCH_OPTIMIZED is computed in the top-level CMakeLists.txt from the effective flags (-Og and -O0 are not optimised); the build stamp
# that scripts/preview-guard reads uses it, because the compiler macro __OPTIMIZE__ is also set by -Og and -O1.
target_compile_definitions(duospool_libretro PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" DS_STAMP_OPTIMIZED=${DS_BENCH_OPTIMIZED})
if(APPLE)
  set_target_properties(duospool_libretro PROPERTIES SUFFIX ".dylib")
endif()

if(DUOSPOOL_LIBRETRO_TEST)
  target_compile_definitions(duospool_libretro PRIVATE DS_LIBRETRO_TEST)
  add_executable(libretro_harness libretro_harness.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
  target_include_directories(libretro_harness PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_link_libraries(libretro_harness PRIVATE ${CMAKE_DL_LIBS})
endif()

option(DUOSPOOL_LIBRETRO_STATE_PROOF "Build the local save-state feasibility module and harness" OFF)
if(DUOSPOOL_LIBRETRO_STATE_PROOF)
  add_library(duospool_libretro_state_proof MODULE libretro.c ds_state.c)
  target_link_libraries(duospool_libretro_state_proof PRIVATE duospool)
  target_include_directories(duospool_libretro_state_proof PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_compile_definitions(duospool_libretro_state_proof PRIVATE
    DS_LIBRETRO_STATE_PROOF "DS_BUILD_ID=\"${DS_BUILD_ID}\"" DS_STAMP_OPTIMIZED=${DS_BENCH_OPTIMIZED})
  set_target_properties(duospool_libretro_state_proof PROPERTIES PREFIX "" C_VISIBILITY_PRESET hidden)
  if(APPLE)
    set_target_properties(duospool_libretro_state_proof PROPERTIES SUFFIX ".dylib")
  endif()

  add_executable(libretro_state_proof_harness state_proof_harness.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
  target_include_directories(libretro_state_proof_harness PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_link_libraries(libretro_state_proof_harness PRIVATE ${CMAKE_DL_LIBS})

  # the field table includes libretro.c itself (tests/state/state_host.h), so it drives the real load path in one process
  add_executable(state_fields ${PROJECT_SOURCE_DIR}/tests/state/state_fields.c ds_state.c)
  target_include_directories(state_fields PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core ${PROJECT_SOURCE_DIR}/tests/state)
  target_link_libraries(state_fields PRIVATE duospool)

  add_executable(state_fuzz ${PROJECT_SOURCE_DIR}/tests/state/state_fuzz.c ${PROJECT_SOURCE_DIR}/tests/fuzz/target_state.c ds_state.c)
  target_include_directories(state_fuzz PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core ${PROJECT_SOURCE_DIR}/tests/state ${PROJECT_SOURCE_DIR}/tests/fuzz)
  target_link_libraries(state_fuzz PRIVATE duospool)

  # the golden rows (tests/state/golden.tsv): the same in-process adapter, plus a core instance the tool drives itself
  add_executable(state_golden ${PROJECT_SOURCE_DIR}/tests/state/state_golden.c ds_state.c)
  target_include_directories(state_golden PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core ${PROJECT_SOURCE_DIR}/tests/state)
  target_link_libraries(state_golden PRIVATE duospool)
endif()
