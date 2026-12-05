find_package(GTest REQUIRED)

add_executable(cflag-test
    test_cflag_bool.cc
    test_cflag_builtin_types.cc
    test_cflag_common.cc
    test_cflag_fixed_width.cc
    test_cflag_flag_file.cc
    test_cflag_float.cc
    test_cflag_int.cc
    test_cflag_string.cc
    test_cflag_template.cc
)
target_link_libraries(cflag-test PRIVATE GTest::Main cflag::cflag)

include(GoogleTest)
gtest_discover_tests(cflag-test)

if (CFLAG_BUILD_MODULE)
    add_executable(cflag-module-test
        test_cflag_module.cc
        test_cflag_module_header.cc
    )
    target_link_libraries(cflag-module-test PRIVATE GTest::Main cflag::module)
    set_target_properties(cflag-module-test PROPERTIES CXX_EXTENSIONS OFF)
    gtest_discover_tests(cflag-module-test)
endif()
