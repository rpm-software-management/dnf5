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

#include "environment.hpp"

#include "environment_info.hpp"
#include "environment_install.hpp"
#include "environment_list.hpp"
#include "environment_remove.hpp"
#include "environment_upgrade.hpp"

#include <libdnf5/utils/bgettext/bgettext-lib.h>

namespace dnf5 {

void EnvironmentCommand::set_parent_command() {
    auto * arg_parser_parent_cmd = get_session().get_argument_parser().get_root_command();
    auto * arg_parser_this_cmd = get_argument_parser_command();
    arg_parser_parent_cmd->register_command(arg_parser_this_cmd);
    arg_parser_parent_cmd->get_group("subcommands").register_argument(arg_parser_this_cmd);
}

void EnvironmentCommand::set_argument_parser() {
    get_argument_parser_command()->set_description(_("Manage comps environments"));
}

void EnvironmentCommand::register_subcommands() {
    // query commands
    auto * query_commands_environment = get_context().get_argument_parser().add_new_group("environment_query_commands");
    query_commands_environment->set_header(_("Query Commands:"));
    get_argument_parser_command()->register_group(query_commands_environment);
    register_subcommand(std::make_unique<EnvironmentListCommand>(get_context()), query_commands_environment);
    register_subcommand(std::make_unique<EnvironmentInfoCommand>(get_context()), query_commands_environment);
    // software management commands
    auto * swm_commands_environment =
        get_context().get_argument_parser().add_new_group("environment_software_management_commands");
    swm_commands_environment->set_header(_("Software Management Commands:"));
    get_argument_parser_command()->register_group(swm_commands_environment);
    register_subcommand(std::make_unique<EnvironmentInstallCommand>(get_context()), swm_commands_environment);
    register_subcommand(std::make_unique<EnvironmentRemoveCommand>(get_context()), swm_commands_environment);
    register_subcommand(std::make_unique<EnvironmentUpgradeCommand>(get_context()), swm_commands_environment);
}

void EnvironmentCommand::pre_configure() {
    throw_missing_command();
}

}  // namespace dnf5
