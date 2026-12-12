
set(TEST_NAME test_sowx_widgets)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoWxGLArea.cpp TestSoWxThumbWheel.cpp TestWxNativePopupMenu.cpp)
target_link_libraries(${TEST_NAME}  ${SOWX_INTERNAL_LIBRARY} )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
sowx_test_environment(${TEST_NAME})
