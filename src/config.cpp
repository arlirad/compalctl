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
        throw std::runtime_error("configuration file not found: " + path.string());

    const YAML::Node root = YAML::LoadFile(path.string());
    Config           config;
    if (root["scheme"])
        config.scheme = root["scheme"].as<std::string>();
    if (!root["host"] || !root["password"])
        throw std::runtime_error("config must contain host and password");
    config.host     = root["host"].as<std::string>();
    config.password = root["password"].as<std::string>();
    if (root["timeout_seconds"])
        config.timeout_seconds = root["timeout_seconds"].as<long>();
    if (config.timeout_seconds <= 0)
        throw std::runtime_error("timeout_seconds must be positive");
    if (config.scheme != "http" && config.scheme != "https")
        throw std::runtime_error("scheme must be http or https");
    return config;
}
