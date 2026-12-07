
# The tests use the header-only variant of Boost.Test
# (boost/test/included/unit_test.hpp and BOOST_TEST_NO_LIB), so only the
# Boost headers are required, not the compiled unit_test_framework library.
find_package(Boost 1.48)

if(Boost_FOUND)

    include(${wxWidgets_USE_FILE})
    add_definitions(-DWXINTL_NO_GETTEXT_MACRO -DSOWX_INTERNAL=1)

    include_directories(
            $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src>
            $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src>
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${wxWidgets_INCLUDE_DIRS}
            ${Boost_INCLUDE_DIRS}
    )

    add_subdirectory(devices)
    add_subdirectory(widgets)

    set(TEST_NAME test_sowx)
    add_executable(${TEST_NAME} TestSuiteMain.cpp TestSoWx.cpp TestSoWxComponent.cpp TestSoWxFullViewer.cpp)
    target_link_libraries(${TEST_NAME}  SoWx )

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
else()
    message(WARNING "Boost test not available!")
endif()
