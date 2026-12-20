# Copyright Contributors to the DNF5 project.
# Copyright Contributors to the libdnf project.
# SPDX-License-Identifier: GPL-2.0-or-later
#
# This file is part of libdnf: https://github.com/rpm-software-management/libdnf/
#
# Libdnf is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 2 of the License, or
# (at your option) any later version.
#
# Libdnf is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with libdnf.  If not, see <https://www.gnu.org/licenses/>.

from pathlib import Path
import shutil
import tempfile
import unittest

import libdnf5.base

import base_test_case


class TestRepo(base_test_case.BaseTestCase):
    class DownloadCallbacks(libdnf5.repo.DownloadCallbacks):

        def __init__(self):
            super().__init__()
            self.last_user_data = None
            self.start_cnt = 0
            self.end_cnt = 0
            self.end_error_message = None
            self.fastest_mirror_cnt = 0
            self.handle_mirror_failure_cnt = 0

        def add_new_download(self, user_data, description, total_to_download):
            self.start_cnt += 1
            self.last_user_data = user_data
            return 0

        def end(self, user_cb_data, status, error_message):
            self.end_cnt += 1
            self.end_error_message = error_message
            return 0

        def fastest_mirror(self, user_cb_data, stage, ptr):
            self.fastest_mirror_cnt += 1

        def handle_mirror_failure(self, user_cb_data, msg, url, metadata):
            self.handle_mirror_failure_cnt += 1
            return 0

    class RepoCallbacks(libdnf5.repo.RepoCallbacks):
        repokey_import_cnt = 0

        def repokey_import(self, id, user_id, fingerprint, url, timestamp):
            self.repokey_import_cnt += 1
            return True

    def test_load_repo(self):
        repoid = "repomd-repo1"
        repo = self.add_repo_repomd(repoid, load=False)

        USER_DATA = 25
        repo.set_user_data(USER_DATA)
        self.assertEqual(repo.get_user_data(), USER_DATA)

        dl_cbs = self.DownloadCallbacks()
        self.base.set_download_callbacks(
            libdnf5.repo.DownloadCallbacksUniquePtr(dl_cbs))

        cbs = self.RepoCallbacks()
        # TODO(lukash) try to wrap the creation of the unique_ptr so that cbs
        # can be passed directly to repo.set_callbacks
        repo.set_callbacks(libdnf5.repo.RepoCallbacksUniquePtr(cbs))

        self.repo_sack.load_repos(libdnf5.repo.Repo.Type_AVAILABLE)

        self.assertEqual(dl_cbs.last_user_data, USER_DATA)

        self.assertEqual(dl_cbs.start_cnt, 1)
        self.assertEqual(dl_cbs.end_cnt, 1)
        self.assertEqual(dl_cbs.end_error_message, None)

        self.assertEqual(dl_cbs.fastest_mirror_cnt, 0)
        self.assertEqual(dl_cbs.handle_mirror_failure_cnt, 0)
        self.assertEqual(cbs.repokey_import_cnt, 0)

    def test_load_repo_overload(self):
        repoid = "repomd-repo1"
        repo = self.add_repo_repomd(repoid, load=False)

        dl_cbs = self.DownloadCallbacks()
        self.base.set_download_callbacks(
            libdnf5.repo.DownloadCallbacksUniquePtr(dl_cbs))

        cbs = self.RepoCallbacks()
        repo.set_callbacks(libdnf5.repo.RepoCallbacksUniquePtr(cbs))

        self.repo_sack.load_repos()

        self.assertEqual(dl_cbs.end_cnt, 1)
        self.assertEqual(dl_cbs.end_error_message, None)

        self.assertEqual(dl_cbs.fastest_mirror_cnt, 0)
        self.assertEqual(dl_cbs.handle_mirror_failure_cnt, 0)
        self.assertEqual(cbs.repokey_import_cnt, 0)

    def test_iterate_config_options(self):
        repoid = "repomd-repo1"
        repo = self.add_repo_repomd(repoid, load=False)
        config = repo.get_config()

        config.proxy = 'abcd'

        proxy_option = None
        for option in config.opt_binds():
            if option.first == 'proxy':
                proxy_option = (option.first, option.second.get_value_string())

        self.assertEqual(proxy_option, ('proxy', 'abcd'))


class TestRepositoryCache(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.system_cache = self.root / "system"
        self.user_cache = self.root / "user"
        fixture = Path(base_test_case.PROJECT_SOURCE_DIR) / "test/data/repos-repomd/repomd-repo1"
        self.repository = shutil.copytree(fixture, self.root / "repo")

    def load_repo(self, cache, optional_metadata):
        base = libdnf5.base.Base()
        config = base.get_config()
        config.installroot = str(self.root / "installroot")
        config.cachedir = str(cache)
        config.system_cachedir = str(self.system_cache)
        config.logdir = str(self.root / "logs")
        config.plugins = False
        config.optional_metadata_types = optional_metadata
        base.get_vars().get().set("arch", "x86_64")
        base.setup()

        repo_sack = base.get_repo_sack()
        repo = repo_sack.create_repo("test-repo")
        repo.get_config().baseurl = self.repository.as_uri()
        repo.get_config().skip_if_unavailable = False
        repo_sack.load_repos(libdnf5.repo.Repo.Type_AVAILABLE)
        return sorted(pkg.get_nevra() for pkg in libdnf5.rpm.PackageQuery(base))

    def test_preserve_filelists_when_importing_unchanged_system_cache(self):
        packages = self.load_repo(self.system_cache, [])
        self.assertTrue(packages)
        self.assertEqual(self.load_repo(self.user_cache, ["filelists"]), packages)
        (filelists,) = self.user_cache.glob("test-repo-*/solv/test-repo-filelists.solvx")
        primary = filelists.with_name("test-repo.solv")
        primary_inode = primary.stat().st_ino

        # The system cache has primary data but no file list. Importing it
        # should replace the primary file without disturbing the file list.
        self.assertEqual(self.load_repo(self.user_cache, ["other"]), packages)
        self.assertTrue(filelists.with_name("test-repo-other.solvx").is_file())
        self.assertTrue(filelists.is_file(), "Importing an unchanged repository evicted the parsed file list")
        self.assertNotEqual(primary.stat().st_ino, primary_inode)

    def test_discard_filelists_when_importing_changed_system_cache(self):
        packages = self.load_repo(self.user_cache, ["filelists"])
        self.assertTrue(packages)
        (filelists,) = self.user_cache.glob("test-repo-*/solv/test-repo-filelists.solvx")

        # Change only the repository revision, leaving the package data intact.
        repomd = self.repository / "repodata/repomd.xml"
        old_index = repomd.read_bytes()
        new_index = old_index.replace(b"<revision>1550000000</revision>", b"<revision>1550000001</revision>")
        self.assertNotEqual(old_index, new_index)
        repomd.write_bytes(new_index)
        self.assertEqual(self.load_repo(self.system_cache, []), packages)

        self.assertEqual(self.load_repo(self.user_cache, ["other"]), packages)
        self.assertTrue(filelists.with_name("test-repo-other.solvx").is_file())
        self.assertFalse(filelists.exists(), "Importing a changed repository kept the old parsed file list")
