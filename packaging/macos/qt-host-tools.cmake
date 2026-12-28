# Qt's CMake files point moc, uic and rcc at the macOS programs, which can't run
# on Linux. Defining these targets first makes Qt use the Linux ones instead.
foreach(tool moc uic rcc)
  if(NOT TARGET Qt5::${tool})
    add_executable(Qt5::${tool} IMPORTED GLOBAL)
    set_target_properties(Qt5::${tool} PROPERTIES IMPORTED_LOCATION "${QT_HOST_BINS}/${tool}")
  endif()
endforeach()
