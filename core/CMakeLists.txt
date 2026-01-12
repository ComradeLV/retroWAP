add_library(retroWapCore
  navigator.cpp
  wmlmodel.cpp
  wmlparser.cpp
  wmlvariables.cpp
)

target_include_directories(retroWapCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(retroWapCore PUBLIC ${QT_LIBS})
