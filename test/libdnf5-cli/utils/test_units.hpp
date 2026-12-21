// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef TEST_LIBDNF5_CLI_UTILS_UNITS_HPP
#define TEST_LIBDNF5_CLI_UTILS_UNITS_HPP


#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>


class UnitsTest : public CppUnit::TestCase {
    CPPUNIT_TEST_SUITE(UnitsTest);

    CPPUNIT_TEST(test_format_size);

    CPPUNIT_TEST_SUITE_END();

public:
    void setUp() override;
    void tearDown() override;

    void test_format_size();
};


#endif  // TEST_LIBDNF5_CLI_UTILS_UNITS_HPP
