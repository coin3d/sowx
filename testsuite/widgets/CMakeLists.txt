
set(TEST_NAME test_sowx_widgets)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoWxGLArea.cpp TestWxNativePopupMenu.cpp)
target_link_libraries(${TEST_NAME}  SoWx )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
