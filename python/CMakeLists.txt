# pivy.gui.sowx: the Python binding of SoWx (SO${GUI}_BUILD_PYTHON).
#
# The module is built against the SoWx of this tree and installed next to
# the installed pivy (drop-in layout: <site-packages>/pivy/gui/). It needs at
# build time:
#   - SWIG 4 and the Python development files;
#   - pivy installed (runtime dependency) and its SWIG interface files,
#     which pip/distribution packages do not ship: they are downloaded at
#     the tag of the installed pivy, or taken from PIVY_SOURCE_DIR;
#   - wxPython (Phoenix) for its C API header wxpy_api.h; without it the
#     module exchanges wx objects as bare SWIG pointers only.

# UseSWIG: target <name> builds _<name>; SWIG_MODULE_NAME honored
cmake_policy(SET CMP0078 NEW)
cmake_policy(SET CMP0086 NEW)

find_package(Python 3 REQUIRED COMPONENTS Interpreter Development.Module)
find_package(SWIG 4.0 REQUIRED COMPONENTS python)
include(UseSWIG)

# ############################################################################
# pivy: version and SWIG interface files
# ############################################################################

execute_process(
  COMMAND ${Python_EXECUTABLE} -c "import pivy; print(pivy.__version__)"
  OUTPUT_VARIABLE SOWX_PIVY_VERSION
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE _pivy_result
  ERROR_QUIET)
if(NOT _pivy_result EQUAL 0)
  message(FATAL_ERROR "SO${GUI}_BUILD_PYTHON: pivy is not importable by ${Python_EXECUTABLE}")
endif()

set(PIVY_SOURCE_DIR "" CACHE PATH
    "pivy source checkout providing interfaces/coin.i (empty: download PIVY_GIT_TAG)")
set(PIVY_GIT_TAG "${SOWX_PIVY_VERSION}" CACHE STRING
    "pivy tag whose interface files are downloaded (default: the installed pivy version)")

if(PIVY_SOURCE_DIR)
  set(_pivy_dir "${PIVY_SOURCE_DIR}")
else()
  include(FetchContent)
  # SOURCE_SUBDIR without a CMakeLists.txt: only download, the pivy build
  # is not part of this project.
  FetchContent_Declare(pivy
    GIT_REPOSITORY https://github.com/coin3d/pivy.git
    GIT_TAG ${PIVY_GIT_TAG}
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR do-not-build)
  FetchContent_MakeAvailable(pivy)
  set(_pivy_dir "${pivy_SOURCE_DIR}")
endif()
if(NOT EXISTS "${_pivy_dir}/interfaces/coin.i")
  message(FATAL_ERROR "${_pivy_dir}/interfaces/coin.i not found (PIVY_SOURCE_DIR)")
endif()

# pivy's SWIG step reads the Coin headers "swigified" (copied with an
# %include of the matching .i file): pivy's install_helpers.py does it in
# place, so it runs on a copy in the build tree.
set(PIVY_SWIG_DIR "${CMAKE_CURRENT_BINARY_DIR}/pivy_swig")
set(_swigify_stamp "${PIVY_SWIG_DIR}/swigified-${PIVY_GIT_TAG}.stamp")
if(NOT EXISTS "${_swigify_stamp}")
  file(REMOVE_RECURSE "${PIVY_SWIG_DIR}")
  file(COPY "${_pivy_dir}/Inventor" "${_pivy_dir}/interfaces" "${_pivy_dir}/fake_headers"
            "${_pivy_dir}/install_helpers.py"
       DESTINATION "${PIVY_SWIG_DIR}")
  execute_process(
    COMMAND ${Python_EXECUTABLE} install_helpers.py "${PIVY_SWIG_DIR}" "${Coin_INCLUDE_DIR}"
    WORKING_DIRECTORY "${PIVY_SWIG_DIR}"
    RESULT_VARIABLE _swigify_result
    OUTPUT_QUIET)
  if(NOT _swigify_result EQUAL 0)
    message(FATAL_ERROR "pivy install_helpers.py failed on ${Coin_INCLUDE_DIR}")
  endif()
  file(TOUCH "${_swigify_stamp}")
endif()

# ############################################################################
# wxPython (Phoenix) C API
# ############################################################################

execute_process(
  COMMAND ${Python_EXECUTABLE} -c
    "import os, wx; print(os.path.join(os.path.dirname(wx.__file__), 'include')); print(wx.VERSION_STRING)"
  OUTPUT_VARIABLE _wxpy_out
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE _wxpy_result
  ERROR_QUIET)
set(SOWX_WXPYTHON_INCLUDE_DIR "" CACHE PATH "Directory holding wxPython/wxpy_api.h")
if(NOT SOWX_WXPYTHON_INCLUDE_DIR AND _wxpy_result EQUAL 0)
  string(REPLACE "\n" ";" _wxpy_out "${_wxpy_out}")
  list(GET _wxpy_out 0 _wxpy_inc)
  list(GET _wxpy_out 1 _wxpy_version)
  if(EXISTS "${_wxpy_inc}/wxPython/wxpy_api.h")
    set(SOWX_WXPYTHON_INCLUDE_DIR "${_wxpy_inc}" CACHE PATH "Directory holding wxPython/wxpy_api.h" FORCE)
  endif()
  message(STATUS "wxPython ${_wxpy_version} (wxWidgets of this build: ${wxWidgets_VERSION_STRING})")
endif()
if(SOWX_WXPYTHON_INCLUDE_DIR)
  message(STATUS "pivy.gui.sowx: wx objects exchanged as wxPython objects (${SOWX_WXPYTHON_INCLUDE_DIR})")
else()
  message(WARNING "pivy.gui.sowx: wxPython/wxpy_api.h not found, wx objects are exchanged as bare SWIG pointers")
endif()

# ############################################################################
# SWIG modules
# ############################################################################

include(${wxWidgets_USE_FILE})

# Output layout of the build tree: <SOWX_PYTHON_OUTPUT_DIR>/pivy/gui/sowx.py
# and _sowx.<ext>; the tests import it from there (testenv/sitecustomize.py).
set(SOWX_PYTHON_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/site")

# Flags of pivy's own SWIG run (pivy interfaces/CMakeLists.txt), with its
# list of warnings to silence: they come from the Coin interface files.
set(SOWX_SWIG_FLAGS -includeall -D__PIVY__
    -w302,306,307,312,314,325,361,362,467,389,503,509,510)

# The include order matters: the swigified Coin headers come before the
# real ones, the fake wx headers before pivy's fake system headers.
set(SOWX_SWIG_INCLUDES
    "${PIVY_SWIG_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/interfaces/wx_fake_headers"
    "${PIVY_SWIG_DIR}/fake_headers"
    "${PIVY_SWIG_DIR}/interfaces"
    "${CMAKE_CURRENT_SOURCE_DIR}/interfaces"
    "${CMAKE_BINARY_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src"
    "${Coin_INCLUDE_DIR}")

# sowx_add_swig_module(<name> <interface> <output dir>)
function(sowx_add_swig_module name interface outdir)
  set_property(SOURCE ${interface} PROPERTY CPLUSPLUS ON)
  set_property(SOURCE ${interface} PROPERTY SWIG_FLAGS ${SOWX_SWIG_FLAGS})
  set_property(SOURCE ${interface} PROPERTY INCLUDE_DIRECTORIES ${SOWX_SWIG_INCLUDES})
  set_property(SOURCE ${interface} PROPERTY USE_SWIG_DEPENDENCIES TRUE)
  swig_add_library(${name}
    TYPE MODULE
    LANGUAGE python
    OUTPUT_DIR "${outdir}"
    OUTFILE_DIR "${CMAKE_CURRENT_BINARY_DIR}/swig/${name}"
    SOURCES ${interface})
  set_target_properties(${name} PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${outdir}")
  target_include_directories(${name} PRIVATE
    "${PIVY_SWIG_DIR}/interfaces"
    "${CMAKE_BINARY_DIR}/src"
    "${CMAKE_SOURCE_DIR}/src")
  target_compile_definitions(${name} PRIVATE WXINTL_NO_GETTEXT_MACRO)
  if(SOWX_WXPYTHON_INCLUDE_DIR)
    target_include_directories(${name} PRIVATE "${SOWX_WXPYTHON_INCLUDE_DIR}")
    target_compile_definitions(${name} PRIVATE SOWX_HAVE_WXPY_API)
  endif()
  target_link_libraries(${name} PRIVATE Python::Module)
  # the generated wrappers trigger many warnings of their own
  if(NOT MSVC)
    target_compile_options(${name} PRIVATE -w)
  endif()
endfunction()

sowx_add_swig_module(sowx interfaces/sowx.i "${SOWX_PYTHON_OUTPUT_DIR}/pivy/gui")
target_link_libraries(sowx PRIVATE ${PROJECT_NAME})
# _sowx.<soabi>.so: the extension of one Python version, as pip builds it
if(Python_SOABI AND NOT WIN32)
  set_target_properties(sowx PROPERTIES SUFFIX ".${Python_SOABI}${CMAKE_SHARED_MODULE_SUFFIX}")
endif()

# Type stubs (sowx.pyi) generated by mypy's stubgen, as pivy does for its
# modules: optional, it needs mypy for the Python of the build.
option(SOWX_PYTHON_GENERATE_PYI "Generate the type stubs sowx.pyi (requires mypy)" OFF)
if(SOWX_PYTHON_GENERATE_PYI)
  add_custom_command(TARGET sowx POST_BUILD
    COMMAND ${Python_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_pyi.py"
            "${SOWX_PYTHON_OUTPUT_DIR}/pivy/gui/sowx.py" "${SOWX_PYTHON_OUTPUT_DIR}/pivy/gui"
    COMMENT "Generating pivy/gui/sowx.pyi"
    VERBATIM)
endif()

# ############################################################################
# Installation (drop-in next to the installed pivy)
# ############################################################################

include(GNUInstallDirs)
if(SKBUILD)
  # wheel (python/pyproject.toml): the install prefix is the site-packages
  # of the wheel; libSoWx goes next to the extension, and an import hook
  # finds the module when pivy lives in another site-packages.
  set(SOWX_PYTHON_INSTALL_DIR ".")
  set_target_properties(sowx PROPERTIES INSTALL_RPATH "$ORIGIN")
  install(TARGETS ${PROJECT_NAME}
          LIBRARY DESTINATION pivy/gui NAMELINK_SKIP COMPONENT python
          RUNTIME DESTINATION pivy/gui COMPONENT python)
  install(FILES tools/pivy_gui_sowx_finder.py tools/pivy_gui_sowx.pth
          DESTINATION . COMPONENT python)
else()
  set(SOWX_PYTHON_INSTALL_DIR "${Python_SITEARCH}" CACHE PATH
      "site-packages directory holding the installed pivy package")
  set_target_properties(sowx PROPERTIES INSTALL_RPATH "${CMAKE_INSTALL_FULL_LIBDIR}")
endif()
install(TARGETS sowx
        LIBRARY DESTINATION "${SOWX_PYTHON_INSTALL_DIR}/pivy/gui" COMPONENT python)
install(FILES "${SOWX_PYTHON_OUTPUT_DIR}/pivy/gui/sowx.py"
        DESTINATION "${SOWX_PYTHON_INSTALL_DIR}/pivy/gui" COMPONENT python)
if(SOWX_PYTHON_GENERATE_PYI)
  install(FILES "${SOWX_PYTHON_OUTPUT_DIR}/pivy/gui/sowx.pyi"
          DESTINATION "${SOWX_PYTHON_INSTALL_DIR}/pivy/gui" COMPONENT python)
endif()

# ############################################################################
# Tests (pytest, registered in ctest as python_*)
# ############################################################################

# no tests in a wheel build
if(SKBUILD)
  return()
endif()

execute_process(
  COMMAND ${Python_EXECUTABLE} -m pytest --version
  RESULT_VARIABLE _pytest_result
  OUTPUT_QUIET ERROR_QUIET)
if(NOT _pytest_result EQUAL 0)
  message(WARNING "pytest not available: the python_* tests are not registered")
  return()
endif()

enable_testing()

# test-only SWIG modules: Coin type sharing and the Phoenix bridge
set(SOWX_PYTHON_TESTMODS_DIR "${CMAKE_CURRENT_BINARY_DIR}/testmods")
sowx_add_swig_module(coin_share tests/modules/coin_share.i "${SOWX_PYTHON_TESTMODS_DIR}")
target_link_libraries(coin_share PRIVATE Coin::Coin)
sowx_add_swig_module(wx_bridge tests/modules/wx_bridge.i "${SOWX_PYTHON_TESTMODS_DIR}")
target_link_libraries(wx_bridge PRIVATE ${wxWidgets_LIBRARIES})

# sitecustomize.py puts the build tree module first in pivy.gui
set(SOWX_PYTHON_TESTENV_DIR "${CMAKE_CURRENT_BINARY_DIR}/testenv")
configure_file(tests/sitecustomize.py.in "${SOWX_PYTHON_TESTENV_DIR}/sitecustomize.py" @ONLY)

# python_<name>: tests/test_<name>.py. Return code 77 (no display) = skipped.
foreach(name spike_coin spike_wx lifecycle renderarea viewers components
             devices inventory examples)
  add_test(NAME python_${name}
           COMMAND ${Python_EXECUTABLE} -m pytest -q -p no:cacheprovider
                   "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_${name}.py")
  set_tests_properties(python_${name} PROPERTIES
    TIMEOUT 300
    SKIP_RETURN_CODE 77
    ENVIRONMENT_MODIFICATION
      "PYTHONPATH=path_list_prepend:${SOWX_PYTHON_TESTENV_DIR};PYTHONPATH=path_list_prepend:${SOWX_PYTHON_TESTMODS_DIR}"
    ENVIRONMENT "SOWX_PYTHON_EXAMPLES_DIR=${CMAKE_CURRENT_SOURCE_DIR}/examples")
endforeach()
