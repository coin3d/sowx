executable(crash
        SOURCES crash.cpp
        LIBS SoWx)

executable(teardown-asan
        SOURCES teardown_asan.cpp
        LIBS SoWx)

executable(glshot
        SOURCES glshot.cpp
        LIBS SoWx)
