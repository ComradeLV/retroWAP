add_executable(retroWAP
  main.cpp
  mainwindow.cpp
  documentview.cpp
  actionspanel.cpp
  debugpanel.cpp
  linklabel.cpp
  bookmarkmanager.cpp
  bookmarksdialog.cpp
  bookmarkspanel.cpp
)

target_include_directories(retroWAP PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(retroWAP PRIVATE retroWapCore ${QT_LIBS})
