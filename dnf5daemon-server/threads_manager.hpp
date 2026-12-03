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

#ifndef DNF5DAEMON_SERVER_THREADS_MANAGER_HPP
#define DNF5DAEMON_SERVER_THREADS_MANAGER_HPP

#include "dbus.hpp"
#include "utils.hpp"

#include <fmt/format.h>
#include <locale.h>
#include <sdbus-c++/sdbus-c++.h>

#include <atomic>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

class ThreadsManager {
public:
    ThreadsManager();
    virtual ~ThreadsManager();
    void register_thread(std::thread && thread);
    void mark_thread_finished(std::thread::id thread_id);
    void current_thread_finished() { mark_thread_finished(std::this_thread::get_id()); };
    void join_threads(const bool only_finished);
    void finish();

private:
    static std::string current_exception_message() {
        try {
            throw;
        } catch (const std::exception & ex) {
            return ex.what();
        } catch (...) {
            return "Unknown exception caught";
        }
    }

    template <class S>
    static bool sender_matches_session(S & service, sdbus::MethodCall & call) {
        if constexpr (requires { service.get_session(); }) {
            return call.getSender() == service.get_session().get_sender();
        } else {
            return true;
        }
    }

    static void send_authorization_error(sdbus::MethodCall & call) {
        auto reply = call.createErrorReply(sdbus::Error(
            dnfdaemon::ERROR, "Session method can only be called by the D-Bus sender that opened the session."));
        try {
            reply.send();
        } catch (...) {
            std::cerr << fmt::format(
                             "Error sending D-Bus authorization error reply to {}:{}() call: {}",
                             call.getInterfaceName(),
                             call.getMemberName(),
                             current_exception_message())
                      << std::endl;
        }
    }

public:
    template <class S, bool UseLibdnf5Mutex = true>
    void handle_method(
        S & service,
        sdbus::MethodReply (S::*method)(sdbus::MethodCall &),
        sdbus::MethodCall & call,
        std::optional<std::string> thread_locale = std::nullopt) {
        if (!sender_matches_session(service, call)) {
            send_authorization_error(call);
            return;
        }

        auto worker = std::thread(
            [this](
                S & service,
                sdbus::MethodReply (S::*method)(sdbus::MethodCall &),
                sdbus::MethodCall call,
                std::optional<std::string> thread_locale = std::nullopt) {
                locale_t new_locale{nullptr};
                locale_t orig_locale{nullptr};

                if (thread_locale) {
                    try {
                        orig_locale = set_thread_locale(thread_locale.value(), new_locale);
                    } catch (const std::exception &) {
                        // Cannot switch to the requested locale, continue with the current one
                        thread_locale = std::nullopt;
                    }
                }

                sdbus::MethodReply reply;
                try {
                    // Use template parameter to control libdnf5 mutex usage per method
                    // UseLibdnf5Mutex=true (default): Serialize D-Bus method calls that use libdnf5
                    // UseLibdnf5Mutex=false: Skip mutex for methods that don't need synchronization
                    std::optional<std::lock_guard<std::mutex>> libdnf5_lock;
                    if constexpr (UseLibdnf5Mutex) {
                        libdnf5_lock.emplace(service.get_session().get_libdnf5_mutex());
                    }
                    reply = (service.*method)(call);
                } catch (const sdbus::Error & ex) {
                    reply = call.createErrorReply(ex);
                } catch (...) {
                    reply = call.createErrorReply(sdbus::Error(dnfdaemon::ERROR, current_exception_message()));
                }
                bool success = false;
                std::string error_msg;
                try {
                    reply.send();
                    success = true;
                } catch (...) {
                    error_msg = current_exception_message();
                }
                if (!success) {
                    std::cerr << fmt::format(
                                     "Error sending D-Bus reply to {}:{}() call: {}",
                                     call.getInterfaceName(),
                                     call.getMemberName(),
                                     error_msg)
                              << std::endl;
                }

                if (thread_locale) {
                    uselocale(orig_locale);
                    freelocale(new_locale);
                }
                current_thread_finished();
            },
            std::ref(service),
            method,
            call,
            thread_locale);
        register_thread(std::move(worker));
    }

    template <class S, bool UseLibdnf5Mutex = true>
    void handle_method_fd(
        S & service,
        void (S::*method)(sdbus::MethodCall &, const std::string &),
        sdbus::MethodCall & call,
        std::optional<std::string> thread_locale = std::nullopt) {
        if (!sender_matches_session(service, call)) {
            send_authorization_error(call);
            return;
        }

        auto worker = std::thread(
            [this](
                S & service,
                void (S::*method)(sdbus::MethodCall &, const std::string &),
                sdbus::MethodCall call,
                std::optional<std::string> thread_locale = std::nullopt) {
                static std::atomic<unsigned int> counter{0};
                locale_t new_locale{nullptr};
                locale_t orig_locale{nullptr};

                if (thread_locale) {
                    try {
                        orig_locale = set_thread_locale(thread_locale.value(), new_locale);
                    } catch (const std::exception &) {
                        // Cannot switch to the requested locale, continue with the current one
                        thread_locale = std::nullopt;
                    }
                }

                sdbus::MethodReply reply = call.createReply();
                // generate unique transfer id based on client bus name and counter
                const std::string transfer_id = fmt::format("{}-{}", call.getSender(), ++counter);
                reply << transfer_id;

                std::string error_msg;
                try {
                    reply.send();
                } catch (...) {
                    error_msg = current_exception_message();
                }

                if (error_msg.empty()) {
                    try {
                        // Use template parameter to control libdnf5 mutex usage per method
                        // UseLibdnf5Mutex=true (default): Serialize D-Bus method calls that use libdnf5
                        // UseLibdnf5Mutex=false: Skip mutex for methods that don't need synchronization
                        std::optional<std::lock_guard<std::mutex>> libdnf5_lock;
                        if constexpr (UseLibdnf5Mutex) {
                            libdnf5_lock.emplace(service.get_session().get_libdnf5_mutex());
                        }
                        (service.*method)(call, transfer_id);
                    } catch (...) {
                        // TODO(mblaha): log the error
                    }
                } else {
                    std::cerr << fmt::format(
                                     "Error sending D-Bus reply to {}:{}() call: {}",
                                     call.getInterfaceName(),
                                     call.getMemberName(),
                                     error_msg)
                              << std::endl;
                }

                if (thread_locale) {
                    uselocale(orig_locale);
                    freelocale(new_locale);
                }

                current_thread_finished();
            },
            std::ref(service),
            method,
            call,
            thread_locale);
        register_thread(std::move(worker));
    }

    template <class S>
    void handle_signal(S & service, void (S::*method)(sdbus::Signal &), sdbus::Signal & signal) {
        auto worker = std::thread(
            [this](S & service, void (S::*method)(sdbus::Signal &), sdbus::Signal signal) {
                bool success = false;
                std::string error_msg;
                try {
                    (service.*method)(signal);
                    success = true;
                } catch (...) {
                    error_msg = current_exception_message();
                }
                if (!success) {
                    std::cerr << fmt::format(
                                     "Error handling signal {}:{}: {}",
                                     signal.getInterfaceName(),
                                     signal.getMemberName(),
                                     error_msg)
                              << std::endl;
                }
                current_thread_finished();
            },
            std::ref(service),
            method,
            signal);
        register_thread(std::move(worker));
    }

private:
    std::mutex running_threads_mutex;
    std::condition_variable collector_cv;
    // flag whether to break the finished threads collector infinite loop
    std::atomic<bool> finish_collector{false};
    // thread that joins finished worker threads
    std::thread running_threads_collector;
    // vector of started worker threads
    std::vector<std::thread> running_threads{};
    // vector of finished threads id
    std::vector<std::thread::id> finished_threads{};
    static locale_t set_thread_locale(const std::string & thread_locale, locale_t & new_locale);
};

#endif
