function(executable executable_name)
    set(options OPTIONAL WINDOWS)
    set(multiValueArgs SOURCES LIBS )
    cmake_parse_arguments(executable "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN} )
    add_executable(${executable_name} ${executable_SOURCES})
    if( ${executable_WINDOWS} AND MSVC)
        set_target_properties(${executable_name}  PROPERTIES LINK_FLAGS /SUBSYSTEM:WINDOWS)
    endif()
    target_link_libraries(${executable_name} ${executable_LIBS} )
endfunction(executable)

dump_variable(
        Coin_LIBRARY
        WXWIDGETS_LIBRARIES
)

include(${wxWidgets_USE_FILE})
add_definitions(-DWXINTL_NO_GETTEXT_MACRO)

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
)

# With the todo examples the other ones use the missing classes too
# (Toolmaker/SceneTumble.cpp: SoWxResource).
if(SO${GUI}_BUILD_TODO_EXAMPLES)
    add_definitions(-DSOWX_TODO_EXAMPLES)
endif()

add_subdirectory(base)
add_subdirectory(assertdbg)
add_subdirectory(components)
add_subdirectory(docexamples)
add_subdirectory(Mentor)
add_subdirectory(Toolmaker)
add_subdirectory(samples)
add_subdirectory(viewers)
add_subdirectory(widgets)
add_subdirectory(wxWidgets)

# Examples of classes not implemented yet (REVIEW_PLAN.txt C-7..C-12).
if(SO${GUI}_BUILD_TODO_EXAMPLES)
    add_subdirectory(todo)
endif()
