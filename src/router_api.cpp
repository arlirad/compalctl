#include "router_api.hpp"

#include "validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace {
    std::string xml_value(const std::string& xml, const std::string& tag) {
        const std::regex pattern("<" + tag + ">(.*?)</" + tag + ">");
        std::smatch      match;

        if (std::regex_search(xml, match, pattern))
            return match[1].str();

        return {};
    }

    std::string xml_value_in_block(const std::string& block, const std::string& tag) {
        return xml_value(block, tag);
    }

    std::string trim(std::string value) {
        const auto first = value.find_first_not_of(" \t\r\n");

        if (first == std::string::npos)
            return {};

        const auto last = value.find_last_not_of(" \t\r\n");

        return value.substr(first, last - first + 1);
    }
} // namespace

RouterApi::RouterApi(const Config& config) : config_(config), curl_(curl_easy_init()) {
    if (!curl_)
        throw std::runtime_error("curl initialization failed");

    curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl_, CURLOPT_TIMEOUT, config_.timeout_seconds);
    curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, config_.timeout_seconds);
    curl_easy_setopt(curl_, CURLOPT_USERAGENT,
                     "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like "
                     "Gecko) Chrome/159.0.0.0 Safari/537.36");
}

RouterApi::~RouterApi() {
    curl_easy_cleanup(curl_);
}

void RouterApi::login() {
    request("/common_page/login.html", {}, false);

    const std::string token = session_token_;

    if (token.empty())
        throw std::runtime_error("router did not issue a session token");

    const auto response = request("/xml/setter.xml",
                                  {{"token", token},
                                   {"fun", "15"},
                                   {"Username", "NULL"},
                                   {"Password", config_.password}},
                                  true);

    if (response.find("successful") == std::string::npos)
        throw std::runtime_error("router login failed");

    const auto sid_position = response.find("SID=");

    if (sid_position != std::string::npos) {
        const auto sid = trim(response.substr(sid_position + 4));

        if (!sid.empty())
            sid_ = sid;
    }
}

std::vector<Reservation> RouterApi::reservations() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "105"}}, true);
    std::vector<Reservation> result;
    const std::regex         item(
        R"(<ReserveIpadrr>\s*<MacAddress>([^<]+)</MacAddress>\s*<LeasedIP>([^<]+)</LeasedIP>)");

    for (std::sregex_iterator it(response.begin(), response.end(), item), end; it != end;
         ++it) {
        result.push_back({(*it)[1].str(), (*it)[2].str()});
    }

    return result;
}

WirelessStatus RouterApi::wireless_status() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "300"}}, true);

    return {xml_value(response, "Bandmode"),
            xml_value(response, "Model"),
            xml_value(response, "SSID2G"),
            xml_value(response, "SSID5G"),
            xml_value(response, "BssEnable2g"),
            xml_value(response, "BssEnable5g"),
            xml_value(response, "CurrentChannel2G"),
            xml_value(response, "CurrentChannel5G"),
            xml_value(response, "BandWidth2G"),
            xml_value(response, "BandWidth5G"),
            xml_value(response, "TransmissionMode2g"),
            xml_value(response, "TransmissionMode5g")};
}

WirelessSecurity RouterApi::wireless_security() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "317"}}, true);

    return {xml_value(response, "PreSharedKey2g"), xml_value(response, "PreSharedKey5g")};
}

GuestNetwork RouterApi::guest_network() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "307"}}, true);
    std::vector<std::string> interfaces;
    const std::regex         interface_pattern(R"(<Interface>([\s\S]*?)</Interface>)");

    for (std::sregex_iterator it(response.begin(), response.end(), interface_pattern),
         end;
         it != end; ++it) {
        interfaces.push_back((*it)[1].str());
    }

    if (interfaces.size() < 3)
        throw std::runtime_error("router returned no guest network information");

    const auto& guest = interfaces[2];

    return {xml_value_in_block(guest, "Enable2G"),
            xml_value_in_block(guest, "BSSID2G"),
            xml_value_in_block(guest, "HideNetwork2G"),
            xml_value_in_block(guest, "GroupRekeyInterval2g"),
            xml_value_in_block(guest, "SecurityMode2g"),
            xml_value_in_block(guest, "PreSharedKey2g"),
            xml_value_in_block(guest, "WpaAlgorithm2G")};
}

std::vector<Client> RouterApi::clients() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "123"}}, true);
    std::vector<Client> result;
    const std::regex    client_pattern(R"(<clientinfo>([\s\S]*?)</clientinfo>)");

    for (std::sregex_iterator it(response.begin(), response.end(), client_pattern), end;
         it != end; ++it) {
        const auto& block = (*it)[1].str();

        result.push_back(
            {xml_value_in_block(block, "hostname"), xml_value_in_block(block, "MACAddr"),
             xml_value_in_block(block, "IPv4Addr"), xml_value_in_block(block, "IPv6Addr"),
             xml_value_in_block(block, "interface")});
    }

    return result;
}

RouterStatus RouterApi::router_status() {
    const auto global =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "1"}}, true);
    const auto system =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "2"}}, true);
    const auto wan =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "107"}}, true);
    const auto downstream =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "10"}}, true);
    const auto upstream =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "11"}}, true);

    RouterStatus     status{xml_value(global, "SwVersion"),
                        xml_value(system, "cm_system_uptime"),
                        xml_value(system, "cm_network_access"),
                        xml_value(system, "cm_docsis_mode"),
                        xml_value(wan, "WanIP"),
                        xml_value(wan, "gateway_address"),
                        xml_value(wan, "WanMAC"),
                            {},
                            {}};
    const std::regex downstream_pattern(R"(<downstream>([\s\S]*?)</downstream>)");
    const std::regex upstream_pattern(R"(<upstream>([\s\S]*?)</upstream>)");

    for (std::sregex_iterator
             it(downstream.begin(), downstream.end(), downstream_pattern),
         end;
         it != end; ++it) {
        const auto& block = (*it)[1].str();

        status.downstream.push_back(
            {xml_value_in_block(block, "freq"), xml_value_in_block(block, "pow"),
             xml_value_in_block(block, "mod"), xml_value_in_block(block, "chid")});
    }

    for (std::sregex_iterator it(upstream.begin(), upstream.end(), upstream_pattern), end;
         it != end; ++it) {
        const auto& block = (*it)[1].str();

        status.upstream.push_back(
            {xml_value_in_block(block, "freq"), xml_value_in_block(block, "power"),
             xml_value_in_block(block, "mod"), xml_value_in_block(block, "usid")});
    }

    return status;
}

void RouterApi::reboot() {
    const auto response =
        request("/xml/setter.xml", {{"token", token()}, {"fun", "8"}}, true);

    if (!trim(response).empty())
        throw std::runtime_error("router rejected the reboot request: " + trim(response));
}

WpsStatus RouterApi::wps_status() {
    const auto response =
        request("/xml/getter.xml", {{"token", token()}, {"fun", "309"}}, true);

    return {xml_value(response, "WpsEnable24G"), xml_value(response, "WpsEnable5G"),
            xml_value(response, "WpsEnablePBC"), xml_value(response, "WpsMethod24G"),
            xml_value(response, "WpsMethod5G")};
}

void RouterApi::set_guest_network(const std::string& action,
                                  const std::string& password) {
    if (action != "enable" && action != "disable" && action != "set-password")
        throw std::runtime_error("unknown guest network action: " + action);

    if (action == "set-password" && (password.size() < 8 || password.size() > 63))
        throw std::runtime_error("guest Wi-Fi password must contain 8 to 63 characters");

    const auto current = guest_network();

    const bool enabled = action == "enable"    ? true
                         : action == "disable" ? false
                                               : current.enabled == "1";

    const auto response = request(
        "/xml/setter.xml",
        {{"token", token()},
         {"fun", "308"},
         {"wlEnable", enabled ? "1" : "2"},
         {"wlSsid", current.ssid},
         {"wlHiden", current.hidden},
         {"wlRekey", current.rekey},
         {"wlSecurity", current.security.empty() ? "8" : current.security},
         {"wlPSkey", action == "set-password" ? password : current.password},
         {"wlWpaalg", current.wpa_algorithm.empty() ? "3" : current.wpa_algorithm}},
        true);

    if (!trim(response).empty())
        throw std::runtime_error("router rejected the guest Wi-Fi change: " +
                                 trim(response));
}

void RouterApi::set_wireless_password(const std::string& band,
                                      const std::string& password) {
    if (band != "2g" && band != "5g")
        throw std::runtime_error("wireless band must be 2g or 5g");

    if (password.size() < 8 || password.size() > 63)
        throw std::runtime_error("Wi-Fi password must contain 8 to 63 characters");

    const auto        current     = wireless_status();
    const auto        security    = wireless_security();
    const std::string password_2g = band == "2g" ? password : security.password_2g;
    const std::string password_5g = band == "5g" ? password : security.password_5g;
    const auto        response    = request("/xml/setter.xml",
                                            {{"token", token()},
                                             {"fun", "321"},
                                             {"wlBandMode2g", current.band_mode == "2" ? "2" : "1"},
                                             {"wlBandMode5g", current.band_mode == "2" ? "2" : "1"},
                                             {"wlSsid2g", current.ssid_2g},
                                             {"wlSsid5g", current.ssid_5g},
                                             {"wlPSkey2g", password_2g},
                                             {"wlPSkey5g", password_5g},
                                             {"wlSecurity2g", "8"},
                                             {"wlSecurity5g", "8"},
                                             {"wlWpaalg2g", "3"},
                                             {"wlWpaalg5g", "3"}},
                                            true);

    if (!trim(response).empty())
        throw std::runtime_error("router rejected the Wi-Fi password change: " +
                                 trim(response));
}

void RouterApi::set_wps(bool enabled) {
    const std::string value    = enabled ? "1" : "4";
    const auto        response = request("/xml/setter.xml",
                                         {{"token", token()},
                                          {"fun", "320"},
                                          {"wlWpsEnable", value},
                                          {"wlWpsEnable5G", value},
                                          {"checkbutton", "1"},
                                          {"wlWpsEnablePBC", enabled ? "1" : "2"}},
                                         true);

    if (!trim(response).empty())
        throw std::runtime_error("router rejected the WPS change: " + trim(response));
}

void RouterApi::change_reservation(std::string_view action, const std::string& ip,
                                   const std::string& mac) {
    const std::string setting =
        std::string(action) + "," + ip + "," + uppercase(mac) + ";";
    const auto response = request(
        "/xml/setter.xml", {{"token", token()}, {"fun", "148"}, {"data", setting}}, true);

    if (!trim(response).empty())
        throw std::runtime_error("router rejected the DHCP reservation change: " +
                                 trim(response));
}

std::string RouterApi::token() const {
    return session_token_;
}

size_t RouterApi::append_body(char* data, size_t size, size_t count, void* user) {
    auto* body = static_cast<std::string*>(user);

    body->append(data, size * count);

    return size * count;
}

size_t RouterApi::capture_header(char* data, size_t size, size_t count, void* user) {
    auto*             self = static_cast<RouterApi*>(user);
    const std::string line(data, size * count);
    const std::string prefix = "Set-Cookie: sessionToken=";

    if (line.rfind(prefix, 0) == 0) {
        const auto end = line.find(';', prefix.size());

        self->session_token_ =
            line.substr(prefix.size(), end == std::string::npos ? std::string::npos
                                                                : end - prefix.size());
    }

    return size * count;
}

std::string
RouterApi::request(const std::string&                                      path,
                   const std::vector<std::pair<std::string, std::string>>& fields,
                   bool                                                    post) {
    const std::string url = config_.scheme + "://" + config_.host + path;
    std::string       body;

    curl_easy_setopt(curl_, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl_, CURLOPT_TIMEOUT, config_.timeout_seconds);
    curl_easy_setopt(curl_, CURLOPT_CONNECTTIMEOUT, config_.timeout_seconds);
    curl_easy_setopt(curl_, CURLOPT_USERAGENT,
                     "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like "
                     "Gecko) Chrome/159.0.0.0 Safari/537.36");
    curl_easy_setopt(curl_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_, CURLOPT_WRITEFUNCTION, append_body);
    curl_easy_setopt(curl_, CURLOPT_WRITEDATA, &body);

    const std::string cookie_header =
        session_token_.empty()
            ? (sid_.empty() ? std::string{} : "SID=" + sid_)
            : (sid_.empty() ? "sessionToken=" + session_token_
                            : "sessionToken=" + session_token_ + "; SID=" + sid_);

    curl_easy_setopt(curl_, CURLOPT_HEADERFUNCTION, capture_header);
    curl_easy_setopt(curl_, CURLOPT_HEADERDATA, this);
    curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, nullptr);

    struct curl_slist* headers = nullptr;

    headers = curl_slist_append(headers, "Accept: text/plain, */*; q=0.01");
    headers = curl_slist_append(headers,
                                "Accept-Language: pl-PL,pl;q=0.9,en-US;q=0.8,en;q=0.7");
    headers = curl_slist_append(
        headers, ("Origin: " + config_.scheme + "://" + config_.host).c_str());

    const std::string referer =
        config_.scheme + "://" + config_.host +
        (path == "/xml/setter.xml" ? "/common_page/login.html" : "/");

    headers = curl_slist_append(headers, ("Referer: " + referer).c_str());
    headers = curl_slist_append(headers, "X-Requested-With: XMLHttpRequest");

    if (!cookie_header.empty())
        headers = curl_slist_append(headers, ("Cookie: " + cookie_header).c_str());

    curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, headers);

    std::string encoded;

    if (!post) {
        curl_easy_setopt(curl_, CURLOPT_HTTPGET, 1L);
    }
    else {
        curl_easy_setopt(curl_, CURLOPT_POST, 1L);

        for (const auto& [key, value] : fields) {
            char* escaped_key   = curl_easy_escape(curl_, key.c_str(), 0);
            char* escaped_value = curl_easy_escape(curl_, value.c_str(), 0);

            if (!encoded.empty())
                encoded += '&';

            encoded += escaped_key;
            encoded += '=';
            encoded += escaped_value;

            curl_free(escaped_key);
            curl_free(escaped_value);
        }

        curl_easy_setopt(curl_, CURLOPT_POSTFIELDS, encoded.c_str());

        headers = curl_slist_append(
            headers, "Content-Type: application/x-www-form-urlencoded; charset=UTF-8");

        curl_easy_setopt(curl_, CURLOPT_HTTPHEADER, headers);
    }

    const CURLcode result = curl_easy_perform(curl_);

    long status = 0;

    curl_easy_getinfo(curl_, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);

    if (result != CURLE_OK)
        throw std::runtime_error(
            path + ": router request failed: " + curl_easy_strerror(result));

    if (status < 200 || status >= 400)
        throw std::runtime_error("router returned HTTP " + std::to_string(status));

    return body;
}
