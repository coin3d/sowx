
set(TEST_NAME test_sowx_viewers)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoWxFullViewer.cpp TestSoWxPlaneViewer.cpp
                              TestSoWxWalkViewer.cpp)
target_link_libraries(${TEST_NAME}  SoWx )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
if(SOWX_TEST_ENVIRONMENT)
    set_tests_properties(${TEST_NAME} PROPERTIES ENVIRONMENT "${SOWX_TEST_ENVIRONMENT}")
endif()
