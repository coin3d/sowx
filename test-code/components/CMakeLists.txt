executable(coloreditor SOURCES coloreditor.cpp LIBS SoWx)

executable(coloreditor_embedded SOURCES coloreditor_embedded.cpp LIBS SoWx)

executable(materialeditor  SOURCES materialeditor.cpp LIBS SoWx)

executable(renderarea SOURCES renderarea.cpp LIBS SoWx)

executable(wx_renderarea SOURCES wx_renderarea.cpp LIBS SoWx OPTIONAL WINDOWS)

executable(scrollview SOURCES scrollview.cpp LIBS SoWx)

executable(tripleview SOURCES tripleview.cpp LIBS SoWx OPTIONAL WINDOWS)

# Usage: decoration [--on]
executable(decoration SOURCES decoration.cpp LIBS SoWx)

# Usage: graphed [file.iv]
executable(graphed SOURCES graphed.cpp LIBS SoWx)
