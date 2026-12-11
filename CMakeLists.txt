cmake_minimum_required(VERSION 3.10)

set(gui wx)
set(Gui Wx)
set(GUI WX)
set(WIDGET wxWindow*)
set(EVENT wxEvent&)

set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_STANDARD 11)

function(dump_variable)
  if (SO${GUI}_VERBOSE)
    foreach(f ${ARGN})
      if (DEFINED ${f})
        message("${f} = ${${f}}")
      else()
        message("${f} = ***UNDEF***")
      endif()
    endforeach()
  endif()
endfunction()

function(report_prepare)
  set(multiValueArgs IF_APPLE IF_WIN32)
  cmake_parse_arguments(REPORT "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )
  if (REPORT_IF_APPLE AND APPLE)
    list(APPEND res ${REPORT_IF_APPLE})
  endif()
  if (REPORT_IF_WIN32 AND WIN32)
    list(APPEND res ${REPORT_IF_WIN32})
  endif()
  list(APPEND res ${REPORT_UNPARSED_ARGUMENTS})
  list(APPEND PACKAGE_OPTIONS ${res})
  set(PACKAGE_OPTIONS "${PACKAGE_OPTIONS}" PARENT_SCOPE)
endfunction(report_prepare)

set(SO${GUI}_MAJOR_VERSION 0)
set(SO${GUI}_MINOR_VERSION 5)
set(SO${GUI}_MICRO_VERSION 0)
set(SO${GUI}_BETA_VERSION)
set(SO${GUI}_VERSION ${SO${GUI}_MAJOR_VERSION}.${SO${GUI}_MINOR_VERSION}.${SO${GUI}_MICRO_VERSION}${SO${GUI}_BETA_VERSION})

project(So${Gui} VERSION ${SO${GUI}_MAJOR_VERSION}.${SO${GUI}_MINOR_VERSION}.${SO${GUI}_MICRO_VERSION})
string(TOLOWER ${PROJECT_NAME} PROJECT_NAME_LOWER)

# ############################################################################
# these will be removed after upgrading CMake minimum version to 3.9.6
set(PROJECT_DESCRIPTION   "SoWx is a wxWidgets Gui-toolkit binding for Coin")
# ############################################################################
 
string(TIMESTAMP SO${GUI}_BUILD_YEAR "%Y")
math(EXPR SO${GUI}_SO_VERSION ${PROJECT_VERSION_MAJOR}*20)
set(VERSION ${SO${GUI}_VERSION})

if(POLICY CMP0054)
  # Only interpret if() arguments as variables or keywords when unquoted.
  cmake_policy(SET CMP0054 NEW)
endif()

if(POLICY CMP0072)
  # get rid of OpenGL GLVND warning from CMake 3.11
  cmake_policy(SET CMP0072 NEW)
endif()

if(POLICY CMP0074)
  # find_package()`` uses ``<PackageName>_ROOT`` variables
  cmake_policy(SET CMP0074 NEW)
endif()

if(POLICY CMP0075)
  # get rid of CMAKE_REQUIRED_LIBRARIES warning from CMake 3.12
  cmake_policy(SET CMP0075 NEW)
endif()

# ############################################################################
# Prevent in-source builds, as they often cause severe build problems
# ############################################################################

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
  message(FATAL_ERROR "${CMAKE_PROJECT_NAME} requires an out of source build. Please create a separate build directory and run 'cmake <path_to_${CMAKE_PROJECT_NAME}> [options]' from there.")
endif()

# ############################################################################
# Include necessary submodules
# ############################################################################

include(CheckCXXSourceCompiles)
include(CheckFunctionExists)
include(CheckIncludeFiles)
include(CheckLibraryExists)
include(CheckStructHasMember)
include(CheckSymbolExists)
include(CMakeDependentOption)
include(GNUInstallDirs)

# ############################################################################
# Provide options to customise the build
# ############################################################################

option(SO${GUI}_VERBOSE "Verbose build " OFF)
option(COIN_IV_EXTENSIONS "Enable extra Open Inventor extensions" ON)
option(SO${GUI}_BUILD_SHARED_LIBS "Build shared libraries" ON)
option(WITH_STATIC_DEFAULTS "Enable statically linked in default materials" ON)
option(HAVE_SPACENAV_SUPPORT "Enable Space Navigator support" ON)
option(SO${GUI}_USE_CPACK "If enabled the cpack subrepo is mandatory" OFF)
option(SO${GUI}_BUILD_DOCUMENTATION "Build and install API documentation (requires Doxygen)." OFF)
option(SO${GUI}_BUILD_AWESOME_DOCUMENTATION "Build and install API documentation in new modern style (requires Doxygen)." OFF)
option(SO${GUI}_BUILD_TESTS "Build small test programs." OFF)
option(SO${GUI}_BUILD_UNIT_TESTS "Build unit test." OFF)
option(SO${GUI}_BUILD_PYTHON "Build the Python binding pivy.gui.sowx (requires SWIG, pivy and wxPython)." OFF)
option(SO${GUI}_BUILD_TODO_EXAMPLES "Build the test-code examples of the SoXt classes not implemented yet (test-code/todo: they do not compile until the classes exist)." OFF)
option(SO${GUI}_SANITIZE_ADDRESS "Add sanitize address options." OFF)
option(SO${GUI}_USE_OIV "Use Open Inventor implementation." OFF)
# EGL: the OpenGL canvas of wxWidgets made with EGL instead of GLX, needed
# to run natively on Wayland. AUTO enables it when wxWidgets is built with
# it (wxUSE_GLCANVAS_EGL in 3.2, wxHAS_EGL in 3.3); ON requires it.
set(SO${GUI}_BUILD_EGL "AUTO" CACHE STRING
    "Use the EGL OpenGL canvas of wxWidgets (native Wayland): AUTO, ON or OFF")
set_property(CACHE SO${GUI}_BUILD_EGL PROPERTY STRINGS AUTO ON OFF)

cmake_dependent_option(SO${GUI}_BUILD_INTERNAL_DOCUMENTATION "Document internal code not part of the API." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_MAN "Build So${Gui} man pages." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_QTHELP "Build QtHelp documentation." OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)
cmake_dependent_option(SO${GUI}_BUILD_DOC_CHM "Build compressed HTML help manual (requires HTML help compiler)" OFF "SO${GUI}_BUILD_DOCUMENTATION" OFF)

cmake_dependent_option(SO${GUI}_BUILD_MAC_FRAMEWORK "Build framework instead of dylib on Mac OS X when ON. Only valid if SO${GUI}_BUILD_SHARED_LIBS is ON." OFF "APPLE;NOT IOS;SO${GUI}_BUILD_SHARED_LIBS" OFF)

report_prepare(
  COIN_IV_EXTENSIONS
  SO${GUI}_BUILD_SHARED_LIBS
  WITH_STATIC_DEFAULTS
  HAVE_SPACENAV_SUPPORT
  SO${GUI}_BUILD_DOCUMENTATION
  SO${GUI}_BUILD_AWESOME_DOCUMENTATION
  SO${GUI}_BUILD_INTERNAL_DOCUMENTATION
  SO${GUI}_BUILD_DOC_MAN
  SO${GUI}_BUILD_DOC_QTHELP
  SO${GUI}_BUILD_DOC_CHM
  IF_APPLE
    SO${GUI}_BUILD_MAC_FRAMEWORK
)

# ############################################################################
# Find all necessary and optional SoWx dependencies
# ############################################################################

# Fail early if one of the required packages cannot be found

if(NOT SO${GUI}_USE_OIV)
	find_package(Coin REQUIRED)
else()
	find_path(OIV_INCLUDE_DIR "Inventor/SoDB.h")
	if(NOT OIV_INCLUDE_DIR)
		message(FATAL_ERROR "Open Inventor Missing")	
	endif()
	find_library(OIV_LIBRARY "Inventor")
	if(NOT OIV_LIBRARY)
		message(FATAL_ERROR "Open Inventor Missing")
    endif()
    add_definitions(-DHAVE_OIV=1)
endif()

find_package(OpenGL REQUIRED)
find_package(wxWidgets REQUIRED gl core base propgrid)


# ##########################################################################
# EGL (native Wayland)
# ##########################################################################
# The canvas type (GLX or EGL) is decided when wxWidgets is built: SoWx can
# only check it. Coin chooses between its GLX and EGL code at run time, from
# the current context, if it was built with EGL (COIN_BUILD_EGL, Coin >= 4.0.1):
# it then exports the eglglue_* functions.
set(SO${GUI}_HAVE_EGL OFF)
set(SO${GUI}_WX_HAS_EGL OFF)
set(SO${GUI}_COIN_HAS_EGL OFF)
if(UNIX AND NOT APPLE AND NOT SO${GUI}_BUILD_EGL STREQUAL "OFF")
  set(CMAKE_REQUIRED_INCLUDES ${wxWidgets_INCLUDE_DIRS})
  set(CMAKE_REQUIRED_DEFINITIONS)
  foreach(def IN LISTS wxWidgets_DEFINITIONS)
    list(APPEND CMAKE_REQUIRED_DEFINITIONS "-D${def}")
  endforeach()
  check_cxx_source_compiles("
    #include <wx/defs.h>
    #if !wxUSE_GLCANVAS
    #error no OpenGL canvas
    #endif
    /* wxWidgets 3.2: wxUSE_GLCANVAS_EGL; 3.3: wxHAS_EGL */
    #if !defined(wxHAS_EGL) && !(defined(wxUSE_GLCANVAS_EGL) && wxUSE_GLCANVAS_EGL)
    #error no EGL canvas
    #endif
    int main() { return 0; }" SO${GUI}_WX_GLCANVAS_EGL)
  unset(CMAKE_REQUIRED_DEFINITIONS)
  unset(CMAKE_REQUIRED_INCLUDES)
  if(SO${GUI}_WX_GLCANVAS_EGL)
    set(SO${GUI}_WX_HAS_EGL ON)
  endif()

  if(NOT SO${GUI}_USE_OIV)
    set(CMAKE_REQUIRED_LIBRARIES Coin::Coin)
    check_cxx_source_compiles("
      extern \"C\" void eglglue_cleanup(void);
      int main() { void (*f)(void) = &eglglue_cleanup; return f ? 0 : 1; }"
      SO${GUI}_COIN_EGLGLUE)
    unset(CMAKE_REQUIRED_LIBRARIES)
    if(SO${GUI}_COIN_EGLGLUE)
      set(SO${GUI}_COIN_HAS_EGL ON)
      # SoWxOffscreen: the native offscreen context of a Coin built with EGL
      # cannot be used (see SoWxOffscreen.cpp)
      add_definitions(-DSOWX_COIN_HAS_EGL=1)
    endif()
  endif()

  if(SO${GUI}_WX_HAS_EGL)
    set(SO${GUI}_HAVE_EGL ON)
    add_definitions(-DUSE_EGL=1)
    if(NOT SO${GUI}_COIN_HAS_EGL)
      message(WARNING "wxWidgets uses EGL for its OpenGL canvas but Coin was "
                      "built without EGL (COIN_BUILD_EGL): Coin will treat the "
                      "EGL contexts as GLX ones. Use a Coin built with EGL.")
    endif()
  elseif(SO${GUI}_BUILD_EGL STREQUAL "ON")
    message(FATAL_ERROR "SO${GUI}_BUILD_EGL=ON but wxWidgets has no EGL OpenGL "
                        "canvas: build wxWidgets with wxUSE_GLCANVAS_EGL "
                        "(./configure --enable-glcanvasegl, or CMake "
                        "-DwxUSE_GLCANVAS_EGL=ON).")
  endif()
endif()
message(STATUS "EGL: ${SO${GUI}_HAVE_EGL} (wxWidgets EGL canvas: ${SO${GUI}_WX_HAS_EGL}, Coin EGL: ${SO${GUI}_COIN_HAS_EGL})")
# On Mac OS X, GLX is provided as a separate OpenGL implementation, different
# from the standard OpenGL framework which provides support for GLUT and native
# Mac OS X applications.
if (X11_FOUND)
  if (APPLE)
    find_path(X11_GL_INCLUDE_PATH GL/glx.h ${X11_INC_SEARCH_PATH})
    if (NOT X11_GL_INCLUDE_PATH)
      message(FATAL_ERROR "Could not find GL/glx.h")
    endif()

    find_library(X11_GL_LIB GL ${X11_LIB_SEARCH_PATH})
    if (NOT X11_GL_LIB)
      message(FATAL_ERROR "Could not find libGL.dylib")
    endif()

    find_library(X11_GLU_LIB GLU ${X11_LIB_SEARCH_PATH})
    if (NOT X11_GLU_LIB)
      message(FATAL_ERROR "Could not find libGLU.dylib")
    endif()
    set(SOWX_OPENGL_INCLUDE_DIRECTORIES ${X11_INCLUDE_DIR} ${X11_GL_INCLUDE_PATH})
    set(SOWX_OPENGL_LIBRARIES ${X11_GL_LIB} ${X11_GLU_LIB})
  else ()
    set(SOWX_OPENGL_INCLUDE_DIRECTORIES ${X11_INCLUDE_DIR} ${OPENGL_INCLUDE_DIR})
    set(SOWX_OPENGL_LIBRARIES ${OPENGL_LIBRARIES})
  endif ()
endif()

# ##########################################################################
# pkg-config file (SoWx.pc)
# ##########################################################################
# A dependency goes in "Requires" only if pkg-config knows it; otherwise its
# flags go in "Cflags" and "Libs":
# - wxWidgets installs no .pc file: its flags come from wx-config, through
#   FindwxWidgets (the gl, core, base and propgrid components).
# - Coin installs Coin.pc, but not every distribution ships it (e.g. the
#   Debian/Ubuntu package libcoin-dev): use the Coin::Coin target then.
# - OpenGL: the .pc file of libglvnd is "gl".

# Appends the include directories and the library of an imported target to
# the variables named by cflags_var and libs_var.
function(sowx_pkg_flags_from_target target cflags_var libs_var)
  set(cflags ${${cflags_var}})
  set(libs ${${libs_var}})
  get_target_property(include_dirs ${target} INTERFACE_INCLUDE_DIRECTORIES)
  if(include_dirs)
    foreach(dir IN LISTS include_dirs)
      if(NOT dir IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
        list(APPEND cflags "-I${dir}")
      endif()
    endforeach()
  endif()
  # The import library on Windows (MinGW), the library elsewhere. A target
  # can be imported in several configurations (e.g. Coin installed in Debug
  # and Release): take the one of the SoWx build, else a release one.
  set(library)
  get_target_property(imported_configs ${target} IMPORTED_CONFIGURATIONS)
  if(NOT imported_configs)
    set(imported_configs)
  endif()
  set(configs)
  if(CMAKE_BUILD_TYPE)
    string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type)
    list(APPEND configs ${CMAKE_MAP_IMPORTED_CONFIG_${build_type}} ${build_type})
  endif()
  list(APPEND configs RELEASE RELWITHDEBINFO MINSIZEREL NOCONFIG NONE ${imported_configs})
  list(REMOVE_DUPLICATES configs)
  set(candidates)
  foreach(config IN LISTS configs)
    string(TOUPPER "${config}" config)
    if(config IN_LIST imported_configs)
      list(APPEND candidates ${config})
    endif()
  endforeach()
  foreach(suffix IN ITEMS ${candidates} "")
    if(suffix)
      set(suffix "_${suffix}")
    endif()
    foreach(property IMPORTED_IMPLIB IMPORTED_LOCATION)
      get_target_property(library ${target} ${property}${suffix})
      if(library)
        break()
      endif()
    endforeach()
    if(library)
      break()
    endif()
  endforeach()
  if(library)
    list(APPEND libs "${library}")
  endif()
  set(${cflags_var} ${cflags} PARENT_SCOPE)
  set(${libs_var} ${libs} PARENT_SCOPE)
endfunction()

set(SO${GUI}_PKG_DEPS)
set(SO${GUI}_PKG_DEPS_CFLAGS)
set(SO${GUI}_PKG_DEPS_LIBS)
find_package(PkgConfig QUIET)

# Coin or SGI Open Inventor
if(SO${GUI}_USE_OIV)
  if(NOT OIV_INCLUDE_DIR IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    list(APPEND SO${GUI}_PKG_DEPS_CFLAGS "-I${OIV_INCLUDE_DIR}")
  endif()
  list(APPEND SO${GUI}_PKG_DEPS_LIBS "${OIV_LIBRARY}")
else()
  if(PKG_CONFIG_FOUND)
    pkg_check_modules(SOWX_PC_COIN QUIET Coin)
  endif()
  if(SOWX_PC_COIN_FOUND AND SOWX_PC_COIN_VERSION VERSION_EQUAL Coin_VERSION)
    list(APPEND SO${GUI}_PKG_DEPS Coin)
  else()
    sowx_pkg_flags_from_target(Coin::Coin SO${GUI}_PKG_DEPS_CFLAGS SO${GUI}_PKG_DEPS_LIBS)
  endif()
endif()

# wxWidgets
foreach(dir IN LISTS wxWidgets_INCLUDE_DIRS)
  if(NOT dir IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
    list(APPEND SO${GUI}_PKG_DEPS_CFLAGS "-I${dir}")
  endif()
endforeach()
foreach(definition IN LISTS wxWidgets_DEFINITIONS)
  list(APPEND SO${GUI}_PKG_DEPS_CFLAGS "-D${definition}")
endforeach()
list(APPEND SO${GUI}_PKG_DEPS_CFLAGS ${wxWidgets_CXX_FLAGS})
foreach(library IN LISTS wxWidgets_LIBRARIES)
  if(library STREQUAL "")
    continue()   # the list from wx-config can have empty elements
  elseif(IS_ABSOLUTE "${library}" OR library MATCHES "^-")
    list(APPEND SO${GUI}_PKG_DEPS_LIBS "${library}")
  else()
    list(APPEND SO${GUI}_PKG_DEPS_LIBS "-l${library}")
  endif()
endforeach()

# OpenGL (on macOS -framework OpenGL is added to SO${GUI}_PKG_LIBS below)
if(PKG_CONFIG_FOUND AND NOT APPLE)
  pkg_check_modules(SOWX_PC_GL QUIET gl)
endif()
if(SOWX_PC_GL_FOUND)
  list(APPEND SO${GUI}_PKG_DEPS gl)
elseif(NOT APPLE)
  foreach(library IN LISTS OPENGL_LIBRARIES)
    if(IS_ABSOLUTE "${library}" OR library MATCHES "^-")
      list(APPEND SO${GUI}_PKG_DEPS_LIBS "${library}")
    else()
      list(APPEND SO${GUI}_PKG_DEPS_LIBS "-l${library}")
    endif()
  endforeach()
endif()

list(REMOVE_DUPLICATES SO${GUI}_PKG_DEPS_CFLAGS)
string(REPLACE ";" " " SO${GUI}_PKG_DEPS "${SO${GUI}_PKG_DEPS}")
string(REPLACE ";" " " SO${GUI}_PKG_DEPS_CFLAGS "${SO${GUI}_PKG_DEPS_CFLAGS}")
string(REPLACE ";" " " SO${GUI}_PKG_DEPS_LIBS "${SO${GUI}_PKG_DEPS_LIBS}")

# ##########################################################################
# Setup build environment
# ##########################################################################

if (SO${GUI}_SANITIZE_ADDRESS)
    if(MSVC)
        add_compile_options(/fsanitize=address)
    else()
        # AddressSanitizer, with LeakSanitizer on Linux.
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

if(MSVC)
  # Force to always compile with W4
  if(CMAKE_CXX_FLAGS MATCHES "/W[0-4]")
    string(REGEX REPLACE "/W[0-4]" "/W4" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
  endif()
elseif(CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wno-long-long -pedantic -Wextra")
endif()

if(NOT CMAKE_BUILD_TYPE)
  # Has no effect for multi configuration generators (VisualStudio, Xcode).
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose type of build, options are Debug, Release, RelWithDebInfo, MinSizeRel." FORCE)
endif()
# Set common output directories for all targets built.
# First for the generic no-config case (e.g. with mingw)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
# Second, for multi-config builds (e.g. msvc)
foreach (_config ${CMAKE_CONFIGURATION_TYPES})
  string(TOUPPER ${_config} _config)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/lib")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/lib")
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_config} "${CMAKE_BINARY_DIR}/bin")
endforeach()

set(GUI_TOOLKIT_VERSION ${wxWidgets_VERSION_MAJOR}.${wxWidgets_VERSION_MINOR}.${wxWidgets_VERSION_PATCH})

if(WIN32)
  if(MINGW)
    set(SO${GUI}_DEFAULT_SHARED_POSTFIX "")
    set(SO${GUI}_DEFAULT_STATIC_POSTFIX "")
  else()
    # On Windows the major version number is part of the library name
    set(SO${GUI}_DEFAULT_SHARED_POSTFIX ${PROJECT_VERSION_MAJOR})
    set(SO${GUI}_DEFAULT_STATIC_POSTFIX ${PROJECT_VERSION_MAJOR}s)
  endif()
  if(SO${GUI}_BUILD_SHARED_LIBS)
    set(SO${GUI}_DEFAULT_POSTFIX ${SO${GUI}_DEFAULT_SHARED_POSTFIX})
    set(SO${GUI}_PKG_FLAGS "-DSOWX_DLL")
  else()
    set(SO${GUI}_DEFAULT_POSTFIX ${SO${GUI}_DEFAULT_STATIC_POSTFIX})
    set(SO${GUI}_PKG_FLAGS "-DSOWX_NOT_DLL")
  endif()
  set(CMAKE_RELEASE_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_MINSIZEREL_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_RELWITHDEBINFO_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX})
  set(CMAKE_DEBUG_POSTFIX ${SO${GUI}_DEFAULT_POSTFIX}d)
  set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME}")
elseif(APPLE)
  if(POLICY CMP0042)
    # get rid of MACOSX_RPATH warning on Mac OS X from CMake 3.12.2
    cmake_policy(SET CMP0042 NEW)
  endif()

  if(POLICY CMP0068)
    # get rid of BUILD_WITH_INSTALL_RPATH warning on Mac OS X from CMake 3.12.2
    cmake_policy(SET CMP0068 NEW)
  endif()

  if(POLICY CMP0075)
    # get rid of CMAKE_REQUIRED_LIBRARIES warning from CMake 3.12
    cmake_policy(SET CMP0075 NEW)
  endif()

  configure_file(${CMAKE_SOURCE_DIR}/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist)
  configure_file(${CMAKE_SOURCE_DIR}/version.plist.in ${CMAKE_BINARY_DIR}/version.plist)
  set(HAVE_GZDOPEN)

  #get rid of all warning related to OpenGL deprecation
  add_definitions(-DGL_SILENCE_DEPRECATION)

  if(SO${GUI}_BUILD_MAC_FRAMEWORK)
    set(SO${GUI}_MAC_FRAMEWORK ${SO${GUI}_BUILD_MAC_FRAMEWORK})
    set(SO${GUI}_MAC_FRAMEWORK_NAME "SoWx")
    set(SO${GUI}_MAC_FRAMEWORK_PREFIX "${CMAKE_INSTALL_PREFIX}")
    set(SO${GUI}_MAC_FRAMEWORK_VERSION "A") # SoWx2 will be "B", to allow parallel installations of SoWx1
    set(PACKAGING_FRAMEWORK_NAME "${SO${GUI}_MAC_FRAMEWORK_NAME}")

    # package config *.pc entries
    set(frameworkdir "${SO${GUI}_MAC_FRAMEWORK_PREFIX}/${SO${GUI}_MAC_FRAMEWORK_NAME}.framework")
    set(includedir "${frameworkdir}/Versions/${SO${GUI}_MAC_FRAMEWORK_VERSION}/Resources/include")
    set(ivincludedir "${includedir}")
    set(SO${GUI}_PKG_FLAGS "-F${SO${GUI}_MAC_FRAMEWORK_PREFIX}")
    set(SO${GUI}_PKG_LIBS "-Wl,-F${SO${GUI}_MAC_FRAMEWORK_PREFIX} -Wl,-framework,${SO${GUI}_MAC_FRAMEWORK_NAME} -Wl,-framework,Inventor -Wl,-framework,OpenGL")
  else()
    set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME} -Wl,-framework,OpenGL")
  endif()

  # Let's enable all OS X specific code
  set(SO${GUI}_MACOSX_FRAMEWORK ${SO${GUI}_BUILD_MAC_FRAMEWORK})
  set(SO${GUI}_MACOS_10 1)
  set(SO${GUI}_MACOS_10_3 1)
else()
  set(SO${GUI}_PKG_LIBS "-l${PROJECT_NAME}")
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

check_symbol_exists(__func__ "" FUNC)
check_symbol_exists(__PRETTY_FUNCTION__ "" PRETTY_FUNCTION)
check_symbol_exists(__FUNCTION__ "" FUNCTION)
if(FUNC)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __func__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __func__)
elseif(PRETTY_FUNCTION)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __PRETTY_FUNCTION__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __PRETTY_FUNCTION__)
elseif(FUNCTION)
  set(HAVE_C_COMPILER_FUNCTION_NAME_VAR __FUNCTION__)
  set(HAVE_CPP_COMPILER_FUNCTION_NAME_VAR __FUNCTION__)
endif()

set(CMAKE_REQUIRED_INCLUDES ${SOWX_OPENGL_INCLUDE_DIRECTORIES})
if(NOT SO${GUI}_USE_OIV)
	set(CMAKE_REQUIRED_LIBRARIES Coin::Coin ${SOWX_OPENGL_LIBRARIES})
else()
	set(CMAKE_REQUIRED_LIBRARIES ${OIV_LIBRARY} ${SOWX_OPENGL_LIBRARIES})
endif()

check_include_files(windows.h HAVE_WINDOWS_H)
if(HAVE_WINDOWS_H)
  check_include_files("windows.h;GL/gl.h" HAVE_GL_GL_H)
  check_include_files("windows.h;GL/glu.h" HAVE_GL_GLU_H)
elseif(APPLE)
  check_include_files(OpenGL/gl.h HAVE_OPENGL_GL_H)
  check_include_files(OpenGL/glu.h HAVE_OPENGL_GLU_H)
else()
  check_include_files(GL/gl.h HAVE_GL_GL_H)
  check_include_files(GL/glu.h HAVE_GL_GLU_H)
endif()

check_include_files(dirent.h HAVE_DIRENT_H)  # SoWxMaterialList: palettes on disk
# MSVC ships no <dirent.h>: the palette scan uses the minimal one in src/win32
if(MSVC AND NOT HAVE_DIRENT_H)
  set(HAVE_DIRENT_H 1)
  set(SOWX_DIRENT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/win32)
endif()
check_include_files(dlfcn.h HAVE_DLFCN_H)
check_include_files(inttypes.h HAVE_INTTYPES_H)
check_include_files(memory.h HAVE_MEMORY_H)
check_include_files(netinet/in.h HAVE_NETINET_IN_H)
check_include_files(sys/types.h HAVE_SYS_TYPES_H)
if(HAVE_SYS_TYPES_H)
  check_cxx_source_compiles("
    #include <sys/types.h>
    #include <pthread.h>
    int main() { struct timespec timeout; timeout.tv_nsec = 0; return 0; }
  " HAVE_PTHREAD_TIMESPEC_NSEC)
else()
  check_cxx_source_compiles("
    #include <pthread.h>
    int main() { struct timespec timeout; timeout.tv_nsec = 0; return 0; }
  " HAVE_PTHREAD_TIMESPEC_NSEC)
endif()

check_cxx_source_compiles("
  #include <GL/gl.h>
  #include <GL/glx.h>
  int main() { (void)glXChooseVisual(0L, 0, 0L); glEnd(); return 0; }
" HAVE_GLX)

check_cxx_source_compiles("
  #include <Inventor/SbImage.h>
  int main() { SbImage::addReadImageCB(NULL, NULL); return 0; }
" HAVE_SBIMAGE_ADDREADIMAGECB)
check_cxx_source_compiles("
  #include <Inventor/nodes/SoPerspectiveCamera.h>
  int main() { SoPerspectiveCamera * c = new SoPerspectiveCamera; c->setStereoMode(SoCamera::MONOSCOPIC); return 0; }
" HAVE_SOCAMERA_SETSTEREOMODE)
check_cxx_source_compiles("
  #include <Inventor/misc/SoContextHandler.h>
  int main() { SoContextHandler::destructingContext(0); return 0; }
" HAVE_SOCONTEXTHANDLER)
check_cxx_source_compiles("
  #include <Inventor/events/SoKeyboardEvent.h>
  int main() { SoKeyboardEvent::Key key = SoKeyboardEvent::DELETE; return 0; }
" HAVE_SOKEYBOARDEVENT_DELETE)
check_cxx_source_compiles("
  #include <Inventor/events/SoMouseButtonEvent.h>
  int main() { SoMouseButtonEvent::Button button = SoMouseButtonEvent::BUTTON5; return 0; }
" HAVE_SOMOUSEBUTTONEVENT_BUTTON5)
check_cxx_source_compiles("
  #include <Inventor/nodes/SoPolygonOffset.h>
  int main() { SoPolygonOffset * p = new SoPolygonOffset; return 0; }
" HAVE_SOPOLYGONOFFSET)
check_cxx_source_compiles("
  #include <Inventor/actions/SoGLRenderAction.h>
  int main() { int num = (int) SoGLRenderAction::SORTED_LAYERS_BLEND; return 0; }
" HAVE_SORTED_LAYERS_BLEND)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLBackground.h>
  int main() { SoVRMLBackground * p = new SoVRMLBackground; return 0; }
" HAVE_SOVRMLBACKGROUND)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLFog.h>
  int main() { SoVRMLFog * p = new SoVRMLFog; return 0; }
" HAVE_SOVRMLFOG)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLMaterial.h>
  int main() { SoVRMLMaterial * p = new SoVRMLMaterial; return 0; }
" HAVE_SOVRMLMATERIAL)
check_cxx_source_compiles("
  #include <Inventor/VRMLnodes/SoVRMLViewpoint.h>
  int main() { SoVRMLViewpoint * p = new SoVRMLViewpoint; return 0; }
" HAVE_SOVRMLVIEWPOINT)
check_cxx_source_compiles("
  #include <Inventor/SbColorRGBA.h>
  int main() { SbColorRGBA c; return 0; }
" HAVE_SBCOLORRGBA_H)
check_cxx_source_compiles("
  #include <Inventor/SbColorRGBA.h>
  #include <Inventor/SoSceneManager.h>
  int main() { SoSceneManager * p = new SoSceneManager; SbColorRGBA c = p->getBackgroundColorRGBA(); return 0; }
" HAVE_SOSCENEMANAGER_GETBACKGROUNDCOLORRGBA)

unset(CMAKE_REQUIRED_LIBRARIES)

check_include_files(stdint.h HAVE_STDINT_H)
check_include_files(stdlib.h HAVE_STDLIB_H)
check_include_files(strings.h HAVE_STRINGS_H)
check_include_files(string.h HAVE_STRING_H)
check_include_files(sys/stat.h HAVE_SYS_STAT_H)
check_include_files(sys/time.h HAVE_SYS_TIME_H)
check_include_files(unistd.h HAVE_UNISTD_H)
check_include_files("assert.h;ctype.h;errno.h;float.h;limits.h;locale.h;math.h;setjmp.h;signal.h;stdarg.h;stddef.h;stdio.h;stdlib.h;string.h;time.h" STDC_HEADERS)
if(HAVE_WINDOWS_H)
  check_include_files("windows.h;tlhelp32.h" HAVE_TLHELP32_H)
  check_cxx_source_compiles("
    #include <windows.h>
    int main() {
      CreateDirectory(NULL, NULL);
      RemoveDirectory(NULL);
      SetLastError(0);
      GetLastError();
      LocalAlloc(0, 1);
      LocalFree(NULL);
      return 0;
    }
  " HAVE_WIN32_API)
  check_symbol_exists(LoadLibrary windows.h HAVE_WIN32_LOADLIBRARY)
  if(HAVE_WIN32_LOADLIBRARY)
    set(HAVE_DYNAMIC_LINKING 1)
  endif()
  check_symbol_exists(GetEnvironmentVariable windows.h HAVE_GETENVIRONMENTVARIABLE)
endif()

set(USE_EXCEPTIONS ON)
# TODO: joystick support (SoWxLinuxJoystick): enable on Linux once ported.
set(HAVE_JOYSTICK_LINUX OFF)

unset(CMAKE_REQUIRED_INCLUDES)

set(PACKAGE ${PROJECT_NAME})
set(PACKAGE_DESCRIPTION "A wxWidgets Gui-toolkit binding for Coin")
set(PACKAGE_BUGREPORT "https://github.com/coin3d/${PROJECT_NAME_LOWER}/issues")
set(PACKAGE_NAME ${PROJECT_NAME})
set(PACKAGE_STRING "${PROJECT_NAME} ${PROJECT_VERSION}")
set(PACKAGE_TARNAME ${PROJECT_NAME_LOWER})
set(PACKAGE_URL "https://github.com/coin3d/${PROJECT_NAME_LOWER}")
set(PACKAGE_VERSION ${PROJECT_VERSION})
set(PACKAGE_HOST ${CMAKE_HOST_SYSTEM_PROCESSOR}-${CMAKE_HOST_SYSTEM_NAME})
set(PACKAGE_COMPILER ${CMAKE_CXX_COMPILER})
set(PACKAGE_REQUIREMENTS "${SOWX_PKG_DEPS}")

# ############################################################################
# Setup targets in subdirectories
# ############################################################################

add_subdirectory(data)
add_subdirectory(src)

# enable_testing() before test-code: some of its programs are also
# registered as tests.
if (SO${GUI}_BUILD_UNIT_TESTS OR SO${GUI}_BUILD_PYTHON)
  enable_testing()
endif()

##### small test programs (to be run interactively)
if (SO${GUI}_BUILD_TESTS)
  add_subdirectory(test-code)
endif()

##### unit test (to be run automatically)
if (SO${GUI}_BUILD_UNIT_TESTS)
  add_subdirectory(testsuite)
endif()

##### Python binding pivy.gui.sowx, with its tests (python/CMakeLists.txt)
if (SO${GUI}_BUILD_PYTHON)
  add_subdirectory(python)
endif()

############################################################################
# New CPACK section, please see the README file inside cpack.d directory.
if (SO${GUI}_USE_CPACK)
  add_subdirectory(cpack.d)

  # Debian packages: cpack.d sets no dependencies, so add them here.
  # - libsowx: the shared libraries it links to, computed by dpkg-shlibdeps
  #   (only possible when Coin comes from a Debian package);
  # - libsowx-dev: libsowx of the same version and the development packages
  #   whose headers the SoWx headers include (Coin, wxWidgets, OpenGL).
  # The settings are appended to the generated cpack.d/debian.cmake.
  find_program(SOWX_DPKG_QUERY dpkg-query)
  if (SOWX_DPKG_QUERY AND EXISTS "${CMAKE_CURRENT_BINARY_DIR}/cpack.d/debian.cmake")
    # Debian package owning <file> (empty if none).
    function(sowx_deb_package_of file out)
      set(pkg "")
      if (EXISTS "${file}")
        get_filename_component(file "${file}" REALPATH)
        execute_process(COMMAND ${SOWX_DPKG_QUERY} -S "${file}"
          OUTPUT_VARIABLE res ERROR_QUIET RESULT_VARIABLE rc
          OUTPUT_STRIP_TRAILING_WHITESPACE)
        if (rc EQUAL 0 AND res MATCHES "^([^:,]+)")
          set(pkg "${CMAKE_MATCH_1}")
        endif()
      endif()
      set(${out} "${pkg}" PARENT_SCOPE)
    endfunction()

    # Debian package owning <header> in one of the given include directories.
    function(sowx_deb_package_of_header header out)
      set(pkg "")
      foreach(dir IN LISTS ARGN)
        if (NOT pkg AND EXISTS "${dir}/${header}")
          sowx_deb_package_of("${dir}/${header}" pkg)
        endif()
      endforeach()
      set(${out} "${pkg}" PARENT_SCOPE)
    endfunction()

    if (SO${GUI}_USE_OIV)
      set(sowx_inventor_includes "${OIV_INCLUDE_DIR}")
      set(sowx_inventor_library "${OIV_LIBRARY}")
    else()
      get_target_property(sowx_inventor_includes Coin::Coin INTERFACE_INCLUDE_DIRECTORIES)
      get_target_property(sowx_inventor_library Coin::Coin LOCATION)
    endif()
    list(APPEND sowx_inventor_includes ${CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES})

    set(sowx_dev_depends "")
    sowx_deb_package_of_header("Inventor/SoDB.h" pkg ${sowx_inventor_includes})
    list(APPEND sowx_dev_depends ${pkg})
    sowx_deb_package_of_header("wx/setup.h" pkg ${wxWidgets_INCLUDE_DIRS})
    list(APPEND sowx_dev_depends ${pkg})
    sowx_deb_package_of_header("GL/gl.h" pkg ${OPENGL_INCLUDE_DIR} ${CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES})
    list(APPEND sowx_dev_depends ${pkg})
    list(REMOVE_DUPLICATES sowx_dev_depends)
    list(JOIN sowx_dev_depends ", " sowx_dev_depends)

    sowx_deb_package_of("${sowx_inventor_library}" sowx_inventor_package)
    find_program(SOWX_DPKG_SHLIBDEPS dpkg-shlibdeps)
    # CPackDeb needs the file utility to run dpkg-shlibdeps
    find_program(SOWX_FILE_UTILITY file)
    set(sowx_shlibdeps OFF)
    if (NOT SOWX_DPKG_SHLIBDEPS OR NOT SOWX_FILE_UTILITY)
      message(WARNING "dpkg-shlibdeps or file not found (packages dpkg-dev and file): "
                      "the dependencies of the Debian runtime package are not set")
    elseif (NOT sowx_inventor_package)
      message(WARNING "${sowx_inventor_library} does not belong to a Debian package: "
                      "the dependencies of the Debian runtime package are not set")
    else()
      set(sowx_shlibdeps ON)
    endif()

    file(APPEND "${CMAKE_CURRENT_BINARY_DIR}/cpack.d/debian.cmake" "
##############################################################################
# Dependencies, appended by the SoWx CMakeLists.txt
set(CPACK_DEBIAN_ENABLE_COMPONENT_DEPENDS ON)
set(CPACK_DEBIAN_RUNTIME_PACKAGE_SHLIBDEPS ${sowx_shlibdeps})
set(CPACK_DEBIAN_DEVELOPMENT_PACKAGE_DEPENDS \"${sowx_dev_depends}\")
")
    message(STATUS "Debian package dependencies: runtime from dpkg-shlibdeps ${sowx_shlibdeps}, development: ${sowx_dev_depends}")
  endif()
endif()


