# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# hosts/libfuturo - the LibFuturo host adapter (phase 15; LF-01, LF-03). Built only when DUOSPOOL_BUILD_LIBFUTURO is on (the gate
# and sanitize presets turn it on). duospool_libfuturo is a STATIC adapter over the public archive (LibFuturo is a source API, not a
# loadable module); the headless libfuturo_fitcheck links the adapter, the public archive and the project-owned src/core/sha256.c,
# and includes src/core only for the DS_ROM_CAP static assert and the SHA-256 helpers, never for the adapter itself. The fit-check
# is a test artifact, built only when DUOSPOOL_LIBFUTURO_TEST is on. The inherited gate flags (warnings as errors) apply to both
# targets; nothing here restates them.

add_library(duospool_libfuturo STATIC libfuturo_adapter.c)
target_link_libraries(duospool_libfuturo PRIVATE duospool)
target_include_directories(duospool_libfuturo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(DUOSPOOL_LIBFUTURO_TEST)
  add_executable(libfuturo_fitcheck fitcheck.c ${PROJECT_SOURCE_DIR}/src/core/sha256.c)
  target_include_directories(libfuturo_fitcheck PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/core)
  target_link_libraries(libfuturo_fitcheck PRIVATE duospool_libfuturo duospool)
endif()
