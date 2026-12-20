
set(TEST_NAME test_sowx_viewers)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoWxFullViewer.cpp TestSoWxPlaneViewer.cpp
                              TestSoWxWalkViewer.cpp TestSoWxViewerClipboard.cpp)
target_link_libraries(${TEST_NAME}  SoWx )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
sowx_test_environment(${TEST_NAME})
