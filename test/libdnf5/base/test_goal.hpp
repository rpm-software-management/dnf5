// Copyright Contributors to the DNF5 project.
// Copyright Contributors to the libdnf project.
// SPDX-License-Identifier: GPL-2.0-or-later
//
// This file is part of libdnf: https://github.com/rpm-software-management/libdnf/
//
// Libdnf is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// Libdnf is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with libdnf.  If not, see <https://www.gnu.org/licenses/>.


#ifndef TEST_LIBDNF5_BASE_GOAL_HPP
#define TEST_LIBDNF5_BASE_GOAL_HPP


#include "libdnf_private_test_case.hpp"

#include <cppunit/extensions/HelperMacros.h>


class BaseGoalTest : public LibdnfPrivateTestCase {
    CPPUNIT_TEST_SUITE(BaseGoalTest);

#ifndef WITH_PERFORMANCE_TESTS
    CPPUNIT_TEST(test_install);
    CPPUNIT_TEST(test_install_not_available);
    CPPUNIT_TEST(test_install_multilib_all);
    CPPUNIT_TEST(test_install_obsoleted_older_other_arch);
    CPPUNIT_TEST(test_install_installed_pkg);
    CPPUNIT_TEST(test_install_or_reinstall);
    CPPUNIT_TEST(test_install_from_cmdline);
    CPPUNIT_TEST(test_install_from_cmdline_multiple_resolves);
    CPPUNIT_TEST(test_reinstall);
    CPPUNIT_TEST(test_reinstall_installed_package);
    CPPUNIT_TEST(test_reinstall_from_cmdline);
    CPPUNIT_TEST(test_reinstall_user);
    CPPUNIT_TEST(test_remove);
    CPPUNIT_TEST(test_remove_not_installed);
    CPPUNIT_TEST(test_bootable_kernel_protection);
    CPPUNIT_TEST(test_installonly_bootable_kernels);
    CPPUNIT_TEST(test_upgrade);
    CPPUNIT_TEST(test_upgrade_from_cmdline);
    CPPUNIT_TEST(test_upgrade_not_downgrade_from_cmdline);
    CPPUNIT_TEST(test_upgrade_not_installed_from_cmdline);
    CPPUNIT_TEST(test_upgrade_not_available);
    CPPUNIT_TEST(test_upgrade_all);
    CPPUNIT_TEST(test_upgrade_user);
    CPPUNIT_TEST(test_downgrade);
    CPPUNIT_TEST(test_downgrade_from_cmdline);
    CPPUNIT_TEST(test_downgrade_user);
    CPPUNIT_TEST(test_distrosync);
    CPPUNIT_TEST(test_distrosync_all);
#endif

#ifdef WITH_PERFORMANCE_TESTS
#endif

    CPPUNIT_TEST_SUITE_END();

public:
    void setUp() override;

    void test_install();
    void test_install_not_available();
    void test_install_multilib_all();
    void test_install_obsoleted_older_other_arch();
    void test_install_installed_pkg();
    void test_install_or_reinstall();
    void test_install_from_cmdline();
    void test_install_from_cmdline_multiple_resolves();
    void test_reinstall();
    void test_reinstall_installed_package();
    void test_reinstall_from_cmdline();
    void test_reinstall_user();
    void test_remove();
    void test_remove_not_installed();
    void test_bootable_kernel_protection();
    void test_installonly_bootable_kernels();
    void test_upgrade();
    void test_upgrade_from_cmdline();
    void test_upgrade_not_downgrade_from_cmdline();
    void test_upgrade_not_installed_from_cmdline();
    void test_upgrade_not_available();
    void test_upgrade_all();
    void test_upgrade_user();
    void test_downgrade();
    void test_downgrade_from_cmdline();
    void test_downgrade_user();
    void test_distrosync();
    void test_distrosync_all();
};


#endif  // TEST_LIBDNF5_BASE_GOAL_HPP
