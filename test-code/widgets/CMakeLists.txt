
executable(thumbwheel SOURCES thumbwheel.cpp LIBS SoWx OPTIONAL WINDOWS)

if(NOT MSVC)
	executable(glarea SOURCES glarea.cpp LIBS SoWx OPTIONAL WINDOWS)
	# glarea opens no window: run it as a regression test of
	# ConvertWXAttrsWxGLFormat (it used to corrupt the heap). Registered only
	# when testing is enabled (SOWX_BUILD_UNIT_TESTS).
	add_test(NAME test_code_glarea COMMAND glarea)
endif()
