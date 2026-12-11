
set(TEST_NAME test_sowx_widgets)
add_executable(${TEST_NAME} ../TestSuiteMain.cpp TestSoWxGLArea.cpp TestSoWxThumbWheel.cpp TestWxNativePopupMenu.cpp)
target_link_libraries(${TEST_NAME}  ${SOWX_INTERNAL_LIBRARY} )

add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
if(SOWX_TEST_ENVIRONMENT)
    set_tests_properties(${TEST_NAME} PROPERTIES ENVIRONMENT "${SOWX_TEST_ENVIRONMENT}")
endif()
