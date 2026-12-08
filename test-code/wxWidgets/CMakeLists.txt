# wxWidgets experiments: layouts and widgets tried out on their own,
# before using them in SoWx.
add_subdirectory(simple)
add_subdirectory(wxFormBuilder)
add_subdirectory(uiaction)

executable(test_egl SOURCES test_egl.cpp LIBS ${wxWidgets_LIBRARIES}  OPTIONAL WINDOWS)

executable(treecontrol SOURCES treecontrol.cpp LIBS ${wxWidgets_LIBRARIES}  OPTIONAL WINDOWS)
executable(propertytree SOURCES propertytree.cpp LIBS ${wxWidgets_LIBRARIES}  OPTIONAL WINDOWS)

# Layout experiments for the viewer decorations.
executable(gridbagsizer SOURCES gridbagsizer.cpp LIBS SoWx OPTIONAL WINDOWS)

executable(buttons SOURCES buttons.cpp LIBS SoWx OPTIONAL WINDOWS)

if(NOT MSVC)
	executable(gridbagsizer2 SOURCES gridbagsizer2.cpp LIBS SoWx OPTIONAL WINDOWS)
	executable(multisizer SOURCES multisizer.cpp LIBS SoWx OPTIONAL WINDOWS)
endif()
