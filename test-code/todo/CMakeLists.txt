# Examples of the SGI SoXt classes that SoWx does not implement yet
# (REVIEW_PLAN.txt, sections 9 and 10). They are written against the SGI
# API and DO NOT COMPILE until the class exists: they are built only with
# -DSOWX_BUILD_TODO_EXAMPLES=ON, as acceptance checks while the classes
# are implemented. When a class is done, move its example to the right
# directory and build it always.

# C-7 SoWxWalkViewer (and C-13 SoWxSpacenavDevice).
# Usage: spballViewer [file.iv] (default: parkbench.iv, run from test-code/data)
executable(spballViewer SOURCES spballViewer.cpp LIBS SoWx)

# C-8 SoWxTransformSliderSet, SoWxLightSliderSet, SoWxMaterialSliderSet
executable(slidersets SOURCES slidersets.cpp LIBS SoWx)

# C-11 SoWxPrintDialog
executable(printdialog SOURCES printdialog.cpp LIBS SoWx)

# C-12 SoWxClipboard
executable(clipboard SOURCES clipboard.cpp LIBS SoWx)
