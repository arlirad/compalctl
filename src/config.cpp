#include "config.hpp"

#include <cstdlib>
#include <stdexcept>
#include <yaml-cpp/yaml.h>

std::filesystem::path default_config_path() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg)
        return std::filesystem::path(xdg) / "compalctl" / "config.yaml";

    if (const char* home = std::getenv("HOME"); home && *home)
        return std::filesystem::path(home) / ".config" / "compalctl" / "config.yaml";

    throw std::runtime_error(
        "cannot determine the default configuration directory; use --config");
}

Config load_config(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path))
        throw std::runtime_error("configuration file not found: " + path.string() +
                                 "; create it from config.example.yaml or pass --config");

    YAML::Node root;

    try {
        root = YAML::LoadFile(path.string());
    } catch (const YAML::Exception& error) {
        throw std::runtime_error("invalid configuration file " + path.string() + ": " +
                                 error.what());
    }

    if (!root || !root.IsMap())
        throw std::runtime_error("invalid configuration file " + path.string() +
                                 ": top level must be a YAML mapping");

    Config config;

    try {
        if (root["scheme"]) {
            if (!root["scheme"].IsScalar())
                throw std::runtime_error("scheme must be a string");

            config.scheme = root["scheme"].as<std::string>();
        }

        if (!root["host"])
            throw std::runtime_error("missing required field 'host'");

        if (!root["password"])
            throw std::runtime_error("missing required field 'password'");

        if (!root["host"].IsScalar())
            throw std::runtime_error("host must be a string");

        if (!root["password"].IsScalar())
            throw std::runtime_error("password must be a string");

        config.host     = root["host"].as<std::string>();
        config.password = root["password"].as<std::string>();

        if (root["timeout_seconds"])
            config.timeout_seconds = root["timeout_seconds"].as<long>();
    } catch (const YAML::Exception& error) {
        throw std::runtime_error("invalid configuration file " + path.string() + ": " +
                                 error.what());
    }

    if (config.host.empty())
        throw std::runtime_error("configuration field 'host' must not be empty");

    if (config.password.empty())
        throw std::runtime_error("configuration field 'password' must not be empty");

    if (config.timeout_seconds <= 0)
        throw std::runtime_error(
            "configuration field 'timeout_seconds' must be positive");

    if (config.scheme != "http" && config.scheme != "https")
        throw std::runtime_error("configuration field 'scheme' must be http or https");

    return config;
}
