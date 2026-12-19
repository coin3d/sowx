executable(coloreditor SOURCES coloreditor.cpp LIBS SoWx)

executable(coloreditor_embedded SOURCES coloreditor_embedded.cpp LIBS SoWx)

executable(materialeditor SOURCES materialeditor.cpp LIBS SoWx)

executable(materialeditor_embedded SOURCES materialeditor_embedded.cpp LIBS SoWx)

# light, material and transform slider sets on the nodes of a scene
executable(slidersets SOURCES slidersets.cpp LIBS SoWx)

# copy and paste of the selection with SoWxClipboard (c, x, v)
executable(clipboard SOURCES clipboard.cpp LIBS SoWx)

# two directional light editors: copy a light from one, paste it in the other (Edit menu)
executable(dirlighteditor SOURCES dirlighteditor.cpp LIBS SoWx)

# Usage: clipboardsync [paste] [auto]: the clipboard of the system between two instances
executable(clipboardsync SOURCES clipboardsync.cpp LIBS SoWx)

# print the scene of a viewer, or write it to a file, with SoWxPrintDialog
executable(printdialog SOURCES printdialog.cpp LIBS SoWx)

# Usage: materiallist [dir] (dir contains materials/<palette>/<file>)
executable(materiallist SOURCES materiallist.cpp LIBS SoWx)

executable(renderarea SOURCES renderarea.cpp LIBS SoWx)

executable(wx_renderarea SOURCES wx_renderarea.cpp LIBS SoWx OPTIONAL WINDOWS)

executable(scrollview SOURCES scrollview.cpp LIBS SoWx)

executable(tripleview SOURCES tripleview.cpp LIBS SoWx OPTIONAL WINDOWS)

# Usage: decoration [--on]
executable(decoration SOURCES decoration.cpp LIBS SoWx)

# Usage: graphed [file.iv]
executable(graphed SOURCES graphed.cpp LIBS SoWx)

# Usage: grapheditor_viewer [file.iv]
executable(grapheditor_viewer SOURCES grapheditor_viewer.cpp LIBS SoWx)
