# edelib tools (mirrors tools/Jamfile and its subdirectories)

# Scripts installed as they are
install(PROGRAMS edelib-catchsegv edelib-mk-indextheme edelib-convert-icontheme DESTINATION bin)

# edelib-script
add_executable(edelib-script edelib-script/edelib-script.cpp)
target_link_libraries(edelib-script PRIVATE edelib)
install(TARGETS edelib-script RUNTIME DESTINATION bin)

# edelib-update-font-cache
if(TARGET edelib_gui)
  add_executable(edelib-update-font-cache edelib-update-font-cache/edelib-update-font-cache.cpp)
  target_compile_options(edelib-update-font-cache PRIVATE ${FLTK_CXXFLAGS_LIST})
  target_link_libraries(edelib-update-font-cache PRIVATE edelib_gui)
  install(TARGETS edelib-update-font-cache RUNTIME DESTINATION bin)
endif()

# edelib-dbus-explorer (needs D-Bus)
if(TARGET edelib_dbus)
  set(_de_dir ${CMAKE_CURRENT_SOURCE_DIR}/edelib-dbus-explorer)
  set(_de_gen ${CMAKE_CURRENT_BINARY_DIR}/dbus-explorer-gen)

  # FLTK older than 1.3.0 has no Fl_Tree: fall back to the copies in missing/
  include(CheckIncludeFileCXX)
  set(CMAKE_REQUIRED_FLAGS "${_fl_cxx}")
  check_include_file_cxx(FL/Fl_Tree.H HAVE_FL_TREE)
  unset(CMAKE_REQUIRED_FLAGS)

  set(_de_files edelib-dbus-explorer.cpp ScriptEditor.cpp ObjectTree.cpp Entity.cpp ScriptDBus.cpp)
  if(NOT HAVE_FL_TREE)
    list(APPEND _de_files missing/Fl_Tree.cpp missing/Fl_Tree_Item_Array.cpp
                          missing/Fl_Tree_Item.cpp missing/Fl_Tree_Prefs.cpp)
  endif()
  list(TRANSFORM _de_files PREPEND "${_de_dir}/")

  # Help.h is generated from edelib-dbus-explorer.txt
  add_custom_command(
    OUTPUT ${_de_gen}/Help.h
    COMMAND ${CMAKE_COMMAND} -E make_directory ${_de_gen}
    COMMAND /bin/sh -c "/bin/sh '${_de_dir}/gen-help.sh' < '${_de_dir}/edelib-dbus-explorer.txt' > '${_de_gen}/Help.h'"
    DEPENDS ${_de_dir}/gen-help.sh ${_de_dir}/edelib-dbus-explorer.txt
    VERBATIM)

  add_executable(edelib-dbus-explorer ${_de_files} ${_de_gen}/Help.h)
  target_include_directories(edelib-dbus-explorer PRIVATE ${_de_dir} ${_de_gen})
  if(NOT HAVE_FL_TREE)
    target_include_directories(edelib-dbus-explorer PRIVATE ${_de_dir}/missing)
  endif()
  target_compile_options(edelib-dbus-explorer PRIVATE ${FLTK_CXXFLAGS_LIST})
  target_link_libraries(edelib-dbus-explorer PRIVATE edelib_dbus)
  install(TARGETS edelib-dbus-explorer RUNTIME DESTINATION bin)
endif()
