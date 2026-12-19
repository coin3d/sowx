set(TEST_NAME test_sowx_devices)
set(SOWX_DEVICES_TEST_SOURCES ../TestSuiteMain.cpp TestSoWxKeyboardP.cpp TestSoWxDevices.cpp
                              TestSoWx6DOF.cpp)
if(HAVE_JOYSTICK_LINUX)
    list(APPEND SOWX_DEVICES_TEST_SOURCES TestSoWxLinuxJoystick.cpp)
endif()
add_executable(${TEST_NAME} ${SOWX_DEVICES_TEST_SOURCES})
target_link_libraries(${TEST_NAME}  ${SOWX_INTERNAL_LIBRARY} )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
sowx_test_environment(${TEST_NAME})
