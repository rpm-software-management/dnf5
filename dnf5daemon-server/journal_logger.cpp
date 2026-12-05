// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "journal_logger.hpp"

#include <sys/stat.h>
#include <unistd.h>

#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string_view>

namespace {

/// Returns true if stderr is connected to the systemd journal.
/// systemd sets JOURNAL_STREAM to "<device>:<inode>" of the journal stream it attached to stdout/stderr of
/// the service. Comparing it with the actual stderr detects the case when stderr was redirected elsewhere later.
bool is_stderr_connected_to_journal() noexcept {
    const char * const journal_stream = std::getenv("JOURNAL_STREAM");
    if (!journal_stream) {
        return false;
    }

    const char * const end = journal_stream + std::strlen(journal_stream);
    std::uintmax_t device{};
    std::uintmax_t inode{};
    auto result = std::from_chars(journal_stream, end, device);
    if (result.ec != std::errc() || result.ptr == end || *result.ptr != ':') {
        return false;
    }
    result = std::from_chars(result.ptr + 1, end, inode);
    if (result.ec != std::errc() || result.ptr != end) {
        return false;
    }

    struct stat st;
    if (fstat(STDERR_FILENO, &st) != 0) {
        return false;
    }
    return static_cast<std::uintmax_t>(st.st_dev) == device && static_cast<std::uintmax_t>(st.st_ino) == inode;
}

/// Converts the log level to the syslog priority.
char level_to_syslog_priority(libdnf5::Logger::Level level) noexcept {
    switch (level) {
        case libdnf5::Logger::Level::CRITICAL:
            return '2';
        case libdnf5::Logger::Level::ERROR:
            return '3';
        case libdnf5::Logger::Level::WARNING:
            return '4';
        case libdnf5::Logger::Level::NOTICE:
            return '5';
        case libdnf5::Logger::Level::INFO:
            return '6';
        case libdnf5::Logger::Level::DEBUG:
        case libdnf5::Logger::Level::TRACE:
            return '7';
    }
    return '6';
}

}  // namespace

JournalLogger::JournalLogger() : stderr_is_journal(is_stderr_connected_to_journal()) {}

JournalLogger::~JournalLogger() = default;

void JournalLogger::write(
    const std::chrono::time_point<std::chrono::system_clock> & time,
    pid_t pid,
    Level level,
    const std::string & message) noexcept {
    if (!stderr_is_journal) {
        StringLogger::write(time, pid, level, message);
        return;
    }

    try {
        const char prefix[]{'<', level_to_syslog_priority(level), '>'};

        // journald parses the prefix on each line separately
        std::string output;
        output.reserve(message.size() + sizeof(prefix) + 1);
        std::string_view rest{message};
        do {
            const auto line = rest.substr(0, rest.find('\n'));
            rest.remove_prefix(line.size() < rest.size() ? line.size() + 1 : rest.size());
            output.append(prefix, sizeof(prefix)).append(line).push_back('\n');
        } while (!rest.empty());

        write(output.c_str());
    } catch (...) {
    }
}

void JournalLogger::write(const char * line) noexcept {
    try {
        std::lock_guard<std::mutex> guard(stream_mutex);
        std::cerr << line << std::flush;
    } catch (...) {
    }
}
