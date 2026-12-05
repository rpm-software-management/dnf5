// Copyright Contributors to the DNF5 project
// SPDX-License-Identifier: LGPL-2.1-or-later

#ifndef DNF5DAEMON_SERVER_JOURNAL_LOGGER_HPP
#define DNF5DAEMON_SERVER_JOURNAL_LOGGER_HPP

#include <libdnf5/logger/logger.hpp>

#include <mutex>

/// Logger that writes to the standard error output.
///
/// If stderr is connected to the systemd journal, each line of the message is prefixed with the "<N>" syslog
/// priority (see sd-daemon(3)), so that journald stores the real priority of the message. The timestamp and PID
/// are omitted, because the journal records them itself.
/// Otherwise the messages are written in the same format as libdnf5::StdCStreamLogger uses.
class JournalLogger : public libdnf5::StringLogger {
public:
    explicit JournalLogger();
    ~JournalLogger() override;

    using libdnf5::StringLogger::write;

    void write(
        const std::chrono::time_point<std::chrono::system_clock> & time,
        pid_t pid,
        Level level,
        const std::string & message) noexcept override;

    void write(const char * line) noexcept override;

private:
    const bool stderr_is_journal;
    std::mutex stream_mutex;
};

#endif
