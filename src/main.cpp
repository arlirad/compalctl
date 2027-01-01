#include "config.hpp"
#include "verb/dhcp/dhcp.hpp"
#include "verb/reboot.hpp"
#include "verb/router.hpp"
#include "verb/wlan.hpp"

#include <curl/curl.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    void usage(std::ostream& out) {
        out << "Usage:\n"
            << "  compalctl [--config PATH] [--json] [--read-only] COMMAND\n"
            << "\n"
            << "Options:\n"
            << "  --config PATH   use an alternate YAML configuration\n"
            << "  --json          emit machine-readable JSON\n"
            << "  --read-only     reject commands that change router settings\n"
            << "  --version       show the version\n"
            << "  --help          show this help\n";
    }

    bool mutates_router(const std::vector<std::string>& args) {
        if (args.empty())
            return false;

        if (args[0] == "reboot")
            return true;

        if (args[0] == "dhcp")
            return args.size() >= 2 && args[1] == "static" && args.size() >= 3 &&
                   (args[2] == "add" || args[2] == "delete");

        if (args[0] != "wlan" || args.size() < 2)
            return false;

        if (args[1] == "security")
            return args.size() >= 3 && args[2] == "set-password";

        if (args[1] == "guest")
            return args.size() >= 3 && (args[2] == "enable" || args[2] == "disable" ||
                                        args[2] == "set-password");

        return args[1] == "wps" && args.size() >= 3 &&
               (args[2] == "enable" || args[2] == "disable");
    }

    int run(int argc, char** argv) {
        std::filesystem::path    config_path = default_config_path();
        std::vector<std::string> args;

        bool json      = false;
        bool read_only = false;

        for (int i = 1; i < argc; ++i) {
            if (std::string(argv[i]) == "--json") {
                json = true;
            }
            else if (std::string(argv[i]) == "--read-only") {
                read_only = true;
            }
            else if (std::string(argv[i]) == "--config") {
                if (++i >= argc)
                    throw std::runtime_error("--config requires a path");

                config_path = argv[i];
            }
            else if (std::string(argv[i]) == "--help" || std::string(argv[i]) == "-h") {
                usage(std::cout);

                return 0;
            }
            else if (std::string(argv[i]) == "--version") {
                std::cout << "compalctl " << COMPALCTL_VERSION << '\n';

                return 0;
            }
            else {
                args.emplace_back(argv[i]);
            }
        }

        if (args.empty()) {
            usage(std::cerr);

            return 2;
        }

        if (read_only && mutates_router(args))
            throw std::runtime_error(
                "--read-only blocks a command that changes router settings");

        const Config config = load_config(config_path);

        curl_global_init(CURL_GLOBAL_DEFAULT);

        try {
            int result;

            if (args[0] == "dhcp") {
                result = run_dhcp(config, {args.begin() + 1, args.end()}, json);
            }
            else if (args[0] == "wlan") {
                result = run_wlan(config, {args.begin() + 1, args.end()}, json);
            }
            else if (args[0] == "router") {
                result = run_router(config, {args.begin() + 1, args.end()}, json);
            }
            else if (args[0] == "reboot") {
                if (args.size() != 1)
                    throw std::runtime_error("reboot takes no arguments");

                result = run_reboot(config, json);
            }
            else {
                usage(std::cerr);

                result = 2;
            }

            curl_global_cleanup();

            return result;
        } catch (...) {
            curl_global_cleanup();
            throw;
        }
    }
} // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "compalctl: " << error.what() << '\n';

        return 1;
    }
}
