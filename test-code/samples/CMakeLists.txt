# Samples from apps/samples of SGI Open Inventor.
executable(spaceball SOURCES spaceball.cpp LIBS SoWx)

# SoWxWalkViewer with the spaceball (SoWxSpacenavDevice is still a no-op).
# Usage: spballViewer [file.iv] (default: parkbench.iv, run from test-code/data)
executable(spballViewer SOURCES spballViewer.cpp LIBS SoWx)
