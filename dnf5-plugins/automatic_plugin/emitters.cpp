// Copyright Contributors to the DNF5 project.
// Copyright (C) 2022 Red Hat, Inc.
// SPDX-License-Identifier: LGPL-2.0-or-later
//
// This file is part of libdnf: https://github.com/rpm-software-management/dnf5/
//
// Libdnf is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// Libdnf is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with libdnf.  If not, see <https://www.gnu.org/licenses/>.

#include "emitters.hpp"

#include "email_message.hpp"

#include <curl/curl.h>
#include <libdnf5/base/transaction_package.hpp>
#include <libdnf5/sdbus_compat.hpp>
#include <libdnf5/utils/bgettext/bgettext-lib.h>
#include <libdnf5/utils/format.hpp>
#include <sdbus-c++/sdbus-c++.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>

namespace dnf5 {

constexpr const char * MOTD_FILENAME = "/etc/motd.d/dnf5-automatic";
enum class AutomaticStage { CHECK, DOWNLOAD, APPLY };

int Emitter::upgrades_count() {
    int count = 0;
    for (const auto & pkg : transaction.get_transaction_packages()) {
        if (transaction_item_action_is_outbound(pkg.get_action())) {
            ++count;
        }
    }
    return count;
}

std::string Emitter::short_message() {
    std::string message;

    auto stage = AutomaticStage::CHECK;
    if (config_automatic.config_commands.apply_updates.get_value()) {
        stage = AutomaticStage::APPLY;
    } else if (config_automatic.config_commands.download_updates.get_value()) {
        stage = AutomaticStage::DOWNLOAD;
    }

    if (success) {
        if (transaction.empty()) {
            message = _("No new upgrades available.");
        } else {
            switch (stage) {
                case AutomaticStage::CHECK:
                    message = _("{} packages can be upgraded.");
                    break;
                case AutomaticStage::DOWNLOAD:
                    message = _("{} new upgrades have been downloaded.");
                    break;
                case AutomaticStage::APPLY:
                    message = _("{} new upgrades have been installed.");
                    break;
            }
            message = libdnf5::utils::sformat(message, upgrades_count());
        }
    } else {
        switch (stage) {
            case AutomaticStage::CHECK:
                message = _("Failed to check for upgrades.");
                break;
            case AutomaticStage::DOWNLOAD:
                message = _("Failed to download upgrades.");
                break;
            case AutomaticStage::APPLY:
                message = _("Failed to install upgrades.");
                break;
        }
    }
    return message;
}

void EmitterStdIO::notify() {
    std::cout << short_message() << std::endl;
    auto output = output_stream.str();
    if (!output.empty()) {
        std::cout << std::endl;
        std::cout << output;
    }
}

void EmitterMotd::notify() {
    std::ofstream motd_file_stream(MOTD_FILENAME);
    if (!motd_file_stream.is_open()) {
        return;
    }
    motd_file_stream << "dnf5-automatic: " << short_message() << std::endl;
    motd_file_stream.close();
}

std::string quote(std::string_view str) {
    std::ostringstream temp_stream;
    temp_stream << std::quoted(str);
    return temp_stream.str();
}

void EmitterCommand::notify() {
    std::string command_format = config_automatic.config_command.command_format.get_value();
    std::string command = libdnf5::utils::sformat(command_format, fmt::arg("body", quote(output_stream.str())));

    FILE * command_pipe = popen(command.c_str(), "w");
    if (command_pipe) {
        std::string stdin_format = config_automatic.config_command.stdin_format.get_value();
        fputs(libdnf5::utils::sformat(stdin_format, fmt::arg("body", output_stream.str())).c_str(), command_pipe);
        std::fflush(command_pipe);
        pclose(command_pipe);
    }
}

void EmitterCommandEmail::notify() {
    std::string command_format = config_automatic.config_command_email.command_format.get_value();
    std::string email_from = config_automatic.config_command_email.email_from.get_value();
    std::string email_to;
    for (const auto & email : config_automatic.config_command_email.email_to.get_value()) {
        if (!email_to.empty()) {
            email_to += " ";
        }
        email_to += quote(email);
    }
    std::string subject = libdnf5::utils::sformat(
        _("[{}] dnf5-automatic: {}"), config_automatic.config_emitters.system_name.get_value(), short_message());

    std::string command_string = libdnf5::utils::sformat(
        command_format,
        fmt::arg("body", quote(output_stream.str())),
        fmt::arg("subject", quote(subject)),
        fmt::arg("email_from", quote(email_from)),
        fmt::arg("email_to", email_to));

    const auto & stdin_format = config_automatic.config_command_email.stdin_format.get_value();
    const auto body = libdnf5::utils::sformat(stdin_format, fmt::arg("body", output_stream.str()));
    // Some mail commands use {body} in their arguments and never read stdin. A file
    // lets them exit early without a broken pipe interrupting the other emitters.
    std::unique_ptr<FILE, int (*)(FILE *)> input(std::tmpfile(), &std::fclose);
    if (!input || std::fwrite(body.data(), 1, body.size(), input.get()) != body.size() ||
        std::fseek(input.get(), 0, SEEK_SET) != 0) {
        throw EmailDeliveryError(std::strerror(errno));
    }
    const int input_fd = fileno(input.get());
    const auto child = fork();
    if (child == -1) {
        throw EmailDeliveryError(std::strerror(errno));
    }
    if (child == 0) {
        if (input_fd != STDIN_FILENO) {
            if (dup2(input_fd, STDIN_FILENO) == -1) {
                _exit(126);
            }
            close(input_fd);
        }
        execl("/bin/sh", "sh", "-c", command_string.c_str(), static_cast<char *>(nullptr));
        _exit(127);
    }
    int status;
    while (waitpid(child, &status, 0) == -1) {
        if (errno != EINTR) {
            throw EmailDeliveryError(std::strerror(errno));
        }
    }
    if (WIFSIGNALED(status)) {
        throw EmailDeliveryError(libdnf5::utils::sformat(_("Mail command terminated by signal {}"), WTERMSIG(status)));
    }
    if (WEXITSTATUS(status) != 0) {
        throw EmailDeliveryError(libdnf5::utils::sformat(_("Mail command exited with status {}"), WEXITSTATUS(status)));
    }
}

void EmitterEmail::notify() {
    EmailMessage message;
    std::string subject = libdnf5::utils::sformat(
        _("[{}] dnf5-automatic: {}"), config_automatic.config_emitters.system_name.get_value(), short_message());

    std::vector<std::string> to = config_automatic.config_email.email_to.get_value();
    std::string from = config_automatic.config_email.email_from.get_value();
    message.set_to(to);
    message.set_from(from);
    message.set_subject(subject);
    message.set_body(output_stream);

    {
        // use curl to send the message
        std::string payload = message.str();
        std::string tls = config_automatic.config_email.email_tls.get_value();

        CURL * curl;
        CURLcode res = CURLE_OK;
        struct curl_slist * recipients = NULL;

        curl = curl_easy_init();
        if (curl) {
            // TODO(mblaha): option for switching the debugging messages on?
            // curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

            // Keep the first setup error and only send a fully configured message.
            auto setopt = [&](CURLoption option, auto value) {
                if (res == CURLE_OK) {
                    res = curl_easy_setopt(curl, option, value);
                }
            };

            setopt(CURLOPT_NETRC, static_cast<long>(CURL_NETRC_OPTIONAL));

            const char * protocol = "smtp";
            if (tls == "starttls") {
                setopt(CURLOPT_USE_SSL, (long)CURLUSESSL_ALL);
            } else if (tls == "yes") {
                protocol = "smtps";
            }

            std::string email_host = libdnf5::utils::sformat(
                "{}://{}:{}/",
                protocol,
                config_automatic.config_email.email_host.get_value(),
                config_automatic.config_email.email_port.get_value());
            setopt(CURLOPT_URL, email_host.c_str());

            setopt(CURLOPT_MAIL_FROM, from.c_str());

            for (const auto & eml : to) {
                auto * list = curl_slist_append(recipients, eml.c_str());
                if (!list) {
                    res = CURLE_OUT_OF_MEMORY;
                    break;
                }
                recipients = list;
            }
            setopt(CURLOPT_MAIL_RCPT, recipients);

            FILE * payload_file = fmemopen(payload.data(), payload.size(), "r");
            if (payload_file) {
                setopt(CURLOPT_READDATA, payload_file);
                setopt(CURLOPT_UPLOAD, 1L);
                if (res == CURLE_OK) {
                    res = curl_easy_perform(curl);
                }
                fclose(payload_file);
            } else {
                res = CURLE_READ_ERROR;
            }

            curl_slist_free_all(recipients);
            curl_easy_cleanup(curl);
        } else {
            res = CURLE_FAILED_INIT;
        }
        if (res != CURLE_OK) {
            throw EmailDeliveryError(curl_easy_strerror(res));
        }
    }
}

void EmitterDBus::notify() {
    try {
        auto conn = sdbus::createSystemBusConnection(SDBUS_SERVICE_NAME_TYPE{"org.rpm.dnf.v0.Automatic"});
        auto obj = sdbus::createObject(*conn, sdbus::ObjectPath{"/org/rpm/dnf/v0/Automatic"});
        std::map<std::string, sdbus::Variant> result{{"success", sdbus::Variant{success}}};
        obj->emitSignal("UpdateResult").onInterface("org.rpm.dnf.v0.Automatic").withArguments(result);
    } catch (const sdbus::Error & e) {
        std::cerr << "dnf5-automatic: D-Bus error: " << e.what() << std::endl;
    }
}

}  // namespace dnf5
