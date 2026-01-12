add_executable(retroWapTests
  test_main.cpp
  parser_tests.cpp
  parser_tests.h
  variables_tests.cpp
  variables_tests.h
)

target_link_libraries(retroWapTests PRIVATE retroWapCore ${QT_TEST_LIB} ${QT_LIBS})
add_test(NAME retroWapTests COMMAND retroWapTests)
