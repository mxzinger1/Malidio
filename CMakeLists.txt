cmake_minimum_required(VERSION 3.22.1)
project(GladioDirectCore C)
find_package(Threads REQUIRED)
find_path(GD_GLES_INCLUDE GLES3/gl32.h REQUIRED)
find_path(GD_EGL_INCLUDE EGL/egl.h REQUIRED)
find_path(GD_KHR_INCLUDE KHR/khrplatform.h REQUIRED)
add_library(gladio_preprocessor OBJECT
    third_party/ucpp/cpp.c third_party/ucpp/lexer.c third_party/ucpp/macro.c
    third_party/ucpp/eval.c third_party/ucpp/assert.c third_party/ucpp/mem.c
    third_party/ucpp/nhash.c third_party/ucpp/license.c)
set_target_properties(gladio_preprocessor PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
target_compile_definitions(gladio_preprocessor PRIVATE UCPP_CONFIG)
add_library(gladio_core OBJECT
    src/arrays.c src/arb_program.c src/attrib_stack.c src/compressed_texture.c
    src/gl_buffer.c src/gl_formats.c src/gl_framebuffer.c src/gl_query.c
    src/gl_renderer.c src/gl_texture.c src/gl_vao.c src/shader_converter.c
    src/shader_preprocess.c src/shader_material.c src/core.c src/gles_dispatch.c src/call_watch.c)
set_target_properties(gladio_core PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
target_compile_features(gladio_core PUBLIC c_std_11)
target_compile_definitions(gladio_core PRIVATE _GNU_SOURCE UCPP_CONFIG)
target_include_directories(gladio_core PUBLIC include ${GD_GLES_INCLUDE} ${GD_EGL_INCLUDE} ${GD_KHR_INCLUDE})
target_link_libraries(gladio_core PUBLIC Threads::Threads m)
target_link_libraries(gladio_core INTERFACE $<TARGET_OBJECTS:gladio_preprocessor>)
target_compile_options(gladio_core PRIVATE -Werror=implicit-function-declaration -Werror=incompatible-pointer-types)
add_library(GL SHARED src/direct_framebuffer_diagnostics.c src/direct_dsa.c src/direct_debug.c src/direct_runtime.c src/direct_matrix.c src/direct_caps.c src/direct_pixels.c src/direct_gl.c src/direct_proc.c src/direct_glx.c src/x11_wire.c src/displayx_wire.c src/direct_objects.c src/direct_arrays.c src/direct_legacy.c src/direct_forward.c src/direct_aliases.c src/direct_stubs.c src/direct_lists.c src/direct_texgen.c)
set_target_properties(GL PROPERTIES SOVERSION 1 C_VISIBILITY_PRESET hidden)
target_compile_definitions(GL PRIVATE _GNU_SOURCE)
target_link_libraries(GL PRIVATE gladio_core ${CMAKE_DL_LIBS})
target_link_options(GL PRIVATE -Wl,--no-undefined)

if(ANDROID)
    # APK extraction uses .so names; the installed Wine-facing file is libGL.so.1.
    set_target_properties(GL PROPERTIES OUTPUT_NAME gladio NO_SONAME TRUE)
    target_link_options(GL PRIVATE -Wl,-soname,libGL.so.1)
    target_link_libraries(gladio_core PUBLIC log)
    target_link_libraries(GL PRIVATE android)

    set(GD_AGGRESSIVE_CFLAGS
        -O3
        -flto=thin
        -ffunction-sections
        -fdata-sections
        -fomit-frame-pointer
        -funroll-loops
        -fno-semantic-interposition
        -DNDEBUG
    )
    set(GD_AGGRESSIVE_LDFLAGS
        -flto=thin
        -Wl,--gc-sections
        -Wl,-O2
    )
    target_compile_options(gladio_preprocessor PRIVATE $<$<CONFIG:Release>:${GD_AGGRESSIVE_CFLAGS}>)
    target_compile_options(gladio_core PRIVATE $<$<CONFIG:Release>:${GD_AGGRESSIVE_CFLAGS}>)
    target_compile_options(GL PRIVATE $<$<CONFIG:Release>:${GD_AGGRESSIVE_CFLAGS}>)
    target_link_options(GL PRIVATE $<$<CONFIG:Release>:${GD_AGGRESSIVE_LDFLAGS}>)
endif()

option(GLADIO_GPU_TESTS "Run host Mesa pbuffer rendering tests" OFF)
set(GLADIO_X11_SOURCE_DIR "" CACHE PATH "External Ludashi X11 host fixture source")
option(GLADIO_X11_TESTS "Test presentation and HUD against the Ludashi host Xserver" OFF)
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()
if(BUILD_TESTING AND PROJECT_IS_TOP_LEVEL AND NOT ANDROID)
    add_executable(preprocess_test tests/preprocess_test.c src/shader_preprocess.c src/arrays.c)
    target_include_directories(preprocess_test PRIVATE include)
    target_compile_definitions(preprocess_test PRIVATE UCPP_CONFIG _GNU_SOURCE)
    target_compile_options(preprocess_test PRIVATE -UNDEBUG)
    target_link_libraries(preprocess_test PRIVATE Threads::Threads $<TARGET_OBJECTS:gladio_preprocessor>)
    add_test(NAME desktop_preprocessing COMMAND preprocess_test)
    add_executable(dispatch_test tests/dispatch_test.c)
    target_include_directories(dispatch_test PRIVATE include ${GD_GLES_INCLUDE} ${GD_KHR_INCLUDE})
    target_link_libraries(dispatch_test PRIVATE gladio_core)
    target_compile_options(dispatch_test PRIVATE -UNDEBUG)
    add_test(NAME private_dispatch COMMAND dispatch_test)
    add_test(NAME private_dispatch_profile COMMAND dispatch_test)
    set_tests_properties(private_dispatch_profile PROPERTIES ENVIRONMENT "GLADIO_PROFILE=1")
    add_executable(call_watch_test tests/call_watch_test.c src/call_watch.c)
    target_include_directories(call_watch_test PRIVATE include)
    target_compile_definitions(call_watch_test PRIVATE _GNU_SOURCE)
    target_compile_options(call_watch_test PRIVATE -UNDEBUG)
    target_link_libraries(call_watch_test PRIVATE Threads::Threads)
    add_test(NAME startup_call_watch COMMAND call_watch_test)
    add_executable(persistent_stream_test tests/persistent_stream_test.c)
    target_include_directories(persistent_stream_test PRIVATE include ${GD_GLES_INCLUDE} ${GD_KHR_INCLUDE})
    target_link_libraries(persistent_stream_test PRIVATE gladio_core)
    target_compile_options(persistent_stream_test PRIVATE -UNDEBUG)
    add_test(NAME private_persistent_stream COMMAND persistent_stream_test)
    if(GLADIO_GPU_TESTS)
        # The host wire fixture carries AHB descriptions, never Android handles.
        target_compile_definitions(GL PRIVATE GLADIO_HOST_X11_TEST=1)
        foreach(pair "compressed_atlas;mutable_compressed_atlas" "numeric_recovery;diagnostic_numeric_recovery" "dsa_lazy;dsa_materialization_boundaries" "snorm;snorm_render_fallback" "dsa;direct_dsa_contract" "debug;desktop_debug_contract" "swap_bytes;desktop_unpack_swap_bytes" "shadow;desktop_vertex_only" "godot;godot_storage_bootstrap" "provoking;desktop_provoking_vertex" "lists;desktop_display_lists" "legacy;legacy_lightmaps" "shader;direct_shaders" "runtime;direct_runtime" "objects;direct_objects" "shared;shared_lifetime" "capabilities;direct_capabilities")
            list(GET pair 0 source)
            list(GET pair 1 name)
            add_executable(${source}_test tests/${source}_test.c)
            target_include_directories(${source}_test PRIVATE include ${GD_GLES_INCLUDE} ${GD_KHR_INCLUDE})
            target_link_libraries(${source}_test PRIVATE GL Threads::Threads ${CMAKE_DL_LIBS})
            target_compile_options(${source}_test PRIVATE -UNDEBUG)
            add_test(NAME ${name} COMMAND ${source}_test $<TARGET_FILE:GL>)
            set_tests_properties(${name} PROPERTIES ENVIRONMENT "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1")
        endforeach()
        set_tests_properties(snorm_render_fallback PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_TEST_NO_RENDER_SNORM=1")
        add_test(NAME snorm_view_probe_profile COMMAND snorm_test $<TARGET_FILE:GL>)
        set_tests_properties(snorm_view_probe_profile PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_TEST_NO_RENDER_SNORM=1;GLADIO_PROFILE=1")
        add_test(NAME mutable_compressed_atlas_decoded COMMAND compressed_atlas_test $<TARGET_FILE:GL>)
        add_test(NAME mutable_compressed_atlas_native_copy COMMAND compressed_atlas_test $<TARGET_FILE:GL>)
        set_tests_properties(mutable_compressed_atlas_native_copy PROPERTIES ENVIRONMENT "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_TEST_REJECT_BC_ARRAY_PARTIAL=1")
        add_test(NAME mutable_compressed_atlas_driver_recovery COMMAND compressed_atlas_test $<TARGET_FILE:GL>)
        set_tests_properties(mutable_compressed_atlas_driver_recovery PROPERTIES ENVIRONMENT "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_TEST_REJECT_BC_ARRAY=1")
        set_tests_properties(mutable_compressed_atlas_decoded PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_EMULATE_BCN=1")
        add_executable(struct_numeric_test tests/struct_numeric_test.c)
        target_include_directories(struct_numeric_test PRIVATE include ${GD_GLES_INCLUDE} ${GD_KHR_INCLUDE})
        target_link_libraries(struct_numeric_test PRIVATE GL Threads::Threads ${CMAKE_DL_LIBS})
        target_compile_options(struct_numeric_test PRIVATE -UNDEBUG)
        add_test(NAME struct_numeric_types COMMAND struct_numeric_test $<TARGET_FILE:GL> ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/mewgenics-filter.frag)
        set_tests_properties(struct_numeric_types PROPERTIES ENVIRONMENT "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1")
        add_test(NAME desktop_debug_profile COMMAND debug_test $<TARGET_FILE:GL>)
        set_tests_properties(desktop_debug_profile PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_PROFILE=1")
        add_test(NAME godot_storage_diagnostics COMMAND godot_test $<TARGET_FILE:GL>)
        set_tests_properties(godot_storage_diagnostics PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_PROFILE=1")
        add_test(NAME legacy_stream_batched COMMAND legacy_test $<TARGET_FILE:GL>)
        set_tests_properties(legacy_stream_batched PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_BATCH_SMALL=1")
        add_test(NAME legacy_stream_persistent_wrap COMMAND legacy_test $<TARGET_FILE:GL>)
        set_tests_properties(legacy_stream_persistent_wrap PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_PERSISTENT_STREAM=1;GLADIO_BATCH_SMALL=1;GLADIO_TEST_PERSISTENT_WRAP=1")
        add_test(NAME legacy_stream_append COMMAND legacy_test $<TARGET_FILE:GL>)
        set_tests_properties(legacy_stream_append PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_LEGACY_STREAM=1")
        add_test(NAME legacy_stream_orphan COMMAND legacy_test $<TARGET_FILE:GL>)
        set_tests_properties(legacy_stream_orphan PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_LEGACY_STREAM=0;GLADIO_BATCH_SMALL=0;GLADIO_PERSISTENT_STREAM=0")
        add_test(NAME direct_dsa_software_bcn COMMAND dsa_test $<TARGET_FILE:GL>)
        set_tests_properties(direct_dsa_software_bcn PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_EMULATE_BCN=1")
        add_test(NAME direct_software_bcn COMMAND objects_test $<TARGET_FILE:GL>)
        set_tests_properties(direct_software_bcn PROPERTIES ENVIRONMENT
            "EGL_PLATFORM=surfaceless;LIBGL_ALWAYS_SOFTWARE=1;GLADIO_EMULATE_BCN=1")
        if(GLADIO_X11_TESTS)
            enable_language(CXX)
            find_package(Python3 REQUIRED COMPONENTS Interpreter)
            if(NOT EXISTS "${GLADIO_X11_SOURCE_DIR}/CMakeLists.txt")
                message(FATAL_ERROR "Set GLADIO_X11_SOURCE_DIR to the external X11 host fixture")
            endif()
            add_subdirectory("${GLADIO_X11_SOURCE_DIR}" ludashi-x11 EXCLUDE_FROM_ALL)
            add_test(NAME native_hud_selection COMMAND ludashix11_host --cursor-hud)
            add_executable(glx_test tests/glx_test.c)
            target_include_directories(glx_test PRIVATE include ${GD_GLES_INCLUDE} ${GD_KHR_INCLUDE})
            target_link_libraries(glx_test PRIVATE GL ${CMAKE_DL_LIBS})
            target_compile_options(glx_test PRIVATE -UNDEBUG)
            add_dependencies(glx_test ludashix11_host)
            add_test(NAME direct_glx_present COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_present PROPERTIES ENVIRONMENT "GLADIO_DIRECT_PRESENT=0")
            add_test(NAME direct_glx_auto_clip_present COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_auto_clip_present PROPERTIES ENVIRONMENT
                "GLADIO_TEST_DIRECT=1" TIMEOUT 75)
            add_test(NAME direct_glx_async_swap COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_async_swap PROPERTIES ENVIRONMENT
                "GLADIO_TEST_ASYNC_SWAP=1")
            add_test(NAME direct_glx_swap_profile COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_swap_profile PROPERTIES ENVIRONMENT
                "GLADIO_PROFILE=1;GLADIO_TEST_SWAP_PROFILE=1")
            add_test(NAME direct_glx_sync_swap_profile COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_sync_swap_profile PROPERTIES ENVIRONMENT
                "GLADIO_PROFILE=1;GLADIO_TEST_SWAP_PROFILE=1;GLADIO_SYNC_PRESENT=1")
            add_test(NAME direct_glx_sync_present COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_sync_present PROPERTIES ENVIRONMENT "GLADIO_SYNC_PRESENT=1")
            add_test(NAME direct_glx_clip_present COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_glx.py
                $<TARGET_FILE:ludashix11_host> $<TARGET_FILE:glx_test> $<TARGET_FILE:GL>)
            set_tests_properties(direct_glx_clip_present PROPERTIES ENVIRONMENT
                "GLADIO_DIRECT_PRESENT=1;GLADIO_TEST_DIRECT=1" TIMEOUT 75)
            set_tests_properties(direct_glx_present direct_glx_sync_present PROPERTIES TIMEOUT 75)
        endif()
    elseif(GLADIO_X11_TESTS)
        message(FATAL_ERROR "GLADIO_X11_TESTS requires GLADIO_GPU_TESTS")
    endif()
endif()
