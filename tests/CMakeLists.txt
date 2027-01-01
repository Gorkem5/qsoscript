add_executable(qs_tests
  test_main.cpp
  test_expr.cpp
  test_program.cpp
  test_cabrillo.cpp
  test_engine.cpp
  test_callsign.cpp
  test_checker.cpp
)
target_link_libraries(qs_tests PRIVATE qslib)
target_include_directories(qs_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(qs_tests PRIVATE EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples")
add_test(NAME qs_tests COMMAND qs_tests)

# end-to-end through the real binary
add_test(NAME cli_run_example
  COMMAND qsoscript run ${CMAKE_SOURCE_DIR}/examples/frostbite.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr)
set_tests_properties(cli_run_example PROPERTIES PASS_REGULAR_EXPRESSION "FINAL SCORE:  310")
add_test(NAME cli_explain_example
  COMMAND qsoscript explain ${CMAKE_SOURCE_DIR}/examples/frostbite.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr 5)
set_tests_properties(cli_explain_example PROPERTIES PASS_REGULAR_EXPRESSION "new multiplier: qth=ON")
add_test(NAME cli_explain_out_of_range
  COMMAND qsoscript explain ${CMAKE_SOURCE_DIR}/examples/frostbite.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr 99)
set_tests_properties(cli_explain_out_of_range PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli_check_example
  COMMAND qsoscript check ${CMAKE_SOURCE_DIR}/examples/winter-dx.rules)
set_tests_properties(cli_check_example PROPERTIES PASS_REGULAR_EXPRESSION "winter-dx.rules: ok")
add_test(NAME cli_csv_bad_path
  COMMAND qsoscript run ${CMAKE_SOURCE_DIR}/examples/frostbite.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr
          --csv ${CMAKE_BINARY_DIR}/no-such-dir/out.csv)
set_tests_properties(cli_csv_bad_path PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli_csv_written
  COMMAND qsoscript run ${CMAKE_SOURCE_DIR}/examples/frostbite.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr
          --csv ${CMAKE_BINARY_DIR}/frostbite-out.csv)
add_test(NAME cli_missing_rules_file
  COMMAND qsoscript run ${CMAKE_SOURCE_DIR}/examples/nope.rules ${CMAKE_SOURCE_DIR}/examples/frostbite.cbr)
set_tests_properties(cli_missing_rules_file PROPERTIES WILL_FAIL TRUE)
