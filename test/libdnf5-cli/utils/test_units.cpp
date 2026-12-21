// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "test_units.hpp"

#include "libdnf5-cli/utils/units.hpp"

#include <string>

CPPUNIT_TEST_SUITE_REGISTRATION(UnitsTest);

void UnitsTest::setUp() {}
void UnitsTest::tearDown() {}

void UnitsTest::test_format_size() {
    using libdnf5::cli::utils::units::format_size;

    constexpr int64_t KiB = 1024;
    constexpr int64_t MiB = 1024 * KiB;
    constexpr int64_t GiB = 1024 * MiB;

    // bytes are exact integers
    CPPUNIT_ASSERT_EQUAL(std::string("0 B"), format_size(0));
    CPPUNIT_ASSERT_EQUAL(std::string("512 B"), format_size(512));
    // exact multiples keep a single decimal place
    CPPUNIT_ASSERT_EQUAL(std::string("1.0 KiB"), format_size(KiB));
    CPPUNIT_ASSERT_EQUAL(std::string("2.0 GiB"), format_size(2 * GiB));
    // fractional sizes are no longer rounded to an integer (2.3 GiB must not become 2 GiB)
    CPPUNIT_ASSERT_EQUAL(std::string("2.3 GiB"), format_size(2 * GiB + 300 * MiB));
    CPPUNIT_ASSERT_EQUAL(std::string("1.5 MiB"), format_size(MiB + 512 * KiB));
}
