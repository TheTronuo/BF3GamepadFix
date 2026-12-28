cmake_minimum_required(VERSION 3.24)
project(BF3GamepadFixASI VERSION 0.25.0 LANGUAGES CXX C)
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Use MSVC and -A Win32: Battlefield 3 is x86")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(BF3_MINHOOK_SOURCE_DIR "" CACHE PATH "MinHook source directory")
set(BF3_GAME_DIR "" CACHE PATH "Optional Battlefield 3 1776553 directory for live archive verification")
include(CTest)

function(bf3_target target)
  target_compile_features(${target} PUBLIC cxx_std_17)
  target_include_directories(${target} PUBLIC "${PROJECT_SOURCE_DIR}/include")
  target_compile_definitions(${target} PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)
  target_compile_options(${target} PRIVATE /W4 /WX /permissive- /utf-8)
endfunction()

if(NOT EXISTS "${BF3_MINHOOK_SOURCE_DIR}/include/MinHook.h")
  message(FATAL_ERROR "Set BF3_MINHOOK_SOURCE_DIR")
endif()

add_library(bf3_minhook STATIC
  "${BF3_MINHOOK_SOURCE_DIR}/src/buffer.c"
  "${BF3_MINHOOK_SOURCE_DIR}/src/hook.c"
  "${BF3_MINHOOK_SOURCE_DIR}/src/trampoline.c"
  "${BF3_MINHOOK_SOURCE_DIR}/src/hde/hde32.c")
target_include_directories(bf3_minhook PUBLIC "${BF3_MINHOOK_SOURCE_DIR}/include")

add_library(bf3_prompt STATIC
  src/crypto/hash.cpp
  src/patch/prompt_widgets.cpp
  src/runtime/config.cpp
  src/runtime/prompt_movie.cpp)
bf3_target(bf3_prompt)
target_link_libraries(bf3_prompt PUBLIC bcrypt)

add_library(bf3_core STATIC
  src/patch/release_1776553.cpp
  src/runtime/engine.cpp
  src/runtime/hash_rules.cpp
  src/runtime/hud_layout.cpp
  src/runtime/input_frames.cpp
  src/runtime/resource_memory.cpp
  src/runtime/ui_scaling.cpp)
bf3_target(bf3_core)
target_link_libraries(bf3_core PUBLIC bf3_prompt bf3_minhook)

add_library(BF3GamepadFix SHARED
  src/runtime/asi.cpp
  src/runtime/asi.def
  src/runtime/bootstrap.cpp
  src/runtime/hooks.cpp
  src/runtime/log.cpp
  src/runtime/prompt_hook.cpp
  src/runtime/resource_overlay.cpp)
bf3_target(BF3GamepadFix)
target_compile_definitions(BF3GamepadFix PRIVATE BF3_ASI)
target_link_libraries(BF3GamepadFix PRIVATE bf3_core bf3_minhook)
set_target_properties(BF3GamepadFix PROPERTIES PREFIX "" SUFFIX ".asi")

if(BUILD_TESTING)
  add_executable(bf3-bootstrap-tests
    tests/build_info_bootstrap_tests.cpp
    src/runtime/asi.cpp
    src/runtime/log.cpp)
  bf3_target(bf3-bootstrap-tests)
  target_compile_definitions(bf3-bootstrap-tests PRIVATE BF3_BOOTSTRAP_TEST BF3_ASI)
  target_link_libraries(bf3-bootstrap-tests PRIVATE bf3_core bf3_minhook)
  add_test(NAME deferred-bootstrap COMMAND bf3-bootstrap-tests)

  add_executable(bf3-patch-tests tests/patch_tests.cpp)
  bf3_target(bf3-patch-tests)
  target_link_libraries(bf3-patch-tests PRIVATE bf3_core)
  add_test(NAME patch-specification COMMAND bf3-patch-tests)

  add_executable(bf3-memory-tests
    tests/resource_memory_tests.cpp
    src/runtime/resource_overlay.cpp
    src/runtime/log.cpp)
  bf3_target(bf3-memory-tests)
  target_compile_definitions(bf3-memory-tests PRIVATE BF3_ASI)
  target_link_libraries(bf3-memory-tests PRIVATE bf3_core)
  add_test(NAME resource-memory COMMAND bf3-memory-tests)

  add_executable(bf3-asi-tests tests/asi_tests.cpp)
  bf3_target(bf3-asi-tests)
  add_test(NAME asi-bootstrap COMMAND bf3-asi-tests "$<TARGET_FILE:BF3GamepadFix>")

  add_executable(bf3-prompt-hook-tests
    tests/prompt_hook_tests.cpp
    src/runtime/prompt_hook.cpp
    src/runtime/log.cpp)
  bf3_target(bf3-prompt-hook-tests)
  target_compile_definitions(bf3-prompt-hook-tests PRIVATE BF3_ASI)
  target_link_libraries(bf3-prompt-hook-tests PRIVATE bf3_core bf3_minhook)
  add_test(NAME prompt-hook COMMAND bf3-prompt-hook-tests)

  add_executable(bf3-runtime-tests tests/runtime_tests.cpp)
  bf3_target(bf3-runtime-tests)
  target_link_libraries(bf3-runtime-tests PRIVATE bf3_core bf3_minhook)
  add_test(NAME runtime-unit COMMAND bf3-runtime-tests)

  add_executable(bf3-real-memory-verification
    tests/real_memory_verification.cpp
    src/runtime/resource_overlay.cpp
    src/runtime/log.cpp)
  bf3_target(bf3-real-memory-verification)
  target_compile_definitions(bf3-real-memory-verification PRIVATE BF3_ASI)
  target_link_libraries(bf3-real-memory-verification PRIVATE bf3_core)
  if(BF3_GAME_DIR AND EXISTS "${BF3_GAME_DIR}/bf3.exe")
    add_test(NAME real-game-verification COMMAND bf3-real-memory-verification "${BF3_GAME_DIR}")
  endif()
endif()
