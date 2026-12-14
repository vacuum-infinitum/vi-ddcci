cmake_minimum_required(VERSION 3.17)

project(vi-ddcci
  VERSION       1.0.0
  HOMEPAGE_URL  "https://gitlab.com/vacuum-infinitum/vi-ddcci"
  LANGUAGES     C)

set(CMAKE_CONFIGURATION_TYPES     "Debug;Release")
set(CMAKE_C_STANDARD              17)
set(CMAKE_C_STANDARD_REQUIRED     ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
  add_link_options(
    -Wno-gcc-install-dir-libstdcxx)
  add_compile_options(
    -Wno-gcc-install-dir-libstdcxx
    -fcolor-diagnostics)
elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  add_compile_options(
    -fdiagnostics-color=always)
else()
  message(FATAL_ERROR "Unsupported C Compiler: ${CMAKE_C_COMPILER_ID}")
endif()

set(target              ${PROJECT_NAME})
set(target_srcs         "")
set(target_incs_private "")
set(target_opts_private "")
set(target_defs_private "")

list(APPEND target_srcs
# vi-lib/vi-log implementation
  ${CMAKE_SOURCE_DIR}/src/vi-lib-implementation.c
# i2c
## dev
  ${CMAKE_SOURCE_DIR}/src/i2c/rdwr.c
  ${CMAKE_SOURCE_DIR}/src/i2c/smbus.c
  ${CMAKE_SOURCE_DIR}/src/i2c/misc.c
  ${CMAKE_SOURCE_DIR}/src/i2c/dev.c
# ddc
## id
  ${CMAKE_SOURCE_DIR}/src/ddc/id/edid_block.c
  ${CMAKE_SOURCE_DIR}/src/ddc/id/edid_base.c
  ${CMAKE_SOURCE_DIR}/src/ddc/id/edid_base_parser.c
  ${CMAKE_SOURCE_DIR}/src/ddc/id/edid.c
## ci
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/cmd_lut.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/vcp_op_lut.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/caps_string.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/caps_entry.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/caps_cmds.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/caps_vcp.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci/caps.c
## dev
  ${CMAKE_SOURCE_DIR}/src/ddc/id.c
  ${CMAKE_SOURCE_DIR}/src/ddc/dev.c
  ${CMAKE_SOURCE_DIR}/src/ddc/ci_dev.c
# app
  ${CMAKE_SOURCE_DIR}/src/app/args.c
  ${CMAKE_SOURCE_DIR}/src/app/cache.c
  ${CMAKE_SOURCE_DIR}/src/app/report.c
  ${CMAKE_SOURCE_DIR}/src/app/process_cmd_common.c
  ${CMAKE_SOURCE_DIR}/src/app/process_cmd_probe.c
  ${CMAKE_SOURCE_DIR}/src/app/process_cmd_capabilities.c
  ${CMAKE_SOURCE_DIR}/src/app/process_cmd_vcp.c
  ${CMAKE_SOURCE_DIR}/src/app/processor.c)

set(VI_DDCCI_GIT_REV "")
set(VI_DDCCI_VERSION_FULL "${PROJECT_VERSION}")

find_package(Git QUIET)
if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE _git_rev
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)

  execute_process(
    COMMAND "${GIT_EXECUTABLE}" describe --tags --exact-match HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE _git_tag
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)

  if(_git_rev)
    set(VI_DDCCI_GIT_REV "${_git_rev}")
    # append (g<hash>) only when not building directly on a tagged release
    if(NOT _git_tag)
      set(VI_DDCCI_VERSION_FULL "${PROJECT_VERSION} (g${_git_rev})")
    endif()
  endif()
endif()

set(target_gen_dir ${CMAKE_CURRENT_BINARY_DIR}/gen)

configure_file(
  ${CMAKE_SOURCE_DIR}/src/version.h.in
  ${target_gen_dir}/version.h
  @ONLY)

list(APPEND target_incs_private
  ${CMAKE_SOURCE_DIR}/src
  ${target_gen_dir})

list(APPEND target_opts_private
  -Wall -Wextra
  $<$<CONFIG:Debug>:-Werror -O0 -ggdb>)

list(APPEND target_defs_private
  _GNU_SOURCE)

add_executable             (${target} ${CMAKE_SOURCE_DIR}/vi-ddcci.c)
target_sources             (${target} PRIVATE ${target_srcs})
target_include_directories (${target} PRIVATE ${target_incs_private})
target_compile_options     (${target} PRIVATE ${target_opts_private})
target_compile_definitions (${target} PRIVATE ${target_defs_private})
