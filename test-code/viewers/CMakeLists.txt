# Usage: trims [left|right|bottom|all]
executable(trims SOURCES trims.cpp LIBS SoWx OPTIONAL WINDOWS)

if(NOT MSVC)
	executable(fullviewer SOURCES fullviewer.cpp LIBS SoWx)
endif()

executable(examinerviewer SOURCES examinerviewer.cpp LIBS SoWx)

executable(examinerviewer_with_callback SOURCES examinerviewer_with_callback.cpp LIBS SoWx)

# Usage: planeviewer [file.iv]
executable(planeviewer SOURCES planeviewer.cpp LIBS SoWx)

# Usage: walkviewer [file.iv]
executable(walkviewer SOURCES walkviewer.cpp LIBS SoWx)

executable(embeddedexaminer SOURCES embeddedexaminer.cpp LIBS SoWx)

executable(allviewer SOURCES allviewer.cpp LIBS SoWx)

if(NOT SO${GUI}_USE_OIV)
	executable(background_canvas SOURCES background_canvas.cpp LIBS SoWx OpenGL::GL)
endif()
