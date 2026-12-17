// CYaRon4Cpp - test runner
// SPDX-License-Identifier: LGPL-3.0-or-later
#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

int main() {
    // Every test that touches randomness seeds explicitly, so the suite is
    // reproducible regardless of run order.
    return cyaron_test::run_all();
}