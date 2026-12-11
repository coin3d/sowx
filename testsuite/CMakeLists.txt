
# Tests of internals link SoWxInternal (static, src/CMakeLists.txt) when SoWx
# is a shared library; a static SoWx already provides the internals.
if(SO${GUI}_BUILD_SHARED_LIBS)
    set(SOWX_INTERNAL_LIBRARY SoWxInternal)
else()
    set(SOWX_INTERNAL_LIBRARY SoWx)
endif()
# The tests use the header-only variant of Boost.Test
# (boost/test/included/unit_test.hpp and BOOST_TEST_NO_LIB), so only the
# Boost headers are required, not the compiled unit_test_framework library.
# CMP0167 OLD: keep the FindBoost module of CMake. It still uses the
# BoostConfig.cmake of Boost when there is one, and it also finds the
# Boost headers without CMake files (the NuGet package of the Windows CI,
# Boost older than 1.70), which the NEW behavior would not.
if(POLICY CMP0167)
  cmake_policy(SET CMP0167 OLD)
endif()
find_package(Boost 1.48)

# With AddressSanitizer, LeakSanitizer reports also the memory that the
# system libraries (fontconfig, GTK, OpenGL drivers) never free: suppress
# them, so that the tests report only the leaks of SoWx. Applied to every
# test with set_tests_properties(... ENVIRONMENT ${SOWX_TEST_ENVIRONMENT}).
set(SOWX_TEST_ENVIRONMENT "")
if(SO${GUI}_SANITIZE_ADDRESS AND NOT MSVC)
    set(SOWX_TEST_ENVIRONMENT
        "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan.supp:print_suppressions=0")
endif()

if(Boost_FOUND)

    include(${wxWidgets_USE_FILE})
    add_definitions(-DWXINTL_NO_GETTEXT_MACRO -DSOWX_INTERNAL=1)
    # Windows: <windows.h> without WIN32_LEAN_AND_MEAN includes the legacy
    # <winsock.h>; the wxWidgets headers (wx/msw/wrapwin.h, with wxUSE_WINSOCK2)
    # include <winsock2.h>. Both in one translation unit give MSVC C2375
    # "redefinition; different linkage" errors, so use Winsock 2 only.
    if(WIN32)
        add_definitions(-DWIN32_LEAN_AND_MEAN)
    endif()

    include_directories(
            $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src>
            $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src>
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${wxWidgets_INCLUDE_DIRS}
            ${Boost_INCLUDE_DIRS}
    )

    add_subdirectory(devices)
    add_subdirectory(widgets)
    add_subdirectory(viewers)

    # To look at the windows of one test, keep them on screen (TestHold.h):
    #   SOWX_TEST_HOLD_MS=20000 bin/test_sowx --run_test=Suite/test
    set(TEST_NAME test_sowx)
    # TestSoWxOffscreen uses SoGuiSceneTexture2, a node whose generated
    # header (the sogui templates) carries no DLL export macro: on a
    # Windows shared build its symbols are not exported from SoWx.dll.
    # The offscreen code itself is non-Windows (SoWxOffscreen.cpp), so
    # this test cannot pass there anyway (ARCH-08).
    set(SOWX_TEST_SOURCES
        TestSuiteMain.cpp TestSoWx.cpp TestSoWxComponent.cpp
        TestSoWxDirectionalLightEditor.cpp
        TestSoWxColorEditor.cpp TestSoWxMaterialList.cpp
        TestSoWxGraphEditor.cpp TestSoWxMaterialEditor.cpp
        TestSoWxClipboard.cpp TestSoWxSliderSet.cpp
        TestSoWxPrintDialog.cpp)
    if(NOT WIN32)
        list(APPEND SOWX_TEST_SOURCES TestSoWxOffscreen.cpp)
    endif()
    add_executable(${TEST_NAME} ${SOWX_TEST_SOURCES})
    target_link_libraries(${TEST_NAME}  ${SOWX_INTERNAL_LIBRARY} )

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    if(SOWX_TEST_ENVIRONMENT)
        set_tests_properties(${TEST_NAME} PROPERTIES ENVIRONMENT "${SOWX_TEST_ENVIRONMENT}")
    endif()
else()
    message(WARNING "Boost test not available!")
endif()

# Interactive viewer checks: they drive the examiner and plane viewers with
# synthetic wxWidgets events and check the camera. They use only the public
# API (no Boost) and need an OpenGL capable display: Xvfb on Linux.
include(${wxWidgets_USE_FILE})
add_executable(test_sowx_interactive interactive/InteractiveViewerCheck.cpp)
target_include_directories(test_sowx_interactive PRIVATE
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src>)
target_compile_definitions(test_sowx_interactive PRIVATE WXINTL_NO_GETTEXT_MACRO)
target_link_libraries(test_sowx_interactive SoWx)
foreach(viewer examiner plane examiner-shell)
    add_test(NAME test_sowx_interactive_${viewer}
             COMMAND test_sowx_interactive ${viewer})
    set_tests_properties(test_sowx_interactive_${viewer} PROPERTIES TIMEOUT 120)
    if(SOWX_TEST_ENVIRONMENT)
        set_tests_properties(test_sowx_interactive_${viewer} PROPERTIES
                             ENVIRONMENT "${SOWX_TEST_ENVIRONMENT}")
    endif()
endforeach()

# SoWx::init() without a display (wxGTK only, skipped elsewhere): it must
# report an error and return, not crash (REVIEW_PLAN C-17).
add_executable(test_sowx_nodisplay nodisplay/NoDisplayCheck.cpp)
target_include_directories(test_sowx_nodisplay PRIVATE
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src>
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src>)
target_compile_definitions(test_sowx_nodisplay PRIVATE WXINTL_NO_GETTEXT_MACRO)
target_link_libraries(test_sowx_nodisplay SoWx)
foreach(mode argv toplevel)
    add_test(NAME test_sowx_nodisplay_${mode} COMMAND test_sowx_nodisplay ${mode})
    set_tests_properties(test_sowx_nodisplay_${mode} PROPERTIES
                         TIMEOUT 60 SKIP_RETURN_CODE 77)
    if(SOWX_TEST_ENVIRONMENT)
        set_tests_properties(test_sowx_nodisplay_${mode} PROPERTIES
                             ENVIRONMENT "${SOWX_TEST_ENVIRONMENT}")
    endif()
endforeach()
