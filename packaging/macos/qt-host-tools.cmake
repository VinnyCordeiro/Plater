# Settings for the macOS cross build. CMake reads this file at every project()
# call, so each target is only defined if it doesn't exist yet.

# Qt's CMake files point moc, uic and rcc at the macOS programs, which can't run
# on Linux. Defining these targets first makes Qt use the Linux ones instead.
foreach(tool moc uic rcc)
  if(NOT TARGET Qt5::${tool})
    add_executable(Qt5::${tool} IMPORTED GLOBAL)
    set_target_properties(Qt5::${tool} PROPERTIES IMPORTED_LOCATION "${QT_HOST_BINS}/${tool}")
  endif()
endforeach()

# The Open SDK has no GLU header, so newer CMake versions don't define
# OpenGL::GLU. Point it at the two functions in packaging/macos/glu instead;
# the OpenGL framework itself is linked through OpenGL::GL.
if(NOT TARGET OpenGL::GLU)
  add_library(OpenGL::GLU INTERFACE IMPORTED GLOBAL)
  set_target_properties(OpenGL::GLU PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}/glu")
endif()
