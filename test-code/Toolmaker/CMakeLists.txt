# Examples from The Inventor Toolmaker.
# Usage: tumble [file.iv] (without a file it reads bird.iv from the
# current directory: run it from test-code/data)
executable(tumble SOURCES tumble.cpp SceneTumble.cpp LIBS SoWx)
