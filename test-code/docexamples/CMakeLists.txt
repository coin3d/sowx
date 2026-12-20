# The self-contained examples of the documentation (the \code blocks in the
# comments of the classes, without the license header), built to check that
# they compile. When one changes, change the comment too.

executable(doc_sowx SOURCES sowx.cpp LIBS SoWx)
executable(doc_slider SOURCES slider.cpp LIBS SoWx)
executable(doc_lightsliderset SOURCES lightsliderset.cpp LIBS SoWx)
executable(doc_materialsliderset SOURCES materialsliderset.cpp LIBS SoWx)
executable(doc_transformsliderset SOURCES transformsliderset.cpp LIBS SoWx)
executable(doc_printdialog SOURCES printdialog.cpp LIBS SoWx)
# copy and paste without user interaction: exit status 0 if it worked, so
# it is also a test (registered when testing is enabled, needs a display
# as test_sowx)
executable(doc_clipboard SOURCES clipboard.cpp LIBS SoWx)
add_test(NAME test_code_doc_clipboard COMMAND doc_clipboard)
executable(doc_walkviewer SOURCES walkviewer.cpp LIBS SoWx)
executable(doc_materialeditor SOURCES materialeditor.cpp LIBS SoWx)

# The \code blocks of the comments are the same as the examples above.
add_test(NAME test_code_docexamples_in_step
         COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckDocExamples.cmake)
