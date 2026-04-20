add_executable(retroWAP
  actionspanel.cpp
  actionspanel.h
  bookmarkmanager.cpp
  bookmarkmanager.h
  bookmarksdialog.cpp
  bookmarksdialog.h
  bookmarkspanel.cpp
  bookmarkspanel.h
  combostyle.cpp
  combostyle.h
  debugpanel.cpp
  debugpanel.h
  documentview.cpp
  documentview.h
  linklabel.cpp
  linklabel.h
  main.cpp
  mainwindow.cpp
  mainwindow.h
  resources.qrc
  thememanager.cpp
  thememanager.h
)

set_target_properties(retroWAP PROPERTIES AUTORCC ON)

target_link_libraries(retroWAP PRIVATE retroWapCore ${QT_LIBS})
