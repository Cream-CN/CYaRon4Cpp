// CYaRon4Cpp - C++20 named module interface.
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Module name: cyaron
//
//     import cyaron;
//
// The module wraps the legacy header-only library. The umbrella header
// `cyaron/cyaron.hpp` is imported as a legacy header unit and re-exported, so
// namespace, names and signatures are the same as with
// `#include <cyaron/cyaron.hpp>`. The header-only path remains supported for
// toolchains that do not implement C++20 modules or legacy header units.
//
// Notes:
//   * Use either `import cyaron;` or the umbrella `#include` in a translation
//     unit; do not mix the two.
//   * Header units do not export preprocessor macros: `CYARON_VERSION*` are
//     available only through the umbrella header.
//   * Module and header-unit support varies by toolchain. This file uses the
//     standard C++20 module syntax and the `export import "header-name"`
//     header-unit re-export model used by MSVC's `std.compat`.
export module cyaron;

export import "cyaron/cyaron.hpp";
