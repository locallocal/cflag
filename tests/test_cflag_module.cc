// Copyright 2022 locallocal
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gtest/gtest.h>

#include <string>
#include <vector>

import cflag;

namespace module_test {

enum class mode {
    safe,
    fast,
};

// Set through the header in test_cflag_module_header.cc.
std::vector<std::string>& header_args();
void header_parse(const std::vector<std::string>& arguments);

}  // namespace module_test

namespace cflag {

template <>
struct flag_traits<module_test::mode> {
    static const std::string& type_name() {
        static const std::string value = "mode";
        return value;
    }

    static std::string format(module_test::mode value) { return value == module_test::mode::safe ? "safe" : "fast"; }

    static bool parse(const std::string& value, module_test::mode& output) {
        if (value == "safe") {
            output = module_test::mode::safe;
            return true;
        }
        if (value == "fast") {
            output = module_test::mode::fast;
            return true;
        }
        return false;
    }

    static bool has_implicit_value() { return false; }
};

}  // namespace cflag

TEST(test_module, test_global_var_and_varp) {
    int port = 0;
    bool daemon = false;
    std::string config;
    const std::vector<std::string> arguments{"test-module", "--port", "8080", "-dcsettings.json", "input.txt"};

    cflag::reset();
    cflag::var(&port, "port", 80, "server port.");
    cflag::varp(&daemon, "daemon", "d", false, "run as daemon.");
    cflag::varp(&config, "config", "c", std::string("default.json"), "config file.");
    cflag::parse(arguments);

    EXPECT_EQ(8080, port);
    EXPECT_TRUE(daemon);
    EXPECT_EQ("settings.json", config);
    ASSERT_EQ(1u, cflag::args().size());
    EXPECT_EQ("input.txt", cflag::args()[0]);
}

TEST(test_module, test_flag_set_and_builtin_traits) {
    cflag::flag_set flags;
    double ratio = 0.0;
    const std::vector<std::string> arguments{"test-module", "--ratio=0.25"};

    flags.var(&ratio, "ratio", 1.0, "ratio.");
    flags.parse(arguments);

    EXPECT_DOUBLE_EQ(0.25, ratio);
    EXPECT_EQ("double", cflag::flag_traits<double>::type_name());
    EXPECT_EQ(cflag::flag_file_format::automatic, cflag::flag_file_format{});
}

TEST(test_module, test_custom_flag_traits) {
    module_test::mode mode = module_test::mode::safe;
    const std::vector<std::string> arguments{"test-module", "--mode=fast"};

    cflag::reset();
    cflag::var(&mode, "mode", module_test::mode::safe, "execution mode.");
    cflag::parse(arguments);

    EXPECT_EQ(module_test::mode::fast, mode);
}

TEST(test_module, test_shares_global_flag_set_with_header) {
    int port = 0;

    cflag::reset();
    cflag::var(&port, "port", 80, "server port.");
    module_test::header_parse({"test-module", "--port=9000", "rest"});

    EXPECT_EQ(9000, port);
    EXPECT_EQ(&cflag::args(), &module_test::header_args());
    ASSERT_EQ(1u, module_test::header_args().size());
    EXPECT_EQ("rest", module_test::header_args()[0]);
}
