// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "test_repo_pgp.hpp"

#include "repo/repo_pgp.hpp"


CPPUNIT_TEST_SUITE_REGISTRATION(RepoPgpTest);

void RepoPgpTest::test_is_signing_key_not_found_error() {
    using libdnf5::repo::is_signing_key_not_found_error;

    CPPUNIT_ASSERT(!is_signing_key_not_found_error(nullptr));
    CPPUNIT_ASSERT(!is_signing_key_not_found_error(""));
    CPPUNIT_ASSERT(!is_signing_key_not_found_error("Some other GPG error"));

    // Exact librepo message (English / C locale)
    CPPUNIT_ASSERT(is_signing_key_not_found_error("Signing key not found"));
    CPPUNIT_ASSERT(is_signing_key_not_found_error("repomd.xml GPG signature verification error: Signing key not found"));

    // Translated wrapper that appends text after the English librepo fragment
    // (Dutch nl_NL ends the outer message with "mislukt").
    CPPUNIT_ASSERT(is_signing_key_not_found_error(
        "Downloaden van metadata (baseurl: \"https://example.test\") voor repository \"test\": "
        "repomd.xml GPG signature verification error: Signing key not found mislukt"));
}
