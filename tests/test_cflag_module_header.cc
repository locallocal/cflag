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

// Uses cflag through the header while test_cflag_module.cc imports the module.
// Both must reach the same global flag set.

#include <string>
#include <vector>

#include "cflag.h"

namespace module_test {

std::vector<std::string>& header_args() { return cflag::args(); }

void header_parse(const std::vector<std::string>& arguments) { cflag::parse(arguments); }

}  // namespace module_test
