#include <curl/curl.h>
#include <yaml-cpp/yaml.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Config {
    std::string scheme = "http";
    std::string host;
    std::string password;
    long timeout_seconds = 30;
};

struct Reservation {
    std::string mac;
    std::string ip;
};

std::string upper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::filesystem::path default_config_path() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg)
        return std::filesystem::path(xdg) / "compalctl" / "config.yaml";
    if (const char* home = std::getenv("HOME"); home && *home)
        return std::filesystem::path(home) / ".config" / "compalctl" / "config.yaml";
    throw std::runtime_error("cannot determine the default configuration directory; use --config");
}

Config load_config(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path))
        throw std::runtime_error("configuration file not found: " + path.string());

    const YAML::Node root = YAML::LoadFile(path.string());
    Config config;
    if (root["scheme"]) config.scheme = root["scheme"].as<std::string>();
    if (!root["host"] || !root["password"])
        throw std::runtime_error("config must contain host and password");
    config.host = root["host"].as<std::string>();
    config.password = root["password"].as<std::string>();
    if (root["timeout_seconds"]) config.timeout_seconds = root["timeout_seconds"].as<long>();
    if (config.timeout_seconds <= 0) throw std::runtime_error("timeout_seconds must be positive");
    if (config.scheme != "http" && config.scheme != "https")
        throw std::runtime_error("scheme must be http or https");
    return config;
}

bool valid_ipv4(const std::string& value) {
    std::istringstream input(value);
    std::string part;
    int count = 0;
    while (std::getline(input, part, '.')) {
        if (++count > 4 || part.empty() || part.size() > 3 ||
            !std::all_of(part.begin(), part.end(), [](unsigned char c) { return std::isdigit(c); }))
            return false;
        const int number = std::stoi(part);
        if (number > 255) return false;
    }
    return count == 4;
}

bool valid_mac(const std::string& value) {
    static const std::regex pattern("^[0-9A-Fa-f]{2}(:[0-9A-Fa-f]{2}){5}$");
    return std::regex_match(value, pattern);
}

size_t append_body(char* data, size_t size, size_t count, void* user) {
    auto* body = static_cast<std::string*>(user);
    body->append(data, size * count);
    return size * count;
}

class RouterApi {
public:
    explicit RouterApi(const Config& config) : config_(config), curl_(curl_easy_init()) {
        if (!curl_) throw std::runtime_error("curl initialization failed");
        curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT, config_.timeout_seconds);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, config_.timeout_seconds);
        curl_easy_setopt(curl_, CURLOPT_USERAGENT, "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/159.0.0.0 Safari/537.36");
    }

    ~RouterApi() { curl_easy_cleanup(curl_); }
    RouterApi(const RouterApi&) = delete;

    void login() {
        request("/common_page/login.html", {}, false);
        const std::string token = session_token_;
        if (token.empty()) throw std::runtime_error("router did not issue a session token");

        const auto response = request("/xml/setter.xml", {
            {"token", token}, {"fun", "15"}, {"Username", "NULL"}, {"Password", config_.password}
        }, true);
        if (response.find("successful") == std::string::npos)
            throw std::runtime_error("router login failed");

        const auto sid_position = response.find("SID=");
        if (sid_position != std::string::npos) {
            const auto sid = trim(response.substr(sid_position + 4));
            if (!sid.empty()) sid_ = sid;
        }
    }

    std::vector<Reservation> reservations() {
        const auto response = request("/xml/getter.xml", {{"token", token()}, {"fun", "105"}}, true);
        std::vector<Reservation> result;
        const std::regex item(R"(<ReserveIpadrr>\s*<MacAddress>([^<]+)</MacAddress>\s*<LeasedIP>([^<]+)</LeasedIP>)");
        for (std::sregex_iterator it(response.begin(), response.end(), item), end; it != end; ++it)
            result.push_back({(*it)[1].str(), (*it)[2].str()});
        return result;
    }

    void change_reservation(std::string_view action, const std::string& ip, const std::string& mac) {
        const std::string setting = std::string(action) + "," + ip + "," + upper(mac) + ";";
        const auto response = request("/xml/setter.xml", {
            {"token", token()}, {"fun", "148"}, {"data", setting}
        }, true);
        if (!trim(response).empty()) throw std::runtime_error("router rejected the DHCP reservation change: " + trim(response));
    }

private:
    std::string token() const { return session_token_; }

    static size_t capture_header(char* data, size_t size, size_t count, void* user) {
        auto* self = static_cast<RouterApi*>(user);
        const std::string line(data, size * count);
        const std::string prefix = "Set-Cookie: sessionToken=";
        if (line.rfind(prefix, 0) == 0) {
            const auto end = line.find(';', prefix.size());
            self->session_token_ = line.substr(prefix.size(), end == std::string::npos ? std::string::npos : end - prefix.size());
        }
        return size * count;
    }

    std::string request(const std::string& path,
                        const std::vector<std::pair<std::string, std::string>>& fields,
                        bool post) {
        const std::string url = config_.scheme + "://" + config_.host + path;
        std::string body;
        curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(curl_, CURLOPT_TIMEOUT, config_.timeout_seconds);
        curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, config_.timeout_seconds);
        curl_easy_setopt(curl_, CURLOPT_USERAGENT, "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/159.0.0.0 Safari/537.36");
        curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, append_body);
        curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &body);
        const std::string cookie_header = session_token_.empty()
            ? (sid_.empty() ? std::string{} : "SID=" + sid_)
            : (sid_.empty() ? "sessionToken=" + session_token_ : "sessionToken=" + session_token_ + "; SID=" + sid_);
        curl_easy_setopt(curl_, CURLOPT_HEADERFUNCTION, capture_header);
        curl_easy_setopt(curl_, CURLOPT_HEADERDATA, this);
        curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, nullptr);

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Accept: text/plain, */*; q=0.01");
        headers = curl_slist_append(headers, "Accept-Language: pl-PL,pl;q=0.9,en-US;q=0.8,en;q=0.7");
        headers = curl_slist_append(headers, ("Origin: " + config_.scheme + "://" + config_.host).c_str());
        const std::string referer = config_.scheme + "://" + config_.host + (path == "/xml/setter.xml" ? "/common_page/login.html" : "/");
        headers = curl_slist_append(headers, ("Referer: " + referer).c_str());
        headers = curl_slist_append(headers, "X-Requested-With: XMLHttpRequest");
        if (!cookie_header.empty()) headers = curl_slist_append(headers, ("Cookie: " + cookie_header).c_str());
        curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, headers);

        std::string encoded;
        if (!post) {
            curl_easy_setopt(curl_, CURLOPT_HTTPGET, 1L);
        } else {
            curl_easy_setopt(curl_, CURLOPT_POST, 1L);
            for (const auto& [key, value] : fields) {
                char* escaped_key = curl_easy_escape(curl_, key.c_str(), 0);
                char* escaped_value = curl_easy_escape(curl_, value.c_str(), 0);
                if (!encoded.empty()) encoded += '&';
                encoded += escaped_key;
                encoded += '=';
                encoded += escaped_value;
                curl_free(escaped_key);
                curl_free(escaped_value);
            }
            curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, encoded.c_str());
            headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded; charset=UTF-8");
            curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, headers);
        }

        const CURLcode result = curl_easy_perform(curl_);
        long status = 0;
        curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &status);
        curl_slist_free_all(headers);
        if (result != CURLE_OK) throw std::runtime_error(path + ": router request failed: " + curl_easy_strerror(result));
        if (status < 200 || status >= 400) throw std::runtime_error("router returned HTTP " + std::to_string(status));
        return body;
    }

    Config config_;
    CURL* curl_;
    std::string session_token_;
    std::string sid_;
};

void usage(std::ostream& out) {
    out << "Usage:\n"
        << "  compalctl [--config PATH] dhcp static list\n"
        << "  compalctl [--config PATH] dhcp static add IP MAC\n"
        << "  compalctl [--config PATH] dhcp static delete IP MAC\n";
}

int run(int argc, char** argv) {
    std::filesystem::path config_path = default_config_path();
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--config") {
            if (++i >= argc) throw std::runtime_error("--config requires a path");
            config_path = argv[i];
        } else if (std::string(argv[i]) == "--help" || std::string(argv[i]) == "-h") {
            usage(std::cout);
            return 0;
        } else args.emplace_back(argv[i]);
    }

    if (args.size() < 3 || args[0] != "dhcp" || args[1] != "static") {
        usage(std::cerr);
        return 2;
    }
    const std::string command = args[2];
    if (command != "list" && command != "add" && command != "delete") {
        throw std::runtime_error("unknown DHCP static command: " + command);
    }
    if ((command == "add" || command == "delete") && args.size() != 5)
        throw std::runtime_error(command + " requires IP and MAC");
    if (command == "list" && args.size() != 3) throw std::runtime_error("list takes no arguments");

    Config config = load_config(config_path);
    curl_global_init(CURL_GLOBAL_DEFAULT);
    try {
        RouterApi api(config);
        api.login();
        if (command == "list") {
            for (const auto& reservation : api.reservations())
                std::cout << reservation.ip << '\t' << reservation.mac << '\n';
        } else {
            if (!valid_ipv4(args[3])) throw std::runtime_error("invalid IPv4 address: " + args[3]);
            if (!valid_mac(args[4])) throw std::runtime_error("invalid MAC address: " + args[4]);
            api.change_reservation(command == "add" ? "ADD" : "DEL", args[3], args[4]);
        }
        curl_global_cleanup();
        return 0;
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
