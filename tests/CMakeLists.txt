add_executable(retroWapTests
  parser_tests.cpp
  variables_tests.cpp
)

target_link_libraries(retroWapTests PRIVATE retroWapCore ${QT_TEST_LIB} ${QT_LIBS})
add_test(NAME retroWapTests COMMAND retroWapTests)
