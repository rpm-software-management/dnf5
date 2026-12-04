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

.. _needs_restarting_plugin_ref-label:

########################
needs-restarting Command
########################

Synopsis
========

``dnf5 needs-restarting [-p | --processes [-e | --exclude-services]] [-s | --services] [-r | --reboothint] [--boottimesource=<source>] [--json]``


Description
===========

The ``needs-restarting`` command determines whether the system should be rebooted to fully apply changes from package installations and upgrades. Without any options, ``dnf5 needs-restarting`` will report whether any important packages were installed or upgraded since boot. This set of important packages includes the kernel, systemd, each package listed here: https://access.redhat.com/solutions/27943, any package marked with a ``reboot_suggested`` advisory, and any package configured in the ``suggest-reboot.d`` directories described below.

The ``needs-restarting`` command will exit with code 1 if a reboot is recommended, or, when invoked with ``--services``, if any systemd service needs restarting. If no action is recommended, ``needs-restarting`` will exit with code 0.

When a reboot is recommended and the command is run as root, a file will be created at ``/run/reboot-required`` containing a list of packages that triggered the reboot requirement. This file is created only when a reboot is needed and is compatible with the format used by PackageKit.


Options
=======

``-p, --processes``
    | List processes that need restarting. If the package that provides the executable running, or any of its dependencies, have been updated since the process started, then restarting the process will be recommended.

``-e, --exclude-services``
    | Used with the ``-p, --processes`` option and will filter out any processes that are handled by systemd services.

``-s, --services``
    | List systemd services that need restarting. If the package that provides the service, or any of its dependencies, have been updated since the service started, then restarting the service will be recommended. Note that this approach is quite aggressive to recommend a restart when one may not be strictly necessary. Services defined by core packages whose update requires a reboot (the same set the reboot hint checks) are not recommended for restart; they are listed on standard error with a warning instead.

``-r, --reboothint``
    | Has no effect, kept for compatibility with DNF 4. "dnf4 needs-restarting -r" provides the same functionality as "dnf5 needs-restarting".

``--boottimesource=<source>``
    | Select the boot timestamp used for the system reboot hint. The default, ``auto``, uses systemd when available, then falls back to the later of the PID 1 and kernel timestamps.
    | Use ``systemd`` for the service manager's ``UnitsLoadStartTimestamp``, ``pid1`` for the modification time of ``/proc/1``, or ``kernel`` for the ``btime`` field in ``/proc/stat``. An unavailable explicit source raises an error. This option conflicts with ``--services`` and ``--processes``.

``--json``
    | Request JSON output format for machine-readable results.

Configuration
=============

The set of packages whose installation or upgrade suggests a reboot is provided by ``libdnf5`` and is shared with every consumer of that information, not just this command. It contains a built-in list covering the kernel, ``systemd`` and other core packages, extended by any names found in ``*.conf`` drop-in files in the following directories:

``/etc/dnf/suggest-reboot.d/``
    | Local administrator configuration.

``/usr/share/dnf5/suggest-reboot.d/``
    | Additions shipped by packages.

Drop-in files can only add to the built-in list, never remove from it. Files with different names are merged. A file in the local directory overrides a file with the same name in the packaged additions directory, so an administrator can replace a package-supplied file by creating one with the same name.

Only files with the ``.conf`` extension are read. Each file contains one package name per line. Leading and trailing whitespace is ignored, and empty lines and lines beginning with ``#`` are treated as comments. Package names that are not installed are ignored, so a single file may list packages that are not present on the system.

For example, to also suggest a reboot after the NVIDIA driver is updated, create ``/etc/dnf/suggest-reboot.d/nvidia.conf`` containing::

    # Reboot after the out-of-tree driver is rebuilt
    nvidia-driver
    kmod-nvidia-open-dkms

The configured packages are honoured both by the default reboot hint and by ``--services``, where services provided by such packages are reported as requiring a reboot rather than a restart.

.. note::
    The DNF 4 ``needs-restarting`` plugin read this configuration from ``/etc/dnf/plugins/needs-restarting.d/``. That location is not used by DNF 5; move any existing files to ``/etc/dnf/suggest-reboot.d/``.

Reboot Required File
====================

When a reboot is required and the command is run as root, the ``needs-restarting`` command will create or update the ``/run/reboot-required`` file. This file contains a human-readable message with the list of packages that triggered the reboot requirement.

The ``/run/reboot-required`` file is automatically removed by the system on reboot and serves as a persistent indicator that a reboot is pending. This file is compatible with monitoring tools and other system utilities that check for pending reboot conditions.

Example content of ``/run/reboot-required``::

    Core libraries or services have been updated since boot-up:
    - kernel
    - glibc

JSON Output
===========

* ``dnf5 needs-restarting --json``

The command returns a JSON array containing a single object with the reboot hint information. The object contains the following fields:

    - ``type`` (string) - Type of output, always "reboot".
    - ``reboot_required`` (boolean) - Whether a reboot is required.
    - ``packages`` (array of strings) - List of packages that were updated since boot-up.
    - ``documentation`` (string) - Link to documentation explaining the reboot requirement.

* ``dnf5 needs-restarting --services --json``

The command returns a JSON array of objects, each describing a systemd service that needs restarting. Each object contains the following fields:

    - ``type`` (string) - Type of output, always "unit".
    - ``unit`` (string) - Name of the systemd service.

* ``dnf5 needs-restarting --processes --json``

The command returns a JSON array of objects, each describing a running process that needs restarting. Each object contains the following fields:

    - ``type`` (string) - Type of output, always "process".
    - ``pid`` (integer) - Process ID.
    - ``cmdline`` (array of strings) - Command line of the process.
    - ``package`` (string) - Package providing the executable.

The ``--json`` option can be combined with ``--exclude-services`` when using ``--processes`` to filter out processes managed by systemd services (e.g. ``dnf5 needs-restarting --processes --exclude-services --json``).

For empty results for services or processes, the commands return ``[]``. For reboot hints, even if no reboot is recommended, the command returns a JSON array containing a single object with ``reboot_required`` set to false, an empty array of ``packages``, and the ``documentation`` link.
