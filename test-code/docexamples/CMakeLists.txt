# The self-contained examples of the documentation (the \code blocks in the
# comments of the classes, without the license header), built to check that
# they compile. When one changes, change the comment too.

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
