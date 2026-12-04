..
    Copyright Contributors to the DNF5 project.
    Copyright Contributors to the libdnf project.
    SPDX-License-Identifier: GPL-2.0-or-later

    This file is part of libdnf: https://github.com/rpm-software-management/libdnf/

    Libdnf is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    Libdnf is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with libdnf.  If not, see <https://www.gnu.org/licenses/>.

.. _reposync_plugin_ref-label:

##################
 Reposync Command
##################

Synopsis
========

``dnf5 [GLOBAL OPTIONS] reposync [OPTIONS]``


Description
===========

The ``reposync`` command creates local copies of remote repositories. It avoids re-downloading packages that are already present in the local directory.

By default, ``reposync`` synchronizes all enabled repositories. However, you can customize the set of repositories to be synchronized using standard DNF5 options such as ``--repo``, ``--enable-repo``, or ``--disable-repo``.

If synchronizing a repository fails, ``reposync`` reports the error and continues with the remaining repositories. It exits with code ``1`` if any repository failed.


Options
=======

``--arch=<architecture>, -a <architecture>``
    Download only packages for the specified architecture. This option can be specified multiple times. The default behavior is to download packages for all architectures.

``--delete``
    Remove local packages that are no longer present in the remote repository.

``--destdir=<path>``
    Specifies the root path where downloaded repositories are stored, relative
    to the current working directory. Defaults to the current working
    directory. Each downloaded repository will have a subdirectory named after
    its ID within this path.

``--download-metadata``
    Download all repository metadata. The downloaded copy is instantly usable
    as a repository without the need to run ``createrepo_c``. When used with
    ``--newest-only`` or ``--latest-limit``, only the latest package versions are downloaded. However,
    the metadata will still reference also older packages. To avoid issues caused
    by missing RPM files, consider updating the metadata using ``createrepo_c --update``.
    Otherwise, DNF will encounter errors when attempting to install older packages.

``--gpgcheck, -g``
    Remove packages that fail OpenPGP signature verification after downloading. The
    command exits with a code of ``1`` if at least one package is removed.

    Note: For repositories configured with ``gpgcheck=0``, OpenPGP signatures are not
    checked, even when this option is used.

``--latest-limit=<N>``
    Download only the ``N`` latest versions of each package from each repository.
    Versions are counted separately for each package name and architecture, so
    for example source packages are limited independently of binary ones. ``N``
    must be a positive integer. ``--latest-limit=1`` is equivalent to ``--newest-only``;
    the two options cannot be used together.

    Combined with ``--delete``, local packages that are no longer among the ``N``
    latest versions are removed, which keeps a rolling window of versions for
    rollback. The limit is applied before ``--min-buildtime``, so fewer than ``N``
    versions are downloaded when some of them are older than the given date.

``--metadata-path=<path>``
    Specifies the root path where downloaded metadata files are stored. If not
    specified, it defaults to the value of ``--destdir``.

``--min-buildtime <YYYY-MM-DD>``
    Download only packages with buildtime newer or equal to ``YYYY-MM-DD 00:00:00 UTC``.
    Note that this option may result in partially synchronized repositories and the missing packages can cause dependency issues.

``--newest-only, -n``
    Download only the latest package versions from each repository.

``--norepopath``
    Prevents the repository id from being added to the download path. This
    option can only be used when syncing a single repository. (The default
    behavior adds the repository id to the path.)

``--remote-time``
    Attempts to set the timestamps of local downloaded files to match those on
    the remote side.

``--safe-write-path=<path>``
    Defines the filesystem path prefix where reposync is allowed to write
    files. If not specified, it defaults to the repository's download path.
    This option is useful for repositories that use relative locations of
    packages leading outside of the repository directory (e.g.,
    ``../packages_store/foo.rpm``).

    Caution: Any file under the ``safe-write-path`` can be overwritten. This option
    can only be used when syncing a single repository.

``--srpm``
    Downloads source packages. Equivalent to using ``--arch=src``.

``--urls, -u``
    Prints the URLs of the files that would be downloaded without actually
    downloading them.



Examples
========

``dnf reposync --repoid=the_repo``
    Synchronize all packages from the repository with id ``the_repo``. The
    synchronized copy is saved in ``the_repo`` subdirectory of the current
    working directory.

``dnf reposync --destdir=/my/repos/path --repoid=the_repo``
    Synchronize all packages from the repository with id ``the_repo``. In this
    case files are saved in ``/my/repos/path/the_repo`` directory.

``dnf reposync --repoid=the_repo --latest-limit=3 --delete``
    Synchronize the three latest versions of each package from ``the_repo``
    and remove older local copies of the packages.

``dnf reposync --repoid=the_repo --download-metadata``
    Synchronize all packages and metadata from ``the_repo`` repository.

    Repository synchronized with ``--download-metadata`` option can be directly
    used with DNF for example by using ``--repofrompath`` option:

    ``dnf --repofrompath=syncedrepo,the_repo --repoid=syncedrepo list --available``
