# The examples that read a data file (09.4.PickAction: star.iv,
# 10.6.PickFilterTopLevel: parkbench.iv, 16.3.AttachEditor: dogDish.iv)
# search it in the current directory: run them from test-code/data.

executable(02.1.Cone SOURCES 02.1.Cone.cpp LIBS SoWx)

executable(02.3.Trackball SOURCES 02.3.Trackball.cpp LIBS SoWx)

executable(09.4.PickAction  SOURCES 09.4.PickAction.cpp LIBS SoWx)

executable(10.1.addEventCB SOURCES 10.1.addEventCB.cpp LIBS SoWx)

executable(10.6.PickFilterTopLevel SOURCES 10.6.PickFilterTopLevel.cpp LIBS SoWx)

executable(16.1.Overlay SOURCES 16.1.Overlay.cpp LIBS SoWx)

executable(16.3.AttachEditor SOURCES 16.3.AttachEditor.cpp LIBS SoWx)
