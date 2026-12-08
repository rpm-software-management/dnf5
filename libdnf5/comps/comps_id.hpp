// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef LIBDNF5_COMPS_COMPS_ID_HPP
#define LIBDNF5_COMPS_COMPS_ID_HPP

#include <string>

namespace libdnf5::comps {

// Convert a group or environment ID to a safe file name - escapes path
// separators and appends the ".xml" suffix.
inline std::string id_to_xml_filename(const std::string & id) {
    static constexpr const char * HEX_DIGITS = "0123456789ABCDEF";

    std::string filename;
    filename.reserve(id.size() + 4);
    for (const char c : id) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte == '%' || byte == '/') {
            filename += '%';
            filename += HEX_DIGITS[byte >> 4];
            filename += HEX_DIGITS[byte & 0x0F];
        } else {
            filename += c;
        }
    }
    filename += ".xml";
    return filename;
}

}  // namespace libdnf5::comps

#endif
