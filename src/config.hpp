#pragma once

#include <filesystem>
#include <string>

struct Config {
    std::string scheme = "http";
    std::string host;
    std::string password;
    long        timeout_seconds = 30;
};

std::filesystem::path default_config_path();
Config                load_config(const std::filesystem::path& path);
