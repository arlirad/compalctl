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
            << "  compalctl [--config PATH] dhcp static list\n"
            << "  compalctl [--config PATH] dhcp static add IP MAC\n"
            << "  compalctl [--config PATH] dhcp static delete IP MAC\n"
            << "  compalctl [--config PATH] router status\n"
            << "  compalctl [--config PATH] reboot [--json]\n";
    }

    int run(int argc, char** argv) {
        std::filesystem::path    config_path = default_config_path();
        std::vector<std::string> args;

        bool json = false;

        for (int i = 1; i < argc; ++i) {
            if (std::string(argv[i]) == "--json") {
                json = true;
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
            else {
                args.emplace_back(argv[i]);
            }
        }

        if (args.empty()) {
            usage(std::cerr);

            return 2;
        }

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
