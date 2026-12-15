// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef LIBDNF5_TEST_REPO_REPO_PGP_HPP
#define LIBDNF5_TEST_REPO_REPO_PGP_HPP

#include <cppunit/TestCase.h>
#include <cppunit/extensions/HelperMacros.h>


class RepoPgpTest : public CppUnit::TestCase {
    CPPUNIT_TEST_SUITE(RepoPgpTest);
    CPPUNIT_TEST(test_is_signing_key_not_found_error);
    CPPUNIT_TEST_SUITE_END();

public:
    void test_is_signing_key_not_found_error();
};

#endif
