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

// C++20 named module wrapping cflag.h. The header stays the single source of
// truth: it is included in the global module fragment and its public API is
// re-exported below, so `import cflag;` and `#include "cflag.h"` name the same
// entities and share the same global flag set.

module;

#include "cflag.h"

export module cflag;

export namespace cflag {

using cflag::flag_file_format;

using cflag::flag_traits;

using cflag::c_value;
using cflag::flag;
using cflag::flag_set;
using cflag::value;

using cflag::args;
using cflag::global_flag_set;
using cflag::parse;
using cflag::parse_file;
using cflag::reset;
using cflag::usage;
using cflag::var;
using cflag::varp;

}  // namespace cflag
