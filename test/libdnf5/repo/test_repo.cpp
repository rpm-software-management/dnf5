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

#include "test_repo.hpp"

#include "../shared/private_accessor.hpp"
#include "utils/string.hpp"

#include <libdnf5/base/base.hpp>
#include <libdnf5/repo/repo_errors.hpp>
#include <libdnf5/utils/locker.hpp>
#include <sys/wait.h>
#include <unistd.h>

#include <filesystem>


CPPUNIT_TEST_SUITE_REGISTRATION(RepoTest);

namespace {

// Accessor of private Base::p_impl, see private_accessor.hpp
create_private_getter_template;
create_getter(load, &libdnf5::repo::Repo::load);

class DownloadCallbacks : public libdnf5::repo::DownloadCallbacks {
public:
    void * add_new_download(
        [[maybe_unused]] void * user_data,
        const char * description,
        [[maybe_unused]] double total_to_download) override {
        ++start_cnt;
        last_user_data = user_data;
        start_what = description;
        return nullptr;
    }

    int end([[maybe_unused]] void * user_cb_data, TransferStatus status, const char * error_message) override {
        ++end_cnt;
        end_error_message = libdnf5::utils::string::c_to_str(error_message);
        if (status == TransferStatus::ERROR) {
            end_error_messages.push_back(end_error_message);
        }
        return 0;
    }

    int progress(
        [[maybe_unused]] void * user_cb_data,
        [[maybe_unused]] double total_to_download,
        [[maybe_unused]] double downloaded) override {
        ++progress_cnt;
        return 0;
    }

    void fastest_mirror(
        [[maybe_unused]] void * user_cb_data,
        [[maybe_unused]] FastestMirrorStage stage,
        [[maybe_unused]] const char * ptr) override {
        ++fastest_mirror_cnt;
    }

    int mirror_failure(
        [[maybe_unused]] void * user_cb_data,
        [[maybe_unused]] const char * msg,
        [[maybe_unused]] const char * url,
        [[maybe_unused]] const char * metadata) override {
        ++handle_mirror_failure_cnt;
        return 0;
    }

    void * last_user_data = nullptr;

    int start_cnt = 0;
    std::string start_what;

    int end_cnt = 0;
    std::string end_error_message;
    std::vector<std::string> end_error_messages;

    int progress_cnt = 0;
    int fastest_mirror_cnt = 0;
    int handle_mirror_failure_cnt = 0;
};

class RepoCallbacks : public libdnf5::repo::RepoCallbacks {
public:
    bool repokey_import([[maybe_unused]] const libdnf5::rpm::KeyInfo & key_info) override {
        ++repokey_import_cnt;
        return accept_key_import;
    }

    void repokey_imported([[maybe_unused]] const libdnf5::rpm::KeyInfo & key_info) override { ++repokey_imported_cnt; }

    bool accept_key_import{true};
    int repokey_import_cnt = 0;
    int repokey_imported_cnt = 0;
};

}  // namespace

void RepoTest::test_load_system_repo() {
    // TODO(lukash) there's no rpmdb in the installroot, create data for the test
    (*(repo_sack->get_system_repo()).*get(load{}))();
}

void RepoTest::test_load_repo() {
    std::string repoid("repomd-repo1");
    auto repo = add_repo_repomd(repoid, false);

    std::string user_data = "User data";
    repo->set_user_data(&user_data);

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    auto dl_callbacks_ptr = dl_callbacks.get();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();
    auto cbs = callbacks.get();
    repo->set_callbacks(std::move(callbacks));

    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    CPPUNIT_ASSERT_EQUAL(&user_data, static_cast<std::string *>(dl_callbacks_ptr->last_user_data));

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->start_cnt);
    CPPUNIT_ASSERT_EQUAL(repoid, dl_callbacks_ptr->start_what);

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->end_cnt);
    CPPUNIT_ASSERT_EQUAL(std::string(""), dl_callbacks_ptr->end_error_message);

    CPPUNIT_ASSERT_GREATEREQUAL(1, dl_callbacks_ptr->progress_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->fastest_mirror_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->handle_mirror_failure_cnt);
    CPPUNIT_ASSERT_EQUAL(0, cbs->repokey_import_cnt);
}

void RepoTest::test_load_repo_nonexistent() {
    std::string repoid("nonexistent");
    auto repo = add_repo(repoid, "/path/thats/not/here", false);
    repo->get_config().get_skip_if_unavailable_option().set(false);

    CPPUNIT_ASSERT_THROW(repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE), libdnf5::repo::RepoDownloadError);
}

void RepoTest::test_load_repos_twice_fails() {
    // Call this once...
    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    // calling this again should fail
    CPPUNIT_ASSERT_THROW(repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE), libdnf5::UserAssertionError);
}

void RepoTest::test_load_repos_invalid_type() {
    CPPUNIT_ASSERT_THROW(repo_sack->load_repos(libdnf5::repo::Repo::Type::COMMANDLINE), libdnf5::UserAssertionError);
}

void RepoTest::test_load_repos_load_available() {
    std::string repoid("repomd-repo1");
    auto repo = add_repo_repomd(repoid, false);

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    auto dl_callbacks_ptr = dl_callbacks.get();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();
    auto cbs = callbacks.get();
    repo->set_callbacks(std::move(callbacks));

    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->start_cnt);
    CPPUNIT_ASSERT_EQUAL(repoid, dl_callbacks_ptr->start_what);

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->end_cnt);
    CPPUNIT_ASSERT_EQUAL(std::string(""), dl_callbacks_ptr->end_error_message);

    CPPUNIT_ASSERT_GREATEREQUAL(1, dl_callbacks_ptr->progress_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->fastest_mirror_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->handle_mirror_failure_cnt);
    CPPUNIT_ASSERT_EQUAL(0, cbs->repokey_import_cnt);
}

void RepoTest::test_load_repos_load_available_system() {
    std::string repoid("repomd-repo1");
    auto repo = add_repo_repomd(repoid, false);

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    auto dl_callbacks_ptr = dl_callbacks.get();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();

    repo_sack->load_repos();

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->start_cnt);
    CPPUNIT_ASSERT_EQUAL(repoid, dl_callbacks_ptr->start_what);

    CPPUNIT_ASSERT_EQUAL(1, dl_callbacks_ptr->end_cnt);
    CPPUNIT_ASSERT_EQUAL(std::string(""), dl_callbacks_ptr->end_error_message);

    CPPUNIT_ASSERT_GREATEREQUAL(2, dl_callbacks_ptr->progress_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->fastest_mirror_cnt);
    CPPUNIT_ASSERT_EQUAL(0, dl_callbacks_ptr->handle_mirror_failure_cnt);
}

void RepoTest::test_load_repo_gpgcheck_no_keyring_error() {
    std::string repoid("repomd-repo1-gpg");
    std::filesystem::path repo_path = PROJECT_SOURCE_DIR "/test/data/repos-repomd";
    repo_path /= repoid;
    auto repo = repo_sack->create_repo(repoid);
    repo->get_config().get_baseurl_option().set("file://" + repo_path.string());
    repo->get_config().get_repo_gpgcheck_option().set(true);
    repo->get_config().get_gpgkey_option().set(
        std::vector<std::string>{"file://" + std::string(PROJECT_SOURCE_DIR) + "/test/data/keys/repo-gpg-key.pub"});

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    auto dl_callbacks_ptr = dl_callbacks.get();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();
    auto cbs = callbacks.get();
    repo->set_callbacks(std::move(callbacks));

    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    // The key should have been imported
    CPPUNIT_ASSERT_EQUAL(1, cbs->repokey_import_cnt);

    // No "Signing key not found" error should be shown in download callbacks
    for (const auto & msg : dl_callbacks_ptr->end_error_messages) {
        CPPUNIT_ASSERT_MESSAGE(
            "Download callback should not report 'Signing key not found' error: " + msg,
            msg.find("Signing key not found") == std::string::npos);
    }
}

void RepoTest::test_load_repo_gpgcheck_refused_key_shows_error() {
    std::string repoid("repomd-repo1-gpg");
    std::filesystem::path repo_path = PROJECT_SOURCE_DIR "/test/data/repos-repomd";
    repo_path /= repoid;
    auto repo = repo_sack->create_repo(repoid);
    repo->get_config().get_baseurl_option().set("file://" + repo_path.string());
    repo->get_config().get_repo_gpgcheck_option().set(true);
    repo->get_config().get_gpgkey_option().set(
        std::vector<std::string>{"file://" + std::string(PROJECT_SOURCE_DIR) + "/test/data/keys/repo-gpg-key.pub"});
    repo->get_config().get_skip_if_unavailable_option().set(true);

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    auto dl_callbacks_ptr = dl_callbacks.get();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();
    auto cbs = callbacks.get();
    cbs->accept_key_import = false;
    repo->set_callbacks(std::move(callbacks));

    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    // Key import was offered but refused
    CPPUNIT_ASSERT_EQUAL(1, cbs->repokey_import_cnt);

    // "Signing key not found" error should be shown exactly once (second pass only)
    int signing_key_error_cnt = 0;
    for (const auto & msg : dl_callbacks_ptr->end_error_messages) {
        if (msg.find("Signing key not found") != std::string::npos) {
            ++signing_key_error_cnt;
        }
    }
    CPPUNIT_ASSERT_EQUAL_MESSAGE(
        "Download callback should report 'Signing key not found' error exactly once (second pass only)",
        1,
        signing_key_error_cnt);
}

void RepoTest::test_load_auto_import_local_keys_outside_dir() {
    // The positive case, a key inside a trusted directory imported without
    // asking, cannot be exercised here: the directories are set at build time
    // and the test must not write to them. is_key_auto_importable() is covered
    // with temporary directories in ConfTest and the end-to-end behaviour in
    // the auto-import-local-keys.feature integration tests. This test checks
    // that the location rule reaches the repository key import: a local key
    // outside the directories still goes through the confirmation callback.
    std::string repoid("repomd-repo1-gpg");
    std::filesystem::path repo_path = PROJECT_SOURCE_DIR "/test/data/repos-repomd";
    repo_path /= repoid;
    auto repo = repo_sack->create_repo(repoid);
    repo->get_config().get_baseurl_option().set("file://" + repo_path.string());
    repo->get_config().get_repo_gpgcheck_option().set(true);
    repo->get_config().get_auto_import_local_keys_option().set(true);
    repo->get_config().get_gpgkey_option().set(
        std::vector<std::string>{"file://" + std::string(PROJECT_SOURCE_DIR) + "/test/data/keys/repo-gpg-key.pub"});
    repo->get_config().get_skip_if_unavailable_option().set(true);

    auto dl_callbacks = std::make_unique<DownloadCallbacks>();
    base.set_download_callbacks(std::move(dl_callbacks));

    auto callbacks = std::make_unique<RepoCallbacks>();
    auto cbs = callbacks.get();
    cbs->accept_key_import = false;
    repo->set_callbacks(std::move(callbacks));

    repo_sack->load_repos(libdnf5::repo::Repo::Type::AVAILABLE);

    // The callback was consulted and declined, so nothing was imported.
    CPPUNIT_ASSERT_EQUAL(1, cbs->repokey_import_cnt);
    CPPUNIT_ASSERT_EQUAL(0, cbs->repokey_imported_cnt);
}

void RepoTest::test_lock_cache() {
    auto repo = add_repo_repomd("repomd-repo1", false);

    CPPUNIT_ASSERT(repo->get_cache_lock() == nullptr);

    CPPUNIT_ASSERT(repo->lock_cache());
    auto lock = repo->get_cache_lock();
    CPPUNIT_ASSERT(lock != nullptr);
    CPPUNIT_ASSERT(lock->holds_lock());
    CPPUNIT_ASSERT(lock->held_lock_access() == libdnf5::utils::LockAccess::WRITE);

    // The lock file is next to the cachedir, not inside it
    auto cachedir = std::filesystem::path(repo->get_cachedir());
    CPPUNIT_ASSERT_EQUAL(cachedir.parent_path().string(), lock->get_path().parent_path().string());
    CPPUNIT_ASSERT(lock->get_path() != cachedir);
    CPPUNIT_ASSERT(std::filesystem::exists(lock->get_path()));

    // A WRITE lock can be downgraded
    CPPUNIT_ASSERT(repo->lock_cache(libdnf5::utils::LockAccess::READ, libdnf5::utils::LockBlocking::BLOCKING));
    CPPUNIT_ASSERT(lock->held_lock_access() == libdnf5::utils::LockAccess::READ);

    repo->unlock_cache();
    CPPUNIT_ASSERT(!lock->holds_lock());
    // The lock file stays so concurrent users keep locking the same inode
    CPPUNIT_ASSERT(std::filesystem::exists(lock->get_path()));

    // Unlocking is idempotent
    repo->unlock_cache();
}

void RepoTest::test_lock_cache_held_by_other_process() {
    auto repo = add_repo_repomd("repomd-repo1", false);

    CPPUNIT_ASSERT(repo->lock_cache(libdnf5::utils::LockAccess::WRITE));
    const auto lock_path = repo->get_cache_lock()->get_path();

    // POSIX locks do not conflict inside one process, so we try from a child
    auto try_lock_in_child = [&lock_path](libdnf5::utils::LockAccess access) {
        auto pid = fork();
        if (pid == 0) {
            int rc = 2;
            try {
                libdnf5::utils::Locker locker{lock_path, true};
                rc = locker.lock(access, libdnf5::utils::LockBlocking::NON_BLOCKING) ? 0 : 1;
            } catch (...) {
            }
            _exit(rc);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    };

    // Held for writing, so no other process gets a lock
    CPPUNIT_ASSERT_EQUAL(1, try_lock_in_child(libdnf5::utils::LockAccess::WRITE));
    CPPUNIT_ASSERT_EQUAL(1, try_lock_in_child(libdnf5::utils::LockAccess::READ));

    // Held for reading, so other processes can read but not write
    CPPUNIT_ASSERT(repo->lock_cache(libdnf5::utils::LockAccess::READ));
    CPPUNIT_ASSERT_EQUAL(0, try_lock_in_child(libdnf5::utils::LockAccess::READ));
    CPPUNIT_ASSERT_EQUAL(1, try_lock_in_child(libdnf5::utils::LockAccess::WRITE));

    repo->unlock_cache();
    CPPUNIT_ASSERT_EQUAL(0, try_lock_in_child(libdnf5::utils::LockAccess::WRITE));
}
