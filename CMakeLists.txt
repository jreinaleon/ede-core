cmake_minimum_required(VERSION 3.16)
project(edelib VERSION 2.1.1 LANGUAGES C CXX)

option(EDELIB_ENABLE_RTTI "Definir EDELIB_HAVE_RTTI" ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacion" FORCE)
endif()
# without -DNDEBUG, same as the previous build system (Jam)
set(CMAKE_C_FLAGS_RELEASE "-O2")
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(EDELIB_MAJOR_VERSION ${PROJECT_VERSION_MAJOR})
set(EDELIB_MINOR_VERSION ${PROJECT_VERSION_MINOR})
set(EDELIB_PATCH_VERSION ${PROJECT_VERSION_PATCH})
set(EDELIB_API_VERSION ${PROJECT_VERSION})

# ---------------------------------------------------------------- comprobaciones
include(CheckIncludeFile)
include(CheckSymbolExists)
include(CheckCSourceCompiles)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PCRE2 REQUIRED IMPORTED_TARGET libpcre2-8)
find_package(X11 REQUIRED)

foreach(h inttypes.h memory.h pty.h stdint.h stdlib.h strings.h string.h sys/stat.h sys/types.h unistd.h libutil.h util.h libintl.h)
  string(TOUPPER "HAVE_${h}" v)
  string(REGEX REPLACE "[/.]" "_" v "${v}")
  check_include_file(${h} ${v})
endforeach()
set(USE_NLS ${HAVE_LIBINTL_H})

set(CMAKE_REQUIRED_DEFINITIONS -D_GNU_SOURCE)
check_symbol_exists(gmtime_r time.h HAVE_GMTIME_R)
check_symbol_exists(localtime_r time.h HAVE_LOCALTIME_R)
check_symbol_exists(daylight time.h HAVE_DAYLIGHT)
check_symbol_exists(stime time.h HAVE_STIME)
check_symbol_exists(grantpt stdlib.h HAVE_GRANTPT)
check_symbol_exists(ptsname stdlib.h HAVE_PTSNAME)
check_symbol_exists(unlockpt stdlib.h HAVE_UNLOCKPT)
check_symbol_exists(_getpty stdlib.h HAVE__GETPTY)
check_symbol_exists(setenv stdlib.h HAVE_SETENV)
check_symbol_exists(unsetenv stdlib.h HAVE_UNSETENV)
check_symbol_exists(daemon unistd.h HAVE_DAEMON)
check_symbol_exists(settimeofday sys/time.h HAVE_SETTIMEOFDAY)
check_symbol_exists(snprintf stdio.h HAVE_SNPRINTF)
check_symbol_exists(vsnprintf stdio.h HAVE_VSNPRINTF)
check_symbol_exists(mmap sys/mman.h HAVE_MMAP)
check_symbol_exists(inotify_init sys/inotify.h HAVE_INOTIFY)
unset(CMAKE_REQUIRED_DEFINITIONS)

check_c_source_compiles([=[
#include <stdio.h>
#define a(...) printf(__VA_ARGS__)
int main(void) { a("x"); return 0; }
]=] HAVE_ISO_VARARGS)
if(NOT HAVE_ISO_VARARGS)
  check_c_source_compiles([=[
#include <stdio.h>
#define a(args...) printf(args)
int main(void) { a("x"); return 0; }
]=] HAVE_GNUC_VARARGS)
endif()

pkg_check_modules(DBUS IMPORTED_TARGET dbus-1)
if(DBUS_FOUND)
  set(HAVE_DBUS 1)
  set(CMAKE_REQUIRED_INCLUDES ${DBUS_INCLUDE_DIRS})
  set(CMAKE_REQUIRED_LIBRARIES ${DBUS_LINK_LIBRARIES})
  check_symbol_exists(dbus_watch_get_unix_fd dbus/dbus.h HAVE_DBUS_WATCH_GET_UNIX_FD)
  unset(CMAKE_REQUIRED_INCLUDES)
  unset(CMAKE_REQUIRED_LIBRARIES)
endif()

find_library(XPM_LIBRARY Xpm)
check_include_file(X11/xpm.h HAVE_X11_XPM_H)
if(XPM_LIBRARY AND HAVE_X11_XPM_H)
  set(HAVE_LIBXPM 1)
endif()

find_program(FLTK_CONFIG fltk-config)
if(FLTK_CONFIG)
  execute_process(COMMAND ${FLTK_CONFIG} --cxxflags OUTPUT_VARIABLE _fl_cxx OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND ${FLTK_CONFIG} --use-images --ldflags OUTPUT_VARIABLE _fl_ld OUTPUT_STRIP_TRAILING_WHITESPACE)
  separate_arguments(FLTK_CXXFLAGS_LIST UNIX_COMMAND "${_fl_cxx}")
  separate_arguments(FLTK_LDFLAGS_LIST UNIX_COMMAND "${_fl_ld}")
  if("${_fl_cxx} ${_fl_ld}" MATCHES "[Xx]ft")
    set(HAVE_FLTK_XFT 1)
  endif()
endif()

# ---------------------------------------------------------------- generated files
set(EDELIB_HAVE_ISO_VARARGS ${HAVE_ISO_VARARGS})
set(EDELIB_HAVE_GNUC_VARARGS ${HAVE_GNUC_VARARGS})
set(EDELIB_HAVE_DBUS ${HAVE_DBUS})
set(EDELIB_HAVE_LIBXPM ${HAVE_LIBXPM})
set(EDELIB_HAVE_FLTK_XFT ${HAVE_FLTK_XFT})
set(EDELIB_HAVE_RTTI ${EDELIB_ENABLE_RTTI})

configure_file(cmake/config.h.cmake.in ${PROJECT_BINARY_DIR}/config.h)
configure_file(cmake/edelib-config.h.cmake.in ${PROJECT_BINARY_DIR}/edelib/edelib-config.h)
configure_file(edelib/Version.h.in ${PROJECT_BINARY_DIR}/edelib/Version.h @ONLY)

# ---------------------------------------------------------------- bibliotecas
set(EDELIB_SOURCES
  src/Missing.c src/Debug.c src/Scheme.cpp src/Color.cpp src/ColorDb.cpp src/Config.cpp
  src/DateTime.cpp src/DesktopFile.cpp src/Directory.cpp src/File.cpp src/FileTest.cpp
  src/IconTheme.cpp src/LabwcSession.cpp src/Listener.cpp src/MimeType.cpp src/Nls.cpp src/Pty.cpp
  src/PtyProcess.cpp src/Regex.cpp src/Resource.cpp src/Run.cpp
  src/Sipc.cpp src/StrUtil.cpp src/TempFile.cpp src/TiXml.cpp
  src/TiXmlParser.cpp src/ts/scheme.c src/ts/utf8.c src/Util.cpp
  src/xdgmime/xdgmime.c src/xdgmime/xdgmimealias.c src/xdgmime/xdgmimecache.c
  src/xdgmime/xdgmimeglob.c src/xdgmime/xdgmimeicon.c src/xdgmime/xdgmimeint.c
  src/xdgmime/xdgmimemagic.c src/xdgmime/xdgmimeparent.c)

set(EDELIB_GUI_SOURCES
  src/AnimateBox.cpp src/DirWatch.cpp src/Ede.cpp src/ExpandableGroup.cpp
  src/FontCache.cpp src/FontChooser.cpp src/ForeignCallback.cpp src/IconChooser.cpp
  src/IconLoader.cpp src/MenuBar.cpp src/MenuBase.cpp src/MenuButton.cpp
  src/MenuItem.cpp src/Menu_add.cpp src/Menu_global.cpp src/MenuTooltip.cpp
  src/MessageBox.cpp src/Netwm.cpp src/SchemeEditor.cpp src/SevenSeg.cpp
  src/TableBase.cpp src/sdbm/sdbm.c src/sdbm/sdbm_hash.c src/sdbm/sdbm_pair.c
  src/Theme.cpp src/ThemeLoader.cpp src/Window.cpp src/WindowUtils.cpp
  src/XSettingsClient.cpp src/XSettingsCommon.cpp src/XSettingsManager.cpp)

set(EDELIB_DBUS_SOURCES
  src/EdbusConnection.cpp src/EdbusData.cpp src/EdbusDict.cpp src/EdbusError.cpp
  src/EdbusList.cpp src/EdbusMessage.cpp src/EdbusObjectPath.cpp)

# TinyScheme uses gettext (SCHEME_FLAGS from Jam)
set_source_files_properties(src/ts/scheme.c src/ts/utf8.c PROPERTIES COMPILE_DEFINITIONS USE_GETTEXT)

# --- generated Scheme headers (they used to be created by configure.in) ---
# gen-c-string.sh derives the variable name from the file it receives,
# so it runs inside sslib/ with the file name without a path
file(MAKE_DIRECTORY ${PROJECT_BINARY_DIR}/sslib ${PROJECT_BINARY_DIR}/src)
foreach(ss init theme)
  add_custom_command(
    OUTPUT ${PROJECT_BINARY_DIR}/sslib/${ss}_ss.h
    COMMAND sh -c "./gen-c-string.sh ${ss}.ss > '${PROJECT_BINARY_DIR}/sslib/${ss}_ss.h'"
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/sslib
    DEPENDS ${PROJECT_SOURCE_DIR}/sslib/${ss}.ss ${PROJECT_SOURCE_DIR}/sslib/gen-c-string.sh
    VERBATIM)
  list(APPEND EDELIB_SS_HEADERS ${PROJECT_BINARY_DIR}/sslib/${ss}_ss.h)
endforeach()
# Theme.cpp and ThemeLoader.cpp include them as "../sslib/xxx_ss.h"; with -I build/src they resolve to build/sslib

function(edelib_common_settings tgt)
  target_include_directories(${tgt} PUBLIC ${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR} ${PROJECT_BINARY_DIR}/edelib)
  target_include_directories(${tgt} PRIVATE ${PROJECT_SOURCE_DIR}/src)
  target_compile_definitions(${tgt} PRIVATE HAVE_CONFIG_H USE_EDELIB_GETTEXT_DOMAIN "E_LOG_DOMAIN=\"edelib\"")
  target_compile_options(${tgt} PRIVATE -Wall)
endfunction()

add_library(edelib ${EDELIB_SOURCES})
target_link_libraries(edelib PUBLIC PkgConfig::PCRE2)
edelib_common_settings(edelib)

if(FLTK_CONFIG)
  add_library(edelib_gui ${EDELIB_GUI_SOURCES} ${EDELIB_SS_HEADERS})
  edelib_common_settings(edelib_gui)
  target_include_directories(edelib_gui PRIVATE ${PROJECT_BINARY_DIR}/src)
  target_compile_options(edelib_gui PRIVATE ${FLTK_CXXFLAGS_LIST})
  # static FLTK libraries must be rescanned by the GNU linker
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(edelib_gui PUBLIC edelib X11::X11 -Wl,--start-group ${FLTK_LDFLAGS_LIST} -Wl,--end-group)
  else()
    target_link_libraries(edelib_gui PUBLIC edelib ${FLTK_LDFLAGS_LIST} X11::X11)
  endif()
  if(HAVE_LIBXPM)
    target_link_libraries(edelib_gui PUBLIC ${XPM_LIBRARY})
  endif()

  if(DBUS_FOUND)
    add_library(edelib_dbus ${EDELIB_DBUS_SOURCES})
    edelib_common_settings(edelib_dbus)
    target_compile_options(edelib_dbus PRIVATE ${FLTK_CXXFLAGS_LIST})
    target_link_libraries(edelib_dbus PUBLIC edelib_gui PkgConfig::DBUS)
  endif()
endif()

# ---------------------------------------------------------------- tests
option(EDELIB_BUILD_TESTS "Compilar los tests" ON)
if(EDELIB_BUILD_TESTS AND TARGET edelib_gui)
  enable_testing()

  # the tests use data files (and their own sources) with a relative path and write
  # temporary files: test/ is copied next to the executable and they run there.
  # If the data changes, cmake has to be run again to copy it.
  file(COPY ${PROJECT_SOURCE_DIR}/test/ DESTINATION ${PROJECT_BINARY_DIR}/test PATTERN "xdg" EXCLUDE)

  set(EDELIB_TEST_SOURCES
    UnitTest.cpp utest.cpp util.cpp missing.cpp strutil.cpp file.cpp file_test.cpp
    directory.cpp datetime.cpp conf.cpp resource.cpp desktopfile.cpp string.cpp
    regex.cpp color.cpp colordb.cpp xml.cpp mime.cpp temp_file.cpp functional.cpp run.cpp
    xsettings.cpp theme.cpp sipc.cpp labwc.cpp run_tests.cpp)
  if(TARGET edelib_dbus)
    list(APPEND EDELIB_TEST_SOURCES dbus.cpp)
  endif()
  list(TRANSFORM EDELIB_TEST_SOURCES PREPEND ${PROJECT_SOURCE_DIR}/test/)

  add_executable(run_tests ${EDELIB_TEST_SOURCES})
  set_target_properties(run_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/test)
  target_compile_definitions(run_tests PRIVATE HAVE_CONFIG_H)
  target_compile_options(run_tests PRIVATE -Wall ${FLTK_CXXFLAGS_LIST})
  if(TARGET edelib_dbus)
    target_link_libraries(run_tests PRIVATE edelib_dbus)
  else()
    target_link_libraries(run_tests PRIVATE edelib_gui)
  endif()

  add_executable(icon-theme ${PROJECT_SOURCE_DIR}/test/xdg/icon-theme.cpp)
  set_target_properties(icon-theme PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/test/xdg)
  target_compile_options(icon-theme PRIVATE -Wall ${FLTK_CXXFLAGS_LIST})
  target_link_libraries(icon-theme PRIVATE edelib_gui)

  # Data files read by the tests; run_tests runs in the build test directory (see add_test below).
  foreach(_f ede.conf test.desktop test.xml test_configlongline.txt theme.et theme-bad.et theme-bad2.et perf/asciidoc.html)
    configure_file(${PROJECT_SOURCE_DIR}/test/${_f} ${PROJECT_BINARY_DIR}/test/${_f} COPYONLY)
  endforeach()

  add_test(NAME edelib COMMAND run_tests WORKING_DIRECTORY ${PROJECT_BINARY_DIR}/test)
endif()

message(STATUS "edelib ${PROJECT_VERSION}: gui=${FLTK_CONFIG} dbus=${DBUS_FOUND} xpm=${HAVE_LIBXPM} xft=${HAVE_FLTK_XFT}")

include(cmake/install-pc.cmake)
include(cmake/install-headers.cmake)

# Install the Scheme scripts (mirrors sslib/Jamfile; json.ss and lazy.ss are not installed there either)
install(FILES sslib/init.ss sslib/init-2.ss sslib/theme.ss DESTINATION lib/edelib/sslib)

# Install the static libraries (only the targets that were actually defined)
foreach(_t edelib edelib_gui edelib_dbus)
  if(TARGET ${_t})
    install(TARGETS ${_t} ARCHIVE DESTINATION lib)
  endif()
endforeach()

# Install the color database and the top-level documentation files
install(FILES tools/colors/rgb.txt DESTINATION share/edelib/colors)
install(FILES README INSTALL COPYING DESTINATION share/doc/edelib-${EDELIB_API_VERSION})

add_subdirectory(tools)

option(EDELIB_BUILD_EXAMPLES "Build the example programs" ON)
if(EDELIB_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

add_subdirectory(po)

add_subdirectory(doc)
