# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# DuoSpool build (D-40, D-41). Internal targets: ds_core, the freestanding machine core (src/core), ds_text, the canonical record
# printer (src/text, links ds_core, prints and never parses), ds_runner, the conformance runner (tests/conformance, never installed), ds_headless, the user binary
# duospool-run (src/runner), ds_fuzz_replay, the engine-free replay driver of the two fuzz targets (tests/fuzz, never installed) and ds_bench, the named-workload benchmark (tests/bench, never installed). Dependencies point one way: ds_runner -> ds_text -> ds_core, and the runner reaches the core and the printer through the
# internal include directories src/core and src/text only. The static archive duospool is the core compiled again plus the wrapper of src/api behind the one public header
# include/duospool/duospool.h, which is provisional 0.x with no stability promise (record 0003, D-239, D-248).
# What is installed (plan 06-05; D-236, D-258): the archive lib/libduospool.a, the header include/duospool/duospool.h, the hand-written relocatable pkg-config file lib/pkgconfig/duospool.pc,
# bin/duospool-run and the two LICENSE files under share/doc/duospool. NOTHING else is installed: no fixture or ROM, no ds_runner, ds_canary or toy, no internal header, no shared library, no CMake package
# config, no tarball. The preset release is the only package and benchmark build preset. The scripts install only into a scratch prefix (scripts/pkg-install).
# Compiler flags come from the presets in CMakePresets.json through two cache variables, so each preset adds to the shared
# warning set instead of replacing it: DS_WARNING_FLAGS (the warning set, in the hidden base preset) and DS_EXTRA_FLAGS
# (per preset: -fwrapv on the gate presets, the sanitizer flags on a later preset). A plain cmake call without a preset
# builds with the compiler defaults and no warning gate; the gate is the preset.
cmake_minimum_required(VERSION 3.25)
project(duospool C)
include(GNUInstallDirs)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(DS_WARNING_FLAGS "" CACHE STRING "Warning flags shared by every preset")
set(DS_EXTRA_FLAGS "" CACHE STRING "Per-preset flags (wrap semantics, sanitizers)")
separate_arguments(DS_FLAG_LIST NATIVE_COMMAND "${DS_WARNING_FLAGS} ${DS_EXTRA_FLAGS}")
add_compile_options(${DS_FLAG_LIST})

# The sanitize preset (D-41, D-83): the -fsanitize flags must reach the link line as well as the compile line, or the runtime is
# not linked. Only those flags are repeated at link time (a warning flag there would only draw unused-argument noise).
# DS_SANITIZE says that sanitizers are on: it adds the canary executable below, which exists to prove the sanitizers report.
set(DS_SANITIZE OFF CACHE BOOL "Sanitizers are on: build the planted canaries (ds_canary)")
separate_arguments(DS_EXTRA_LIST NATIVE_COMMAND "${DS_EXTRA_FLAGS}")
foreach(flag IN LISTS DS_EXTRA_LIST)
  if(flag MATCHES "^-fsanitize")
    add_link_options("${flag}")
  endif()
endforeach()

# the build id printed in the [core] table of a record; a build that does not set it prints the literal "unset" (D-53)
set(DS_BUILD_ID "unset" CACHE STRING "Build id printed in the run record")

file(GLOB DS_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c)
add_library(ds_core STATIC ${DS_CORE_SOURCES})
target_include_directories(ds_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)

# The public archive (D-239, D-248, D-249): the core sources compiled a second time (about 0.7 s) plus the wrapper of src/api, with hidden visibility and position independent code,
# so the twelve duospool_ functions of the public header are the only default-visibility symbols. ds_text is not in it. The ds_ symbols stay link-visible in a static archive, which
# cannot hide them portably: the header is the contract and scripts/public-api-check reads the archive. The toy-control targets below never touch it.
file(GLOB DS_API_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/api/*.c)
add_library(duospool STATIC ${DS_CORE_SOURCES} ${DS_API_SOURCES})
target_include_directories(duospool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(duospool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
set_target_properties(duospool PROPERTIES C_VISIBILITY_PRESET hidden POSITION_INDEPENDENT_CODE ON)

# The in-tree tests of the public header (D-241 to D-245, not the independent consumer): a host program linked to the duospool archive only, which also reads the private ds_core.h,
# ds_obs.h and ds_serial.h through src/core for its comparison cases. Every preset builds it, so the gate and the sanitize presets both run it (scripts/check, stage public-api).
add_executable(ds_api_test tests/api/api_test.c)
target_link_libraries(ds_api_test PRIVATE duospool)
target_include_directories(ds_api_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core)

file(GLOB DS_TEXT_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/text/*.c)
add_library(ds_text STATIC ${DS_TEXT_SOURCES})
target_include_directories(ds_text PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/text)
target_link_libraries(ds_text PUBLIC ds_core)
target_compile_definitions(ds_text PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"")

# The allocation-counting shim (D-42, D-46): linked into the runner of the gate presets (DS_ALLOC_SHIM ON) so that the alloc_zero cases
# can count allocator calls around ds_boot. The sanitize preset turns it OFF, because the sanitizer runtime owns the allocator; the
# runner is told by the DS_ALLOC_SHIM definition, and in that build the two alloc_zero cases fail (they are excluded from that mode
# only, tests/conformance/EXCLUDED_IN_MODE). The core never sees the shim: it is a source of the runner and of the toy runners only.
set(DS_ALLOC_SHIM ON CACHE BOOL "Link the allocation-counting shim into the runner")
set(DS_SHIM_SOURCES "")
set(DS_SHIM_DEFINITION "DS_ALLOC_SHIM=0")
if(DS_ALLOC_SHIM)
  set(DS_SHIM_SOURCES tests/conformance/allocshim.c)
  set(DS_SHIM_DEFINITION "DS_ALLOC_SHIM=1")
endif()

# The runner sources: runner.c (reader, boot kinds, main) and one file per family of case kinds; synth.c holds the image recipes.
# Plan 11 added mapkinds.c (moved out of runner.c) and refkinds.c, plan 13 digkinds.c, plan 14 reckinds.c, plan 16 ilvkinds.c, plan 17 fixlist.c, plan 03-03 hashkinds.c (the content identity kinds, moved out of runner.c), plan 03-10 sweepkinds.c (the mutation sweep) and obskinds.c (the observer kinds), plan 03-20 buskinds.c (the bus kinds).
# Plan 03-26 added chunkkinds.c (the chunk_equiv kind) and randprog.c (the in-process random programs), plan 03-27 inputkinds.c (the input schedule of a case and the input refusal rows), plan 03-30 snapkinds.c (the snapshot and restore kinds), the code review fixes reviewkinds.c (brk_irq_sample, dev_record_pc); the toy runners below use the same list.
# Plan 06-02 (D-256) added src/runner/script.c, the one parser of the .dsin input script, and tests/conformance/scriptkinds.c (the kinds that test it): src/runner is a private include directory of ds_runner and of the toy runner objects, so the runner and a toy compile the same list.
set(DS_RUNNER_SOURCES
  tests/conformance/runner.c tests/conformance/profkinds.c tests/conformance/allockinds.c tests/conformance/mapkinds.c
  tests/conformance/refkinds.c tests/conformance/redkinds.c tests/conformance/powkinds.c tests/conformance/stepkinds.c
  tests/conformance/digkinds.c tests/conformance/reckinds.c tests/conformance/ilvkinds.c tests/conformance/fixlist.c
  tests/conformance/spinkinds.c tests/conformance/synth.c tests/conformance/hashkinds.c tests/conformance/guestkinds.c
  tests/conformance/sweepkinds.c tests/conformance/obskinds.c tests/conformance/cpukinds.c tests/conformance/buskinds.c
  tests/conformance/chunkkinds.c tests/conformance/randprog.c tests/conformance/inputkinds.c tests/conformance/snapkinds.c tests/conformance/reviewkinds.c tests/conformance/videokinds.c tests/conformance/vdckinds.c
  tests/conformance/psgkinds.c tests/conformance/audiokinds.c
  src/runner/script.c tests/conformance/scriptkinds.c)
add_executable(ds_runner ${DS_RUNNER_SOURCES} ${DS_SHIM_SOURCES})
target_link_libraries(ds_runner PRIVATE ds_text ds_core)
target_include_directories(ds_runner PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/runner)
target_compile_definitions(ds_runner PRIVATE ${DS_SHIM_DEFINITION})

# The headless runner (plan 06-03; D-250 to D-257): the user binary duospool-run, in the default build so that every preset compiles it. It links ds_text and ds_core only (no new dependency), reads the one .dsin parser of
# src/runner/script.c and reaches the public header include/duospool/duospool.h for the ABI number macro only. It is the in-tree runner of the private core, installed as bin/duospool-run by the package plan (06-05, the install rules below) and not the independent
# installed-package consumer. The outcome names come from src/runner/outcomes.def, which the conformance runner shares through the same include directory. verify.c (plan 06-04) is the verify path: --verify DIR and the final outcome of a run.
add_executable(ds_headless src/runner/main.c src/runner/artifact.c src/runner/dsv1.c src/runner/script.c src/runner/verify.c src/runner/summary.c)
set_target_properties(ds_headless PROPERTIES OUTPUT_NAME duospool-run)
target_link_libraries(ds_headless PRIVATE ds_text ds_core)
target_include_directories(ds_headless PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/runner ${CMAKE_CURRENT_SOURCE_DIR}/include)

# The install rules (plan 06-05; D-236, D-246, D-258): exactly the five items listed in the head comment, each by an explicit name (the header is installed by its path, never by a glob).
# The directories come from GNUInstallDirs, so the library directory is never assumed to be lib: a platform that says lib64 or lib/<triple> gets it. The pkg-config file is hand-written
# (packaging/duospool.pc.in) and relocatable: its prefix is the directory of the file plus the relative path from the pkgconfig directory up to the prefix, so no absolute install prefix is
# baked into it. The package version is 0.N.0 with N read from DUOSPOOL_ABI_VERSION in the header (one source of the number, D-246). The scripts install only into a scratch prefix.
if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}" OR IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
  message(FATAL_ERROR "CMAKE_INSTALL_LIBDIR and CMAKE_INSTALL_INCLUDEDIR must be relative to the install prefix: the pkg-config file is relocatable")
endif()
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/duospool/duospool.h" DS_ABI_LINE REGEX "^#define DUOSPOOL_ABI_VERSION [0-9]+u")
list(LENGTH DS_ABI_LINE DS_ABI_LINE_COUNT)
if(NOT DS_ABI_LINE_COUNT EQUAL 1)
  message(FATAL_ERROR "include/duospool/duospool.h must hold exactly one #define DUOSPOOL_ABI_VERSION N followed by u, found ${DS_ABI_LINE_COUNT}")
endif()
string(REGEX REPLACE "^#define DUOSPOOL_ABI_VERSION ([0-9]+)u.*$" "\\1" DS_ABI_NUMBER "${DS_ABI_LINE}")
set(DS_PACKAGE_VERSION "0.${DS_ABI_NUMBER}.0")
# both ends lie under a full path: a bare "/" is not one on Windows
file(RELATIVE_PATH DS_PC_PREFIX_REL "${CMAKE_CURRENT_BINARY_DIR}/prefix/${CMAKE_INSTALL_LIBDIR}/pkgconfig" "${CMAKE_CURRENT_BINARY_DIR}/prefix")
string(REGEX REPLACE "/$" "" DS_PC_PREFIX_REL "${DS_PC_PREFIX_REL}")
configure_file(packaging/duospool.pc.in "${CMAKE_CURRENT_BINARY_DIR}/duospool.pc" @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/duospool/duospool.h")

install(TARGETS duospool ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
install(TARGETS ds_headless RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES include/duospool/duospool.h DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/duospool")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/duospool.pc" DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig")
install(FILES LICENSE-APACHE LICENSE-0BSD DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/doc/duospool")

# The fuzz fast path (plan 06-07; D-265 to D-269): the targets loader and script (and checkpoint, below), written as plain functions in tests/fuzz (test code, never src/core or src/api). The loader target reaches the library through the PUBLIC
# header only: ds_fuzz_replay links the duospool archive, whose public include directory is include/, and gets neither src/core nor src/api on its include path, so a harness that reached for ds_core.h would not compile.
# The script target fuzzes ds_script_parse of src/runner/script.c, which needs ds_core.h for its static asserts, so that one file is compiled as its own object library with src/core visible to it alone.
# ds_fuzz_replay is built in every preset with no fuzz engine (the fast gate runs it under the sanitize preset); it is never installed. The option DS_FUZZ (the fuzz preset, clang) also builds these libFuzzer
# executables: ds_fuzz_loader, ds_fuzz_script and ds_fuzz_checkpoint (and ds_fuzz_state for the save-state load path) from the one shim tests/fuzz/libfuzzer_main.c and a compile-time entry define; they link the libFuzzer runtime with -fsanitize=fuzzer, or the archive named by
# DS_LIBFUZZER_ARCHIVE (macOS, best effort, unclaimed: Apple clang ships no libFuzzer runtime, and Linux CI is the authority). The fast gate never builds them.
add_library(ds_fuzz_script_parser OBJECT src/runner/script.c)
target_include_directories(ds_fuzz_script_parser PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/runner)
# The fuzz target of the provider restore (REFU-03): the LibFuturo adapter is the fuzzed surface, so its source is compiled straight into the target (the fuzz preset does not build the LibFuturo library).
# ds_checkpoint_fuzz is the seeded, fixed-iteration run of the fast gate (stage checkpoint-fuzz, under the sanitize preset) and ds_fuzz_replay replays its seeds and regression files. The adapter does not
# compile for a target without a target tag (its #error), whatever DUOSPOOL_BUILD_LIBFUTURO says, so the checkpoint target and its two users exist only for the tagged targets below; on every other target
# ds_fuzz_replay has the loader and script targets alone. Keep this list with the #if chain of hosts/libfuturo/libfuturo_adapter.c (stage checkpoint-fuzz configures a tagless system to hold the guard).
set(DS_LF_HAS_TARGET_TAG OFF)
if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin)$" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|aarch64|arm64)$")
  set(DS_LF_HAS_TARGET_TAG ON)
endif()
add_executable(ds_fuzz_replay tests/fuzz/replay_main.c tests/fuzz/target_loader.c tests/fuzz/target_script.c tests/fuzz/plant.c $<TARGET_OBJECTS:ds_fuzz_script_parser>)
target_link_libraries(ds_fuzz_replay PRIVATE duospool)
target_include_directories(ds_fuzz_replay PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz ${CMAKE_CURRENT_SOURCE_DIR}/src/runner)
if(DS_LF_HAS_TARGET_TAG)
  add_library(ds_fuzz_checkpoint_target OBJECT tests/fuzz/target_checkpoint.c hosts/libfuturo/libfuturo_adapter.c)
  target_include_directories(ds_fuzz_checkpoint_target PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/hosts/libfuturo
                             ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz)
  add_executable(ds_checkpoint_fuzz tests/fuzz/checkpoint_fuzz.c $<TARGET_OBJECTS:ds_fuzz_checkpoint_target>)
  target_link_libraries(ds_checkpoint_fuzz PRIVATE duospool)
  target_include_directories(ds_checkpoint_fuzz PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz)
  target_sources(ds_fuzz_replay PRIVATE $<TARGET_OBJECTS:ds_fuzz_checkpoint_target>)
  target_compile_definitions(ds_fuzz_replay PRIVATE DS_FUZZ_HAS_CHECKPOINT)
endif()

set(DS_FUZZ OFF CACHE BOOL "Also build the libFuzzer executables ds_fuzz_loader, ds_fuzz_script, ds_fuzz_checkpoint and ds_fuzz_state (the fuzz preset)")
set(DS_LIBFUZZER_ARCHIVE "" CACHE FILEPATH "A libFuzzer archive to link by explicit path instead of -fsanitize=fuzzer (macOS best effort, unclaimed)")
if(DS_FUZZ)
  set(fuzz_engine_targets loader script)
  if(DS_LF_HAS_TARGET_TAG)
    list(APPEND fuzz_engine_targets checkpoint)
  endif()
  foreach(fuzz_target IN LISTS fuzz_engine_targets)
    set(fuzz_sources tests/fuzz/libfuzzer_main.c tests/fuzz/plant.c)
    if(fuzz_target STREQUAL "checkpoint") # the target and the adapter come as one object library
      list(APPEND fuzz_sources $<TARGET_OBJECTS:ds_fuzz_checkpoint_target>)
    else()
      list(APPEND fuzz_sources tests/fuzz/target_${fuzz_target}.c)
    endif()
    if(fuzz_target STREQUAL "script")
      list(APPEND fuzz_sources $<TARGET_OBJECTS:ds_fuzz_script_parser>)
    endif()
    add_executable(ds_fuzz_${fuzz_target} ${fuzz_sources})
    target_compile_definitions(ds_fuzz_${fuzz_target} PRIVATE "DS_FUZZ_ENTRY=ds_fuzz_${fuzz_target}")
    target_link_libraries(ds_fuzz_${fuzz_target} PRIVATE duospool)
    target_include_directories(ds_fuzz_${fuzz_target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz ${CMAKE_CURRENT_SOURCE_DIR}/src/runner)
    if(DS_LIBFUZZER_ARCHIVE)
      target_link_libraries(ds_fuzz_${fuzz_target} PRIVATE "${DS_LIBFUZZER_ARCHIVE}" c++)
    else()
      target_link_options(ds_fuzz_${fuzz_target} PRIVATE -fsanitize=fuzzer)
    endif()
  endforeach()
  # the save-state load path: its sources include the libretro adapter itself (tests/state/state_host.h), and ds_fuzz_state_seed writes the engine's seed at run time, so no state is committed
  set(state_sources tests/fuzz/target_state.c hosts/libretro/ds_state.c)
  add_executable(ds_fuzz_state tests/fuzz/libfuzzer_main.c tests/fuzz/plant.c ${state_sources})
  target_compile_definitions(ds_fuzz_state PRIVATE DS_FUZZ_ENTRY=ds_fuzz_state)
  add_executable(ds_fuzz_state_seed tests/fuzz/state_seed.c ${state_sources} tests/fuzz/plant.c)
  foreach(state_target IN ITEMS ds_fuzz_state ds_fuzz_state_seed)
    target_link_libraries(${state_target} PRIVATE duospool)
    target_include_directories(${state_target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/fuzz ${CMAKE_CURRENT_SOURCE_DIR}/tests/state ${CMAKE_CURRENT_SOURCE_DIR}/hosts/libretro ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
  endforeach()
  if(DS_LIBFUZZER_ARCHIVE)
    target_link_libraries(ds_fuzz_state PRIVATE "${DS_LIBFUZZER_ARCHIVE}" c++)
  else()
    target_link_options(ds_fuzz_state PRIVATE -fsanitize=fuzzer)
  endif()
endif()

# The named-workload benchmark (plan 06-08; D-271 to D-274): ds_bench, a host tool like ds_runner (a wall clock is legal in tests/bench and nowhere in src/core or src/api), never installed, with no dependency beyond ds_core and the DSV1 reading of src/runner/dsv1.c.
# The three bench sources and dsv1.c are an object library (excluded from the default build) so that the toy bench executables below can link the same objects against a mutated core. ds_bench refuses a timed run on a build it cannot trust, so it must know
# the state of the build: DS_BENCH_FLAGS_OPTIMIZED is 1 when the LAST optimisation flag of the effective flags is -O1, -O2, -O3, -Os, -Oz or -Ofast (-O0, -Og and no flag at all are not optimised), DS_BENCH_FLAGS_SANITIZED is 1 when any flag is
# -fsanitize, DS_BENCH_ALLOC_SHIM is the option DS_ALLOC_SHIM, and bench.c reads the compiler macros as well. Check mode and the canned-clock mode run in any build; only measure mode refuses (BENCH_UNOPTIMIZED, BENCH_SANITIZER, BENCH_ALLOC_SHIM).
string(TOUPPER "${CMAKE_BUILD_TYPE}" DS_BENCH_BUILD_TYPE)
set(DS_BENCH_FLAG_TEXT "${DS_WARNING_FLAGS} ${DS_EXTRA_FLAGS} ${CMAKE_C_FLAGS}")
if(DS_BENCH_BUILD_TYPE)
  set(DS_BENCH_FLAG_TEXT "${DS_BENCH_FLAG_TEXT} ${CMAKE_C_FLAGS_${DS_BENCH_BUILD_TYPE}}")
endif()
set(DS_BENCH_OPTIMIZED 0)
string(REGEX MATCHALL "(^| )-O[0-9a-z]*" DS_BENCH_O_FLAGS "${DS_BENCH_FLAG_TEXT}")
if(DS_BENCH_O_FLAGS)
  list(GET DS_BENCH_O_FLAGS -1 DS_BENCH_LAST_O)
  string(STRIP "${DS_BENCH_LAST_O}" DS_BENCH_LAST_O)
  if(DS_BENCH_LAST_O MATCHES "^-O(1|2|3|s|z|fast)$")
    set(DS_BENCH_OPTIMIZED 1)
  endif()
endif()
set(DS_BENCH_SANITIZED 0)
if(DS_BENCH_FLAG_TEXT MATCHES "-fsanitize")
  set(DS_BENCH_SANITIZED 1)
endif()
set(DS_BENCH_SHIM 0)
if(DS_ALLOC_SHIM)
  set(DS_BENCH_SHIM 1)
endif()
add_library(ds_bench_objs OBJECT EXCLUDE_FROM_ALL tests/bench/bench.c tests/bench/bench_clock.c tests/bench/bench_stats.c src/runner/dsv1.c)
target_include_directories(ds_bench_objs PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/runner ${CMAKE_CURRENT_SOURCE_DIR}/tests/bench)
target_compile_definitions(ds_bench_objs PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" DS_BENCH_FLAGS_OPTIMIZED=${DS_BENCH_OPTIMIZED} DS_BENCH_FLAGS_SANITIZED=${DS_BENCH_SANITIZED} DS_BENCH_ALLOC_SHIM=${DS_BENCH_SHIM})
add_executable(ds_bench $<TARGET_OBJECTS:ds_bench_objs>)
target_link_libraries(ds_bench PRIVATE ds_core)

# The toys that also get a bench executable (tests/bench/TOYS, one name per line, # comments): for each name the toy loop below adds ds_toy_bench_NAME, the bench objects linked with the core objects of the toy (the mutated unit in place of the
# live one) and nothing of the conformance runner. The fast gate runs it to show that a fast but wrong core turns the benchmark red. A name that is not a toy rule is a configure error.
set(DS_BENCH_TOYS "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/bench/TOYS")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/bench/TOYS")
  file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/tests/bench/TOYS" DS_BENCH_TOY_LINES)
  foreach(toy_line IN LISTS DS_BENCH_TOY_LINES)
    string(STRIP "${toy_line}" toy_line)
    if(NOT toy_line STREQUAL "" AND NOT toy_line MATCHES "^#")
      if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/controls/${toy_line}/RULE")
        message(FATAL_ERROR "tests/bench/TOYS names ${toy_line}, which is not a toy rule (tests/controls/NAME/RULE)")
      endif()
      list(APPEND DS_BENCH_TOYS "${toy_line}")
    endif()
  endforeach()
endif()

# Toy control runners (D-85, D-55, D-176 lever 1): one runner per tests/controls/NAME/RULE, each linked from the ds_core sources with the one file
# named by the rule's file= line replaced by a generated variant of the live file. scripts/control-mutate writes that variant to
# ${CMAKE_BINARY_DIR}/controls/NAME/ before the build, so the source is marked GENERATED and need not exist at configure time. A
# toy is its own executable target (ds_toy_NAME), excluded from the default build, and never touches ds_core: it links its own objects.
# The runner, shim and text sources and each core source are compiled ONCE into object libraries (ds_toy_runner_objs and ds_toy_core_FILE, same flags
# and definitions that every toy source had before), and a toy links all of them but the core object it replaces, so only the mutated unit is compiled
# per toy and a header edit recompiles every unit once and not once per toy. The headers resolve through the private include directories of the objects.
add_library(ds_toy_runner_objs OBJECT EXCLUDE_FROM_ALL ${DS_RUNNER_SOURCES} ${DS_SHIM_SOURCES} ${DS_TEXT_SOURCES})
target_include_directories(ds_toy_runner_objs PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/text ${CMAKE_CURRENT_SOURCE_DIR}/src/runner)
target_compile_definitions(ds_toy_runner_objs PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" ${DS_SHIM_DEFINITION})
foreach(core_source IN LISTS DS_CORE_SOURCES)
  get_filename_component(core_base "${core_source}" NAME_WE)
  add_library(ds_toy_core_${core_base} OBJECT EXCLUDE_FROM_ALL "${core_source}")
  target_include_directories(ds_toy_core_${core_base} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/text)
  target_compile_definitions(ds_toy_core_${core_base} PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" ${DS_SHIM_DEFINITION})
endforeach()
file(GLOB DS_CONTROL_RULES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/controls/*/RULE)
foreach(rule IN LISTS DS_CONTROL_RULES)
  get_filename_component(rule_dir "${rule}" DIRECTORY)
  get_filename_component(name "${rule_dir}" NAME)
  # an edit of a rule (the file= line may change) reconfigures; the glob alone only sees a rule added or removed
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rule}")
  file(STRINGS "${rule}" rule_file_lines REGEX "^file=")
  list(LENGTH rule_file_lines rule_file_count)
  if(NOT rule_file_count EQUAL 1)
    message(FATAL_ERROR "tests/controls/${name}/RULE must have exactly one file= line, found ${rule_file_count}")
  endif()
  string(REGEX REPLACE "^file=" "" rule_file "${rule_file_lines}")
  set(live_source "${CMAKE_CURRENT_SOURCE_DIR}/${rule_file}")
  if(NOT live_source IN_LIST DS_CORE_SOURCES)
    message(FATAL_ERROR "tests/controls/${name}/RULE names ${rule_file}, which is not a source of ds_core")
  endif()
  get_filename_component(rule_base "${rule_file}" NAME)
  set(toy_source "${CMAKE_BINARY_DIR}/controls/${name}/${rule_base}")
  set_source_files_properties("${toy_source}" PROPERTIES GENERATED TRUE)
  set(toy_objects $<TARGET_OBJECTS:ds_toy_runner_objs>)
  set(toy_core_objects "")
  foreach(core_source IN LISTS DS_CORE_SOURCES)
    if(NOT core_source STREQUAL live_source)
      get_filename_component(core_base "${core_source}" NAME_WE)
      list(APPEND toy_objects $<TARGET_OBJECTS:ds_toy_core_${core_base}>)
      list(APPEND toy_core_objects $<TARGET_OBJECTS:ds_toy_core_${core_base}>)
    endif()
  endforeach()
  add_executable(ds_toy_${name} EXCLUDE_FROM_ALL ${toy_objects} "${toy_source}")
  target_include_directories(ds_toy_${name} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/text)
  target_compile_definitions(ds_toy_${name} PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" ${DS_SHIM_DEFINITION})
  if(name IN_LIST DS_BENCH_TOYS)
    add_executable(ds_toy_bench_${name} EXCLUDE_FROM_ALL $<TARGET_OBJECTS:ds_bench_objs> ${toy_core_objects} "${toy_source}")
    target_include_directories(ds_toy_bench_${name} PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src/core ${CMAKE_CURRENT_SOURCE_DIR}/src/text)
    target_compile_definitions(ds_toy_bench_${name} PRIVATE "DS_BUILD_ID=\"${DS_BUILD_ID}\"" ${DS_SHIM_DEFINITION})
  endif()
endforeach()

# The libretro host adapter (phase 14; LR-01, LR-02): a loadable core module and its headless harness under hosts/libretro, built only
# when the option is on (the gate preset turns it on). It links the public archive duospool and adds no dependency; the harness links
# only ${CMAKE_DL_LIBS} and the project-owned src/core/sha256.c and never the core or the module, so dlopen is the loadability proof.
set(DUOSPOOL_BUILD_LIBRETRO OFF CACHE BOOL "Build the libretro core and its headless harness (hosts/libretro)")
# The harness and the adapter's harness-only input diagnostic are test artifacts: the gate and sanitize presets turn this on. A product
# build that sets DUOSPOOL_BUILD_LIBRETRO without it gets the module only, exporting the public API and no diagnostic.
set(DUOSPOOL_LIBRETRO_TEST OFF CACHE BOOL "Build the libretro harness and its adapter diagnostic (test builds only)")
if(DUOSPOOL_BUILD_LIBRETRO)
  add_subdirectory(hosts/libretro)
endif()

# The LibFuturo host adapter (phase 15; LF-01): a static adapter over the public archive and its headless fit-check under
# hosts/libfuturo, built only when the option is on (the gate and sanitize presets turn it on). It links the public archive
# duospool and adds no dependency; the fit-check links the project-owned src/core/sha256.c and never a private core header for
# the adapter itself.
set(DUOSPOOL_BUILD_LIBFUTURO OFF CACHE BOOL "Build the LibFuturo adapter and its fit-check (hosts/libfuturo)")
# The fit-check is a test artifact: the gate and sanitize presets turn this on. A product build that sets
# DUOSPOOL_BUILD_LIBFUTURO without it gets the adapter library only.
set(DUOSPOOL_LIBFUTURO_TEST OFF CACHE BOOL "Build the LibFuturo fit-check (test builds only)")
if(DUOSPOOL_BUILD_LIBFUTURO)
  add_subdirectory(hosts/libfuturo)
endif()

# Planted canaries (D-55, D-83): ds_canary has three modes, each a defect that a live sanitizer must report (a heap overflow, a signed
# overflow, a signed left shift). It is built only when DS_SANITIZE is on, never links the core, and is run by conformance-run
# sanitize, which requires a non-zero exit and the sanitizer's own message from each mode.
if(DS_SANITIZE)
  add_executable(ds_canary tests/conformance/canary.c)
endif()
