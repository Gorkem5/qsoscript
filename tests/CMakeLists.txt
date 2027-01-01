add_executable(qs_tests
  test_main.cpp
  test_expr.cpp
  test_program.cpp
  test_cabrillo.cpp
)
target_link_libraries(qs_tests PRIVATE qslib)
target_include_directories(qs_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME qs_tests COMMAND qs_tests)
