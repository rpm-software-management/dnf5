// Copyright Contributors to the DNF5 project.
// Copyright Contributors to the libdnf project.
// SPDX-License-Identifier: LGPL-2.1-or-later
//
// This file is part of libdnf: https://github.com/rpm-software-management/libdnf/
//
// Libdnf is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2.1 of the License, or
// (at your option) any later version.
//
// Libdnf is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with libdnf.  If not, see <https://www.gnu.org/licenses/>.


#ifndef LIBDNF5_CLI_OUTPUT_TRANSACTION_TABLE_HPP
#define LIBDNF5_CLI_OUTPUT_TRANSACTION_TABLE_HPP

#include "interfaces/transaction.hpp"

#include "libdnf5-cli/defs.h"

#include <libdnf5/common/impl_ptr.hpp>

#include <cstdio>
#include <iostream>

namespace libdnf5::cli::output {

class LIBDNF_CLI_API TransactionTable {
public:
    explicit TransactionTable(ITransaction & transaction);
    ~TransactionTable();

    TransactionTable(const TransactionTable &) = delete;
    TransactionTable & operator=(const TransactionTable &) = delete;

    TransactionTable(TransactionTable && src);
    TransactionTable & operator=(TransactionTable && src);

    void print_table();
    void print_summary() const;

    void set_colors_enabled(bool enable);
    void set_term_width(std::size_t width);
    void set_unlimited_width();
    bool set_width_from_env();
    void set_output_stream(std::FILE * fd);

private:
    class LIBDNF_CLI_LOCAL Impl;
    ImplPtr<Impl> p_impl;
};

LIBDNF_CLI_API void print_resolve_logs(const ITransaction & transaction, std::ostream & stream = std::cerr);

LIBDNF_CLI_API bool print_transaction_table(ITransaction & transaction);

/// Print the "Skipping N package(s) due to vendor change restriction" section.
/// @param vendor_pairs  Each entry is {installed_vendor, candidate_vendor} for
///                      one skipped package; the function groups by transition.
/// @param stream        Output stream; defaults to stdout.
LIBDNF_CLI_API void print_vendor_change_skipped(
    const std::vector<std::pair<std::string, std::string>> & vendor_pairs, std::FILE * stream = stdout);

}  // namespace libdnf5::cli::output

#endif  // LIBDNF5_CLI_OUTPUT_TRANSACTION_TABLE_HPP
