# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# hosts/libretro - the libretro host adapter (phase 14; LR-01, LR-02). Built only when DUOSPOOL_BUILD_LIBRETRO is on (the gate and
# sanitize presets turn it on). duospool_libretro is a loadable MODULE over the public archive; the headless libretro_harness loads it
# with dlopen and links only ${CMAKE_DL_LIBS} and the project-owned src/core/sha256.c, never the core or the module, so the harness
# proves frontend-style loadability. The harness and its adapter diagnostic are test artifacts, built only when DUOSPOOL_LIBRETRO_TEST
# is on, so a product module exports no harness-only symbol. The inherited gate flags (warnings as errors) apply to both targets;
# nothing here restates them.

# ds_state.c is the save-state codec; it and state.inc (included by libretro.c) reach private src/core headers
add_library(duospool_libretro MODULE libretro.c ds_state.c)
target_link_libraries(duospool_libretro PRIVATE duospool)
target_include_directories(duospool_libretro PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
set_target_properties(duospool_libretro PROPERTIES
  PREFIX ""
  C_VISIBILITY_PRESET hidden)
# DS_BENCH_OPTIMIZED is computed in the top-level CMakeLists.txt from the effective flags (-Og and -O0 are not optimised); the build stamp
# that scripts/preview-guard reads uses it, because the compiler macro __OPTIMIZE__ is also set by -Og and -O1.
target_compile_definitions(duospool_libretro PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" DS_STAMP_OPTIMIZED=${DS_BENCH_OPTIMIZED})
# set only by scripts/release-preview; unset everywhere else
if(DS_RELEASE_ID)
  target_compile_definitions(duospool_libretro PRIVATE "DS_RELEASE_ID=\"${DS_RELEASE_ID}\"")
endif()
if(APPLE)
  set_target_properties(duospool_libretro PROPERTIES SUFFIX ".dylib")
endif()

if(DUOSPOOL_LIBRETRO_TEST)
  target_compile_definitions(duospool_libretro PRIVATE DS_LIBRETRO_TEST)
  add_executable(libretro_harness libretro_harness.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
  target_include_directories(libretro_harness PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_link_libraries(libretro_harness PRIVATE ${CMAKE_DL_LIBS})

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

  # the DC blocker's coefficient, 1/e settle and Q16 residual: header-only, so the test links no library (phase 52; DC-01, DC-04)
  add_executable(dc_block_test ${PROJECT_SOURCE_DIR}/tests/state/dc_block_test.c)
  target_include_directories(dc_block_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()
