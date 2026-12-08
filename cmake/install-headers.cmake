# Install the headers (mirrors edelib/Jamfile)
set(_hdr_core
  ColorDb.h Color.h Config.h DateTime.h Debug.h DesktopFile.h Directory.h File.h
  FileTest.h Functional.h IconTheme.h LabwcSession.h Listener.h  MimeType.h Missing.h
  Namespace.h Nls.h Pty.h PtyProcess.h Regex.h Resource.h Run.h Scheme.h Sipc.h
   StrUtil.h TempFile.h TiXml.h Util.h for-each-macro.h edelib-global.h)

set(_hdr_gui
  AnimateBox.h DirWatch.h Ede.h ExpandableGroup.h FontCache.h FontChooser.h
  ForeignCallback.h IconChooser.h IconLoader.h MenuBar.h MenuBase.h MenuButton.h
  MenuItem.h MenuTooltip.h MessageBox.h Netwm.h SchemeEditor.h SevenSeg.h
  TableBase.h Theme.h ThemeLoader.h Window.h WindowUtils.h WindowXid.h
  XSettingsClient.h XSettingsCommon.h XSettingsManager.h)

set(_hdr_ts ts/scheme.h ts/scheme-private.h ts/opdefines.h)

set(_hdr_dbus
  EdbusConnection.h EdbusContainer.h EdbusData.h EdbusDict.h EdbusError.h
  EdbusList.h EdbusMessage.h EdbusObjectPath.h)

list(TRANSFORM _hdr_core PREPEND "${PROJECT_SOURCE_DIR}/edelib/")
list(TRANSFORM _hdr_gui PREPEND "${PROJECT_SOURCE_DIR}/edelib/")
list(TRANSFORM _hdr_ts PREPEND "${PROJECT_SOURCE_DIR}/edelib/")
list(TRANSFORM _hdr_dbus PREPEND "${PROJECT_SOURCE_DIR}/edelib/")

install(FILES ${_hdr_core} ${_hdr_gui} DESTINATION include/edelib)
# Generated headers live in the build directory
install(FILES ${PROJECT_BINARY_DIR}/edelib/Version.h
              ${PROJECT_BINARY_DIR}/edelib/edelib-config.h
        DESTINATION include/edelib)
install(FILES ${_hdr_ts} DESTINATION include/edelib/ts)
if(HAVE_DBUS)
  install(FILES ${_hdr_dbus} DESTINATION include/edelib)
endif()
