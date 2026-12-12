add_executable(Game2048Test Game2048Test.cpp ../../src/activities/games/Game2048.cpp)
target_compile_definitions(Game2048Test PRIVATE FREEINK_DEVICE_X3=1)
target_link_libraries(Game2048Test PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(Game2048Test)
