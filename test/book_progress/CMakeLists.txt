add_executable(BookProgressTest
  BookProgressTest.cpp
)

target_link_libraries(BookProgressTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(BookProgressTest)
