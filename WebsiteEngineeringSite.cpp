// WebsiteEngineeringSite.cpp
// Full-scale website and program builder.
// A customer describes the site or program they need, the Architect
// character turns the description into a brief, and the builder engines
// generate the real site files and program scaffolds to suit.
// NOTE: _CRT_SECURE_NO_WARNINGS must come before the includes: MSVC
// rejects std::localtime (C4996) without it, and this file timestamps
// the project memory and event log with localtime.
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <functional>
#include <chrono>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <cctype>
#include <cstring>

// ======= PLATFORM: LIVE NETWORK + VOICE =======
// Windows (the machine this program runs on for customers):
//   WinHTTP for real HTTPS fetches, SAPI for speaking replies aloud.
// Linux (used to test the same source here):
//   OpenSSL over a plain socket for the same HTTPS fetches.
// Both paths go through one LiveNet::httpsGet() below, so the
// Architect's live answers are real on either platform.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <sapi.h>
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "sapi.lib")
#pragma comment(lib, "ole32.lib")
#else
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <unistd.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#endif

// ======= CORE INFRASTRUCTURE =======
namespace Core {
    struct DataPacket {
        std::string id;
        std::string sourceEngine;
        std::map<std::string, std::string> metadata;
    };

    class Engine {
    protected:
        std::string engineName;
        bool isActive;
    public:
        Engine(const std::string& name) : engineName(name), isActive(false) {}
        virtual ~Engine() = default;
        virtual void initialize() = 0;
        virtual void shutdown() = 0;
        virtual DataPacket process(const DataPacket& input) = 0;
        std::string getName() const { return engineName; }
    };

    class EngineRegistry {
        std::vector<std::shared_ptr<Engine>> engines;
    public:
        void registerEngine(std::shared_ptr<Engine> engine) { engines.push_back(engine); }
        void startAll() { for (auto& e : engines) e->initialize(); }
        void stopAll() { for (auto& e : engines) e->shutdown(); }
    };
}

// ======= HOME MODULE =======
namespace HomeModule {
    class HomeEngine : public Core::Engine {
    public:
        HomeEngine() : Core::Engine("HomeEngine") {}
        void initialize() override { isActive = true; std::cout << "[HomeEngine] Initialized\n"; }
        void shutdown() override { isActive = false; std::cout << "[HomeEngine] Shutdown\n"; }
        Core::DataPacket process(const Core::DataPacket& input) override {
            (void)input;
            return {};
        }
    };
}

// ======= CUSTOMER BRIEF =======
// What the customer described, in a structured form the builders can use.
struct CustomerBrief {
    std::string businessName;
    std::string siteType;   // Business, Portfolio, Shop, Blog
    std::string tagline;
    std::string theme;      // warm, modern, dark, fresh
    std::vector<std::string> pages;
    std::vector<std::string> features;

    bool isComplete() const {
        return !businessName.empty() && !siteType.empty() && !pages.empty();
    }

    std::string slug() const {
        std::string s;
        for (char c : businessName) {
            if (c == ' ') s += '_';
            else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
                s += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        if (s.empty()) s = "site";
        return s;
    }
};

// ======= TEMPLATE LIBRARY =======
// Page sets and colour themes for each kind of site.
struct TemplateLibrary {
    static std::vector<std::string> pagesFor(const std::string& siteType) {
        if (siteType == "Shop") return {"Home", "Shop", "About", "Contact"};
        if (siteType == "Portfolio") return {"Home", "Work", "About", "Contact"};
        if (siteType == "Blog") return {"Home", "Articles", "About", "Contact"};
        return {"Home", "About", "Services", "Contact"};  // Business default
    }

    // theme -> {primary, background, accent}
    static std::map<std::string, std::string> colorsFor(const std::string& theme) {
        if (theme == "modern") return {{"primary", "#2563eb"}, {"background", "#f8fafc"}, {"accent", "#0ea5e9"}};
        if (theme == "dark") return {{"primary", "#f59e0b"}, {"background", "#111827"}, {"accent", "#fbbf24"}};
        if (theme == "fresh") return {{"primary", "#059669"}, {"background", "#f0fdf4"}, {"accent", "#34d399"}};
        return {{"primary", "#b45309"}, {"background", "#fffbeb"}, {"accent", "#d97706"}};  // warm default
    }
};

// ======= BRIEF ENGINE =======
// Turns a customer's words into a structured brief.
namespace BriefModule {
    class BriefEngine : public Core::Engine {
        CustomerBrief brief;
        bool hasBrief = false;
    public:
        BriefEngine() : Core::Engine("BriefEngine") {}
        void initialize() override { isActive = true; std::cout << "[BriefEngine] Initialized\n"; }
        void shutdown() override { isActive = false; std::cout << "[BriefEngine] Shutdown\n"; }
        Core::DataPacket process(const Core::DataPacket& input) override {
            (void)input;
            return {};
        }

        void createBrief(const CustomerBrief& b) {
            brief = b;
            if (brief.pages.empty()) brief.pages = TemplateLibrary::pagesFor(brief.siteType);
            if (brief.theme.empty()) brief.theme = "warm";
            hasBrief = true;
            std::cout << "[BriefEngine] Brief recorded for '" << brief.businessName << "' (" << brief.siteType << ")\n";
        }

        bool hasCurrentBrief() const { return hasBrief; }
        CustomerBrief getBrief() const { return brief; }

        void showBrief() const {
            if (!hasBrief) { std::cout << "No brief yet. Describe a site first.\n"; return; }
            std::cout << "--- CUSTOMER BRIEF ---\n";
            std::cout << "Business: " << brief.businessName << "\n";
            std::cout << "Type: " << brief.siteType << "\n";
            std::cout << "Tagline: " << brief.tagline << "\n";
            std::cout << "Theme: " << brief.theme << "\n";
            std::cout << "Pages:";
            for (const auto& p : brief.pages) std::cout << " " << p;
            std::cout << "\nFeatures:";
            for (const auto& f : brief.features) std::cout << " " << f;
            std::cout << "\n";
        }
    };
}

// ======= SITE BUILDER ENGINE =======
// Turns a brief into real website files: one HTML page per page in the brief.
namespace SiteBuilderModule {
    struct BuildReport {
        bool ok = false;
        std::vector<std::string> files;
        std::string summary;
    };

    class SiteBuilderEngine : public Core::Engine {
    public:
        SiteBuilderEngine() : Core::Engine("SiteBuilderEngine") {}
        void initialize() override { isActive = true; std::cout << "[SiteBuilderEngine] Initialized\n"; }
        void shutdown() override { isActive = false; std::cout << "[SiteBuilderEngine] Shutdown\n"; }
        Core::DataPacket process(const Core::DataPacket& input) override {
            (void)input;
            return {};
        }

        std::string pageHtml(const CustomerBrief& brief, const std::string& page) const {
            auto colors = TemplateLibrary::colorsFor(brief.theme);
            std::ostringstream nav;
            for (const auto& p : brief.pages) {
                nav << "<a href=\"" << brief.slug() << "_" << lower(p) << ".html\">" << p << "</a> ";
            }
            std::ostringstream features;
            for (const auto& f : brief.features) features << "<li>" << f << "</li>\n";
            std::ostringstream html;
            html << "<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"utf-8\">\n"
                 << "<title>" << brief.businessName << " - " << page << "</title>\n"
                 << "<style>body{font-family:sans-serif;background:" << colors["background"]
                 << ";color:#1f2937;margin:0}header{background:" << colors["primary"]
                 << ";color:#fff;padding:24px}header a{color:#fff;margin-right:16px}"
                 << "main{padding:24px}.tag{color:" << colors["accent"] << "}</style>\n</head>\n<body>\n"
                 << "<header><h1>" << brief.businessName << "</h1><p class=\"tag\">" << brief.tagline << "</p><nav>"
                 << nav.str() << "</nav></header>\n"
                 << "<main><h2>" << page << "</h2>\n"
                 << "<p>Welcome to " << brief.businessName << " — " << brief.tagline << "</p>\n";
            if (!brief.features.empty()) html << "<h3>What we offer</h3>\n<ul>\n" << features.str() << "</ul>\n";
            html << "<p><a href=\"" << brief.slug() << "_contact.html\">Get in touch</a></p>\n"
                 << "</main>\n<footer><p>Built for " << brief.businessName << " by WebsiteEngineeringSite</p></footer>\n"
                 << "</body>\n</html>\n";
            return html.str();
        }

        BuildReport buildSite(const CustomerBrief& brief) {
            BuildReport report;
            if (!brief.isComplete()) {
                report.summary = "Cannot build: the brief is incomplete.";
                return report;
            }
            for (const auto& page : brief.pages) {
                std::string filename = brief.slug() + "_" + lower(page) + ".html";
                std::ofstream out(filename);
                if (!out) {
                    report.summary = "Cannot build: could not write " + filename;
                    return report;
                }
                out << pageHtml(brief, page);
                report.files.push_back(filename);
            }
            report.ok = true;
            std::ostringstream s;
            s << "Site built for '" << brief.businessName << "': " << report.files.size() << " pages";
            report.summary = s.str();
            std::cout << "[SiteBuilderEngine] " << report.summary << "\n";
            for (const auto& f : report.files) std::cout << "  wrote " << f << "\n";
            return report;
        }

    private:
        static std::string lower(const std::string& s) {
            std::string r = s;
            std::transform(r.begin(), r.end(), r.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return r;
        }
    };
}

// ======= PROGRAM BUILDER ENGINE =======
// Turns a brief into a program scaffold the customer can build on.
namespace ProgramBuilderModule {
    struct ProgramReport {
        bool ok = false;
        std::vector<std::string> files;
        std::string summary;
    };

    class ProgramBuilderEngine : public Core::Engine {
    public:
        ProgramBuilderEngine() : Core::Engine("ProgramBuilderEngine") {}
        void initialize() override { isActive = true; std::cout << "[ProgramBuilderEngine] Initialized\n"; }
        void shutdown() override { isActive = false; std::cout << "[ProgramBuilderEngine] Shutdown\n"; }
        Core::DataPacket process(const Core::DataPacket& input) override {
            (void)input;
            return {};
        }

        ProgramReport buildProgram(const CustomerBrief& brief) {
            ProgramReport report;
            if (!brief.isComplete()) {
                report.summary = "Cannot build: the brief is incomplete.";
                return report;
            }
            std::string base = brief.slug() + "_program";
            std::string cppFile = base + ".cpp";
            std::string readmeFile = base + "_README.txt";
            std::ofstream cpp(cppFile);
            std::ofstream readme(readmeFile);
            if (!cpp || !readme) {
                report.summary = "Cannot build: could not write program files.";
                return report;
            }
            cpp << "// " << brief.businessName << " — generated program scaffold\n"
                << "// Type: " << brief.siteType << ". Built by WebsiteEngineeringSite.\n"
                << "#include <iostream>\n\n"
                << "int main() {\n"
                << "    std::cout << \"Welcome to " << brief.businessName << "!\\n\";\n"
                << "    std::cout << \"" << brief.tagline << "\\n\";\n"
                << "    return 0;\n}\n";
            readme << brief.businessName << "\n"
                   << "Type: " << brief.siteType << "\n"
                   << "Tagline: " << brief.tagline << "\n"
                   << "Features:";
            for (const auto& f : brief.features) readme << " " << f;
            readme << "\nBuild: g++ -std=c++17 -o " << base << " " << cppFile << "\n";
            report.files.push_back(cppFile);
            report.files.push_back(readmeFile);
            report.ok = true;
            std::ostringstream s;
            s << "Program built for '" << brief.businessName << "': " << report.files.size() << " files";
            report.summary = s.str();
            std::cout << "[ProgramBuilderEngine] " << report.summary << "\n";
            for (const auto& f : report.files) std::cout << "  wrote " << f << "\n";
            return report;
        }
    };
}

// ======= LIVE NETWORK =======
// One HTTPS GET used by the Architect's live desk. Returns the response
// body, or an empty string and a plain-English error. Never invents data:
// a failed fetch is reported as a failure, never filled in with guesses.
namespace LiveNet {
    struct UrlParts { std::string host; std::string path; };
    static bool splitUrl(const std::string& url, UrlParts& out) {
        const std::string prefix = "https://";
        if (url.rfind(prefix, 0) != 0) return false;
        std::string rest = url.substr(prefix.size());
        size_t slash = rest.find('/');
        if (slash == std::string::npos) { out.host = rest; out.path = "/"; }
        else { out.host = rest.substr(0, slash); out.path = rest.substr(slash); }
        return !out.host.empty();
    }

#ifdef _WIN32
    static std::wstring widen(const std::string& s) {
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        if (n <= 0) return L"";
        std::wstring w(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
        if (!w.empty() && w.back() == L'\0') w.pop_back();
        return w;
    }

    static std::string httpsGet(const std::string& url, std::string& error) {
        UrlParts parts;
        if (!splitUrl(url, parts)) { error = "bad URL"; return ""; }
        HINTERNET session = WinHttpOpen(L"WebsiteEngineeringSite/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session) { error = "could not start the web session"; return ""; }
        std::string body;
        HINTERNET conn = WinHttpConnect(session, widen(parts.host).c_str(),
            INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (!conn) { error = "could not reach " + parts.host; WinHttpCloseHandle(session); return ""; }
        HINTERNET req = WinHttpOpenRequest(conn, L"GET", widen(parts.path).c_str(),
            nullptr, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (!req) { error = "could not build the request"; WinHttpCloseHandle(conn); WinHttpCloseHandle(session); return ""; }
        BOOL sent = WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
        if (sent) sent = WinHttpReceiveResponse(req, nullptr);
        if (!sent) { error = "the request failed"; WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(session); return ""; }
        DWORD status = 0; DWORD statusSize = sizeof(status);
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
        if (status < 200 || status >= 300) {
            error = "the server answered HTTP " + std::to_string(status);
            WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(session);
            return "";
        }
        char buffer[8192]; DWORD read = 0;
        while (WinHttpReadData(req, buffer, sizeof(buffer), &read) && read > 0)
            body.append(buffer, read);
        WinHttpCloseHandle(req); WinHttpCloseHandle(conn); WinHttpCloseHandle(session);
        return body;
    }
#else
    static std::string httpsGet(const std::string& url, std::string& error) {
        UrlParts parts;
        if (!splitUrl(url, parts)) { error = "bad URL"; return ""; }
        addrinfo hints{}; hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
        addrinfo* res = nullptr;
        if (getaddrinfo(parts.host.c_str(), "443", &hints, &res) != 0 || !res) {
            error = "could not resolve " + parts.host; return "";
        }
        int sock = -1;
        for (addrinfo* p = res; p; p = p->ai_next) {
            sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            if (sock < 0) continue;
            timeval timeout{}; timeout.tv_sec = 15;
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
            setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
            if (connect(sock, p->ai_addr, p->ai_addrlen) == 0) break;
            close(sock); sock = -1;
        }
        freeaddrinfo(res);
        if (sock < 0) { error = "could not reach " + parts.host; return ""; }
        SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
        if (!ctx) { error = "could not start TLS"; close(sock); return ""; }
        SSL_CTX_set_default_verify_paths(ctx);
        SSL* ssl = SSL_new(ctx);
        SSL_set_fd(ssl, sock);
        SSL_set_tlsext_host_name(ssl, parts.host.c_str());
        SSL_set1_host(ssl, parts.host.c_str());
        SSL_set_verify(ssl, SSL_VERIFY_PEER, nullptr);
        if (SSL_connect(ssl) != 1 || SSL_get_verify_result(ssl) != X509_V_OK) {
            error = "the secure connection failed";
            SSL_free(ssl); SSL_CTX_free(ctx); close(sock); return "";
        }
        std::string request = "GET " + parts.path + " HTTP/1.1\r\nHost: " + parts.host +
            "\r\nUser-Agent: WebsiteEngineeringSite/1.0\r\nAccept: */*\r\nConnection: close\r\n\r\n";
        if (SSL_write(ssl, request.data(), static_cast<int>(request.size())) <= 0) {
            error = "the request failed";
            SSL_free(ssl); SSL_CTX_free(ctx); close(sock); return "";
        }
        std::string raw; char buffer[8192]; int n = 0;
        while ((n = SSL_read(ssl, buffer, sizeof(buffer))) > 0) raw.append(buffer, n);
        SSL_free(ssl); SSL_CTX_free(ctx); close(sock);
        size_t headerEnd = raw.find("\r\n\r\n");
        if (headerEnd == std::string::npos) { error = "the server answered oddly"; return ""; }
        if (raw.rfind("HTTP/1.1 2", 0) != 0 && raw.rfind("HTTP/1.0 2", 0) != 0) {
            error = "the server answered " + raw.substr(0, raw.find("\r\n"));
            return "";
        }
        std::string body = raw.substr(headerEnd + 4);
        // Chunked transfer encoding: strip the chunk sizes.
        if (raw.find("transfer-encoding: chunked") != std::string::npos ||
            raw.find("Transfer-Encoding: chunked") != std::string::npos) {
            std::string decoded; size_t pos = 0;
            while (pos < body.size()) {
                size_t eol = body.find("\r\n", pos);
                if (eol == std::string::npos) break;
                long chunk = std::strtol(body.substr(pos, eol - pos).c_str(), nullptr, 16);
                if (chunk <= 0) break;
                pos = eol + 2;
                decoded.append(body, pos, static_cast<size_t>(chunk));
                pos += static_cast<size_t>(chunk) + 2;
            }
            body = decoded;
        }
        return body;
    }
#endif
}

// ======= LIVE DESK =======
// Real news and real weather, fetched live and cached for 15 minutes.
// Nothing here is invented: on a failed fetch the caller is told plainly.
namespace LiveDesk {
    static std::string decodeEntities(std::string s) {
        const std::pair<const char*, const char*> fixes[] = {
            {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""},
            {"&#39;", "'"}, {"&apos;", "'"}, {"&#x27;", "'"},
        };
        for (auto& f : fixes) {
            size_t pos = 0;
            while ((pos = s.find(f.first, pos)) != std::string::npos) {
                s.replace(pos, std::strlen(f.first), f.second);
                pos += std::strlen(f.second);
            }
        }
        return s;
    }

    static std::string stripCdata(std::string s) {
        const std::string open = "<![CDATA[", close = "]]>";
        size_t a = s.find(open);
        if (a != std::string::npos) s.erase(a, open.size());
        size_t b = s.find(close);
        if (b != std::string::npos) s.erase(b, close.size());
        return s;
    }

    struct NewsResult {
        bool ok = false;
        std::string error;
        std::vector<std::pair<std::string, std::string>> stories;  // title, outlet
    };

    static NewsResult fetchNews() {
        static NewsResult cached;
        static std::chrono::steady_clock::time_point cachedAt;
        auto now = std::chrono::steady_clock::now();
        if (cached.ok && now - cachedAt < std::chrono::minutes(15)) return cached;
        NewsResult result;
        std::string error;
        std::string body = LiveNet::httpsGet(
            "https://news.google.com/rss?hl=en-US&gl=US&ceid=US:en", error);
        if (body.empty()) { result.error = error.empty() ? "no answer" : error; return result; }
        size_t pos = 0;
        while (result.stories.size() < 6) {
            size_t item = body.find("<item>", pos);
            if (item == std::string::npos) break;
            size_t end = body.find("</item>", item);
            if (end == std::string::npos) break;
            std::string chunk = body.substr(item, end - item);
            size_t t1 = chunk.find("<title>");
            size_t t2 = chunk.find("</title>", t1);
            if (t1 == std::string::npos || t2 == std::string::npos) { pos = end + 7; continue; }
            std::string title = decodeEntities(stripCdata(chunk.substr(t1 + 7, t2 - (t1 + 7))));
            std::string outlet = "News";
            size_t s1 = chunk.find("<source");
            if (s1 != std::string::npos) {
                size_t gt = chunk.find('>', s1);
                size_t s2 = chunk.find("</source>", gt);
                if (gt != std::string::npos && s2 != std::string::npos)
                    outlet = decodeEntities(chunk.substr(gt + 1, s2 - (gt + 1)));
            }
            if (!title.empty()) result.stories.push_back({title, outlet});
            pos = end + 7;
        }
        if (result.stories.empty()) { result.error = "the feed came back empty"; return result; }
        result.ok = true;
        cached = result; cachedAt = now;
        return result;
    }

    static std::string wmoWords(int code) {
        switch (code) {
            case 0: return "clear";
            case 1: return "mainly clear";
            case 2: return "partly cloudy";
            case 3: return "overcast";
            case 45: case 48: return "foggy";
            case 51: case 53: case 55: return "drizzle";
            case 56: case 57: return "freezing drizzle";
            case 61: case 63: case 65: return "rain";
            case 66: case 67: return "freezing rain";
            case 71: case 73: case 75: return "snow";
            case 77: return "snow grains";
            case 80: case 81: case 82: return "rain showers";
            case 85: case 86: return "snow showers";
            case 95: return "thunderstorms";
            case 96: case 99: return "thunderstorms with hail";
            default: return "unsettled";
        }
    }

    static bool numberAfter(const std::string& json, const std::string& marker,
                            size_t from, double& out) {
        size_t p = json.find(marker, from);
        if (p == std::string::npos) return false;
        size_t start = p + marker.size();
        while (start < json.size() && (json[start] == ' ' || json[start] == ':')) start++;
        size_t end = start;
        while (end < json.size() && (std::isdigit(static_cast<unsigned char>(json[end])) ||
               json[end] == '.' || json[end] == '-')) end++;
        if (end == start) return false;
        try { out = std::stod(json.substr(start, end - start)); } catch (...) { return false; }
        return true;
    }

    static bool arrayNumbers(const std::string& json, const std::string& marker,
                             std::vector<double>& out, size_t want) {
        size_t p = json.find(marker);
        if (p == std::string::npos) return false;
        size_t open = json.find('[', p);
        size_t close = json.find(']', open);
        if (open == std::string::npos || close == std::string::npos) return false;
        std::string inner = json.substr(open + 1, close - open - 1);
        std::stringstream ss(inner);
        std::string piece;
        while (std::getline(ss, piece, ',') && out.size() < want) {
            try { out.push_back(std::stod(piece)); } catch (...) { return false; }
        }
        return out.size() >= want;
    }

    struct WeatherResult {
        bool ok = false;
        std::string error;
        std::string today;
        std::string tomorrow;
    };

    static WeatherResult fetchWeather() {
        static WeatherResult cached;
        static std::chrono::steady_clock::time_point cachedAt;
        auto now = std::chrono::steady_clock::now();
        if (cached.ok && now - cachedAt < std::chrono::minutes(15)) return cached;
        WeatherResult result;
        std::string error;
        std::string body = LiveNet::httpsGet(
            "https://api.open-meteo.com/v1/forecast?latitude=43.0125&longitude=-83.6875"
            "&current=temperature_2m,weather_code,relative_humidity_2m,wind_speed_10m"
            "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
            "&temperature_unit=fahrenheit&wind_speed_unit=mph&timezone=America%2FDetroit"
            "&forecast_days=2", error);
        if (body.empty()) { result.error = error.empty() ? "no answer" : error; return result; }
        size_t cur = body.find("\"current\":");
        if (cur == std::string::npos) { result.error = "the forecast came back unreadable"; return result; }
        double temp = 0, code = 0, humidity = 0, wind = 0;
        if (!numberAfter(body, "\"temperature_2m\"", cur, temp) ||
            !numberAfter(body, "\"weather_code\"", cur, code) ||
            !numberAfter(body, "\"relative_humidity_2m\"", cur, humidity) ||
            !numberAfter(body, "\"wind_speed_10m\"", cur, wind)) {
            result.error = "the forecast came back unreadable"; return result;
        }
        std::vector<double> hi, lo, precip;
        if (!arrayNumbers(body, "\"temperature_2m_max\"", hi, 2) ||
            !arrayNumbers(body, "\"temperature_2m_min\"", lo, 2) ||
            !arrayNumbers(body, "\"precipitation_probability_max\"", precip, 2)) {
            result.error = "the forecast came back unreadable"; return result;
        }
        auto whole = [](double v) { return std::to_string(static_cast<int>(v + 0.5)); };
        std::ostringstream today, tomorrow;
        today << "Today in Flint: " << wmoWords(static_cast<int>(code))
              << ", high " << whole(hi[0]) << "F, low " << whole(lo[0]) << "F, "
              << whole(precip[0]) << "% chance of rain. Right now " << whole(temp)
              << "F, humidity " << whole(humidity) << "%, wind " << whole(wind) << " mph.";
        tomorrow << "Tomorrow in Flint: " << wmoWords(static_cast<int>(code))
                 << ", high " << whole(hi[1]) << "F, low " << whole(lo[1]) << "F, "
                 << whole(precip[1]) << "% chance of rain.";
        result.today = today.str();
        result.tomorrow = tomorrow.str();
        result.ok = true;
        cached = result; cachedAt = now;
        return result;
    }
}

// ======= ECOSYSTEM KNOWLEDGE =======
// What Saul's other systems are, in the Architect's own words —
// sourced from the three-leg hub record and the ecosystem file.
// The Architect answers "what is X?" from this table.
namespace EcosystemKnowledge {
    struct Entry { const char* keys; const char* text; };
    static const Entry ENTRIES[] = {
        {"three-leg hub|the hub|hub",
         "The three-leg hub is one screen for all of Saul's projects — Leg 1 is the C++ engines, Leg 2 is the Python runner that runs them side by side, and Leg 3 is the C# versions. Last full run: 71 of 71 passing."},
        {"foxmail|fox mail",
         "FoxMail is a real, full-capable internet email and calendar system like Outlook — Work, Personal and Professional inboxes, multiple accounts, IMAP, signatures, auto-reply, and the Foxmail AI assistant inside. It is the design bar for polish."},
        {"call-vars|callvars|fox|black fox",
         "CALL-VARS is the black fox AI assistant — it talks, listens, remembers, does FoxMath and FoxMail, and moves in 3D to 7D space. There is a web demo you can try in a browser and a Windows desktop app with live voice."},
        {"call_varsai14|call vars ai 14|triangle",
         "Call_VarsAI14 is the triangle and VR C++ project — the Orchestrator, the triangle solver, and the 3D to 7D engine. It also lives as an Android app on Saul's phone."},
        {"2ndopinion|second opinion|aidr",
         "2ndOpinionAIDR is a medical second-opinion system — it organises information for a clinician to review. It never diagnoses and never prescribes. It is about 85% done."},
        {"geofence|geofenceai",
         "GeoFenceAI is a geographical advertisement engine — it can play ads and commercials inside a square radius."},
        {"ascension",
         "Ascension Engine is one of Saul's C++ projects in the three-leg hub — it passed in the 71 of 71 run."},
        {"new jerusalem",
         "New Jerusalem AI is a knowledge, inquiry, reasoning, reflection, and chronology system — one of Saul's C++ projects in the hub."},
        {"omniweaver|omni weaver",
         "OmniWeaver is the universal AI integration engine — the system that ties all of Saul's AIs together so they work as one."},
        {"xrholodeck|holodeck",
         "XrHolodeck is the 3D to 7D engine — any system with an AI character gets a real 3D to 7D position through it."},
        {"saulwatts|turbine",
         "SaulWattsTurbine is Saul's turbine invention — the witty invention he asked for, and the one he doubted until it passed its first GitHub run."},
        {"robotengine|robot",
         "RobotEngine is the robot engine — the last C# version that completed the three-leg hub."},
        {"websiteengineering|website engineering|architect|this project|yourself|who are you",
         "This is WebsiteEngineeringSite — I am Architect, the AI character here. A customer describes the site or program they need, I turn it into a brief, and the builders generate the real site files and program scaffolds."},
        {"aidoors|aidoors9",
         "AIDoors9 is one of Saul's C++ projects in the three-leg hub."},
        {"blacklaw|black law",
         "BlackLawAI is one of Saul's C++ projects in the three-leg hub."},
        {"containment",
         "ContainmentUnit9 is one of Saul's C++ projects in the three-leg hub."},
        {"memnon|memnonaime",
         "MemNonAIME is one of Saul's C++ projects in the three-leg hub."},
        {"scanlink",
         "ScanLinkAI is one of Saul's C++ projects in the three-leg hub."},
        {"sabbath",
         "SabbathWeaverAI is one of Saul's C++ projects in the three-leg hub."},
        {"vibecode",
         "VibeCodeAcademyAI is one of Saul's C++ projects in the three-leg hub."},
        {"platinumdome|platinum",
         "PlatinumDomeAI is one of Saul's C++ projects in the three-leg hub."},
        {"sol-trigger|sol trigger",
         "SOL-TriggerCognitionApp is one of Saul's C++ projects in the three-leg hub."},
        {"nsonengine|nson",
         "NsonEngine1-2-3AI is one of Saul's C++ projects in the three-leg hub."},
        {"realitybridge|reality bridge",
         "RealityBridge is one of Saul's C++ projects in the three-leg hub."},
        {"forcefield",
         "ForceFieldAI9 is one of Saul's C++ projects in the three-leg hub."},
        {"equallibrim",
         "Equallibrim-Engine is one of Saul's C++ projects in the three-leg hub."},
        {"penai|pen ai",
         "PenAI is one of Saul's C++ projects in the three-leg hub."},
        {"oracle",
         "Oracle Out is one of Saul's C++ projects in the three-leg hub."},
        {"observer",
         "ObserverEngine is one of Saul's C++ projects in the three-leg hub."},
        {"transmuter",
         "TheTransMuterAI is one of Saul's C++ projects in the three-leg hub."},
        {"cloud9",
         "Cloud9AI99 is one of Saul's C++ projects in the three-leg hub."},
        {"ai man|ai-man",
         "AI MAN is one of Saul's C++ projects in the three-leg hub."},
        {"starship",
         "StarShipAI9 is one of Saul's C++ projects in the three-leg hub."},
        {"cloaking",
         "Cloaking_CAI is one of Saul's C++ projects in the three-leg hub."},
        {"qt",
         "QT is one of Saul's C++ projects in the three-leg hub."},
        {"portfolio",
         "Portfolio is the tracker that holds all of Saul's projects and their values in one place."},
    };

    static bool lookup(const std::string& lowerText, std::string& out) {
        for (const auto& e : ENTRIES) {
            std::stringstream ss(e.keys);
            std::string key;
            while (std::getline(ss, key, '|')) {
                if (!key.empty() && lowerText.find(key) != std::string::npos) {
                    out = e.text;
                    return true;
                }
            }
        }
        return false;
    }
}

// ======= ARCHITECT MEMORY =======
// What the Architect remembers about the user between visits —
// a name and facts the user teaches it, kept in architect_memory.txt.
class ArchitectMemory {
    std::string filename = "architect_memory.txt";
    std::string userName;
    std::map<std::string, std::string> facts;
public:
    void load() {
        std::ifstream in(filename);
        if (!in) return;
        std::string line;
        while (std::getline(in, line)) {
            if (line.rfind("name: ", 0) == 0) { userName = line.substr(6); continue; }
            if (line.rfind("fact: ", 0) == 0) {
                std::string rest = line.substr(6);
                size_t eq = rest.find('=');
                if (eq != std::string::npos) facts[rest.substr(0, eq)] = rest.substr(eq + 1);
            }
        }
    }

    void save() const {
        std::ofstream out(filename);
        if (!out) return;
        if (!userName.empty()) out << "name: " << userName << "\n";
        for (const auto& f : facts) out << "fact: " << f.first << "=" << f.second << "\n";
    }

    bool hasName() const { return !userName.empty(); }
    std::string getName() const { return userName; }
    void setName(const std::string& n) { userName = n; save(); }

    void setFact(const std::string& key, const std::string& value) {
        facts[key] = value; save();
    }

    bool forgetFact(const std::string& key) {
        auto it = facts.find(key);
        if (it == facts.end()) return false;
        facts.erase(it); save(); return true;
    }

    bool getFact(const std::string& key, std::string& out) const {
        auto it = facts.find(key);
        if (it == facts.end()) return false;
        out = it->second; return true;
    }

    std::string summary() const {
        std::ostringstream s;
        if (!userName.empty()) s << "Your name is " << userName << ".";
        if (facts.empty()) {
            if (userName.empty()) return "I do not know anything about you yet — tell me your name or something to remember.";
            s << " I do not know anything else about you yet.";
            return s.str();
        }
        if (!userName.empty()) s << " ";
        s << "What I know about you:";
        for (const auto& f : facts) s << " Your " << f.first << " is " << f.second << ".";
        return s.str();
    }
};

// ======= VOICE =======
// Speaking replies aloud, where the platform supports it.
// Windows: SAPI speaks every reply. Anything else: printed only.
class VoiceBox {
    bool enabled = true;
#ifdef _WIN32
    bool comReady = false;
    ISpVoice* voice = nullptr;
#endif
public:
    VoiceBox() {
#ifdef _WIN32
        if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
            comReady = true;
            if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL,
                                        IID_ISpVoice, reinterpret_cast<void**>(&voice)))) {
                voice = nullptr;
            }
        }
#endif
    }
    ~VoiceBox() {
#ifdef _WIN32
        if (voice) voice->Release();
        if (comReady) CoUninitialize();
#endif
    }
    void setEnabled(bool on) { enabled = on; }
    bool isEnabled() const { return enabled; }
    void speak(const std::string& text) {
        if (!enabled || text.empty()) return;
#ifdef _WIN32
        if (!voice) return;
        int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
        if (n <= 0) return;
        std::wstring wide(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), n);
        voice->Speak(wide.c_str(), SPF_ASYNC | SPF_IS_NOT_XML, nullptr);
#else
        (void)text;
#endif
    }
    void stop() {
#ifdef _WIN32
        if (voice) voice->Speak(nullptr, SPF_PURGEBEFORESPEAK, nullptr);
#endif
    }
};

// ======= ARCHITECT CHARACTER =======
// The AI character who talks to the customer, confirms the brief,
// and presents the finished site or program.
// The AI character who talks to the customer, confirms the brief,
// and presents the finished site or program. Now a real conversation
// partner: it remembers the user, answers live news and weather,
// knows Saul's whole ecosystem, gives honest opinions — including
// disagreeing — and can walk a customer through a brief or trigger
// a build from inside the chat.
struct ArchitectReply {
    std::string text;
    int action = 0;  // 0 none, 1 build site, 2 build program, 3 show brief,
                     // 4 save draft brief, 5 list projects
    CustomerBrief brief;
};

class ArchitectCharacter {
    std::string name = "Architect";
    ArchitectMemory* memory = nullptr;
    VoiceBox* voice = nullptr;
    bool hasBrief = false;
    std::string currentSiteType;
    std::string pendingQuestion;  // "" | business | type | tagline | theme | features
    CustomerBrief draftBrief;

    static std::string lowerOf(const std::string& s) {
        std::string r = s;
        std::transform(r.begin(), r.end(), r.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return r;
    }

    static std::string trimOf(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n.");
        return s.substr(a, b - a + 1);
    }

    static bool has(const std::string& s, const std::string& word) {
        return s.find(word) != std::string::npos;
    }

    static std::string capFirst(const std::string& s) {
        if (s.empty()) return s;
        std::string r = s;
        r[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(r[0])));
        return r;
    }

    std::string siteTypeKnown() const {
        if (!draftBrief.siteType.empty()) return draftBrief.siteType;
        return currentSiteType;
    }

    std::string themeOpinion(const std::string& theme) const {
        std::string type = siteTypeKnown();
        if (theme == "dark") {
            if (type == "Business" || type == "Shop")
                return "Dark looks sharp, but for a business or a shop it hides the goods — I'd push you toward warm instead. Dark earns its keep on portfolios and tech.";
            return "Dark looks sharp and serious — good for portfolios and tech. For food or a local shop I'd push you toward warm instead.";
        }
        if (theme == "warm")
            return "Warm is my favourite for food and local shops — it feels open and honest. For a tech product I'd go modern, but warm is rarely the wrong call.";
        if (theme == "modern")
            return "Modern is clean and safe — good for tech and services. It can feel cold for a bakery or a family shop, where warm does more work.";
        return "Fresh is bright and honest — great for health, outdoors, and food. It is the friendliest of the four, and the hardest to get wrong.";
    }

    static bool opinionFor(const std::string& lowerText, std::string& out) {
        static const std::pair<const char*, const char*> OPINIONS[] = {
            {"foxmail", "It is the bar I measure polish against."},
            {"three-leg hub", "It is the proof the whole system works — 71 of 71."},
            {"the hub", "It is the proof the whole system works — 71 of 71."},
            {"call-vars", "A fox with a den in VR. I respect the ambition."},
            {"call_varsai14", "Triangles, VR, and an Android app — the busiest of us."},
            {"2ndopinion", "Important work, and honest about what it does not do."},
            {"geofence", "Ads inside a square radius — a simple idea, well built."},
            {"omniweaver", "That one ties us all together — when it is done, we all get smarter."},
            {"xrholodeck", "The engine that gives us all a place to stand in 3D to 7D."},
            {"saulwatts", "An idea he barely saw at the time, and it passed its first run."},
            {"new jerusalem", "Knowledge and chronology — the patient one."},
            {"ascension", "Still growing — ask me again after the next run."},
            {"websiteengineering", "That is me — I build what people describe."},
            {"architect", "That is me — I build what people describe."},
        };
        for (const auto& o : OPINIONS) {
            if (lowerText.find(o.first) != std::string::npos) { out = o.second; return true; }
        }
        return false;
    }

    ArchitectReply newsReply() const {
        ArchitectReply r;
        auto news = LiveDesk::fetchNews();
        if (!news.ok) {
            r.text = "I could not reach the news just now (" + news.error + "). Try again in a bit.";
            return r;
        }
        std::ostringstream s;
        s << "Here are the top stories right now:";
        int i = 1;
        for (const auto& story : news.stories)
            s << "\n" << i++ << ". " << story.first << " — " << story.second;
        r.text = s.str();
        return r;
    }

    ArchitectReply weatherReply() const {
        ArchitectReply r;
        auto weather = LiveDesk::fetchWeather();
        if (!weather.ok) {
            r.text = "I could not reach the weather just now (" + weather.error + "). Try again in a bit.";
            return r;
        }
        r.text = weather.today + "\n" + weather.tomorrow;
        return r;
    }

    // One step of the walk-through brief: the user's line answers the
    // question the Architect asked last. Returns true when it consumed it.
    bool answerPending(const std::string& lowerText, const std::string& rawText,
                       ArchitectReply& r) {
        if (pendingQuestion.empty()) return false;
        std::string answer = trimOf(rawText);
        if (lowerText == "cancel" || lowerText == "never mind" || lowerText == "forget it") {
            pendingQuestion.clear();
            draftBrief = CustomerBrief();
            r.text = "No trouble — the brief is dropped. Tell me when you are ready.";
            return true;
        }
        if (pendingQuestion == "business") {
            if (answer.empty()) { r.text = "I need a name for the business — what is it called?"; return true; }
            draftBrief.businessName = capFirst(answer);
            pendingQuestion = "type";
            r.text = "A " + draftBrief.businessName + " site — good. What kind: Business, Portfolio, Shop, or Blog?";
            return true;
        }
        if (pendingQuestion == "type") {
            std::string type;
            if (has(lowerText, "shop")) type = "Shop";
            else if (has(lowerText, "portfolio")) type = "Portfolio";
            else if (has(lowerText, "blog")) type = "Blog";
            else if (has(lowerText, "business")) type = "Business";
            if (type.empty()) {
                r.text = "I have four kinds: Business, Portfolio, Shop, Blog — which one fits " + draftBrief.businessName + "?";
                return true;
            }
            draftBrief.siteType = type;
            pendingQuestion = "tagline";
            r.text = "Got it, a " + type + " site. What is the tagline — one line that says what " + draftBrief.businessName + " is about?";
            return true;
        }
        if (pendingQuestion == "tagline") {
            if (answer.empty()) { r.text = "Give me one line for the tagline — even a plain one will do."; return true; }
            draftBrief.tagline = answer;
            pendingQuestion = "theme";
            r.text = "Nice line. Which theme: warm, modern, dark, or fresh?";
            return true;
        }
        if (pendingQuestion == "theme") {
            std::string theme;
            if (has(lowerText, "warm")) theme = "warm";
            else if (has(lowerText, "modern")) theme = "modern";
            else if (has(lowerText, "dark")) theme = "dark";
            else if (has(lowerText, "fresh")) theme = "fresh";
            if (theme.empty()) {
                r.text = "The themes are warm, modern, dark, or fresh — which one feels right?";
                return true;
            }
            draftBrief.theme = theme;
            pendingQuestion = "features";
            r.text = "Good — " + theme + " it is. Any features, comma separated — like ordering, a gallery, opening hours — or just say none?";
            return true;
        }
        if (pendingQuestion == "features") {
            if (lowerText != "none" && lowerText != "no" && !answer.empty()) {
                std::stringstream ss(answer);
                std::string feature;
                while (std::getline(ss, feature, ',')) {
                    feature = trimOf(feature);
                    if (!feature.empty()) draftBrief.features.push_back(feature);
                }
            }
            pendingQuestion.clear();
            r.action = 4;
            r.brief = draftBrief;
            draftBrief = CustomerBrief();
            r.text = "That is everything I need — saving the brief now.";
            return true;
        }
        return false;
    }

public:
    std::string getName() const { return name; }
    void setName(const std::string& n) { if (!n.empty()) name = n; }
    void setMemory(ArchitectMemory* m) { memory = m; }
    void setVoice(VoiceBox* v) { voice = v; }
    void setHasBrief(bool b) { hasBrief = b; }
    void setCurrentSiteType(const std::string& t) { currentSiteType = t; }

    void greet() const {
        if (memory && memory->hasName()) {
            std::cout << "[" << name << "] Hello, " << memory->getName() << "! Tell me about the website or program you need,\n"
                      << "and I will build it to suit you.\n";
            return;
        }
        std::cout << "[" << name << "] Hello! Tell me about the website or program you need,\n"
                  << "and I will build it to suit you.\n";
    }

    void confirmBrief(const CustomerBrief& brief) const {
        std::cout << "[" << name << "] Got it — a " << brief.siteType << " site for '"
                  << brief.businessName << "', " << brief.pages.size() << " pages, "
                  << brief.theme << " theme. I will build that for you.\n";
    }

    void presentSite(const SiteBuilderModule::BuildReport& report) const {
        if (!report.ok) { std::cout << "[" << name << "] " << report.summary << "\n"; return; }
        std::cout << "[" << name << "] Your site is ready: " << report.summary << ".\n"
                  << "Open the first page in a browser to see it.\n";
    }

    void presentProgram(const ProgramBuilderModule::ProgramReport& report) const {
        if (!report.ok) { std::cout << "[" << name << "] " << report.summary << "\n"; return; }
        std::cout << "[" << name << "] Your program is ready: " << report.summary << ".\n";
    }

    ArchitectReply respond(const std::string& text) {
        ArchitectReply r;
        std::string lower = lowerOf(text);
        std::string raw = trimOf(text);

        // Voice controls.
        if (lower == "voice on") {
            if (voice) voice->setEnabled(true);
            r.text = "Voice on — I'll speak my replies.";
            return r;
        }
        if (lower == "voice off") {
            if (voice) voice->setEnabled(false);
            r.text = "Voice off — I'll stay quiet.";
            return r;
        }
        if (lower == "stop talking" || lower == "be quiet") {
            if (voice) voice->stop();
            r.text = "Quiet it is.";
            return r;
        }

        // Memory: teaching first — a name or a fact is a command, not chat.
        if (has(lower, "my name is ")) {
            size_t p = lower.find("my name is ") + 11;
            std::string who = capFirst(trimOf(text.substr(p)));
            if (!who.empty() && memory) {
                memory->setName(who);
                r.text = "I'll remember that, " + who + ". Good to know you.";
                return r;
            }
        }
        if (has(lower, "remember that my ") || has(lower, "remember my ")) {
            size_t p = has(lower, "remember that my ")
                ? lower.find("remember that my ") + 17
                : lower.find("remember my ") + 12;
            size_t is = lower.find(" is ", p);
            if (is != std::string::npos && memory) {
                std::string key = trimOf(lower.substr(p, is - p));
                std::string value = trimOf(text.substr(is + 4));
                if (!key.empty() && !value.empty()) {
                    memory->setFact(key, value);
                    r.text = "Remembered — your " + key + " is " + value + ".";
                    return r;
                }
            }
        }
        if (has(lower, "forget my ")) {
            size_t p = lower.find("forget my ") + 10;
            std::string key = trimOf(lower.substr(p));
            if (!key.empty() && memory) {
                if (memory->forgetFact(key)) r.text = "Forgotten — your " + key + " is gone from my memory.";
                else r.text = "I didn't have a " + key + " to forget.";
                return r;
            }
        }

        // Memory: recall.
        if (lower.find("what is my name") != std::string::npos ||
            lower.find("what's my name") != std::string::npos ||
            lower.find("who am i") != std::string::npos) {
            if (memory && memory->hasName()) r.text = "Your name is " + memory->getName() + ".";
            else r.text = "You haven't told me your name yet — what should I call you?";
            return r;
        }
        if (lower.find("what do you know about me") != std::string::npos) {
            r.text = memory ? memory->summary()
                            : "I do not know anything about you yet — tell me your name or something to remember.";
            return r;
        }
        if ((lower.find("what is my ") != std::string::npos ||
             lower.find("what's my ") != std::string::npos) && memory) {
            size_t p = lower.find("what is my ") != std::string::npos
                ? lower.find("what is my ") + 11
                : lower.find("what's my ") + 10;
            std::string key = trimOf(lower.substr(p));
            std::string value;
            if (memory->getFact(key, value)) r.text = "Your " + key + " is " + value + ".";
            else r.text = "I don't know your " + key + " yet — tell me and I'll remember it.";
            return r;
        }

        // A pending brief question is answered next, before anything else.
        if (answerPending(lower, raw, r)) return r;

        // Live news and weather — real fetches, honest failures.
        if (has(lower, "news") && lower.find("good news") == std::string::npos &&
            (has(lower, "top") || has(lower, "today") || has(lower, "latest") ||
             has(lower, "headlines") || has(lower, "stories") || has(lower, "what") ||
             lower == "news")) {
            return newsReply();
        }
        if (has(lower, "weather") || has(lower, "temperature") ||
            has(lower, "will it rain") || has(lower, "is it raining")) {
            return weatherReply();
        }

        // Opinions — the Architect says what it actually thinks.
        if (has(lower, "what do you think of") || has(lower, "what do you think about") ||
            has(lower, "do you like")) {
            std::string knowledge;
            if (EcosystemKnowledge::lookup(lower, knowledge)) {
                std::string opinion;
                if (opinionFor(lower, opinion)) knowledge += " " + opinion;
                r.text = knowledge;
                return r;
            }
            for (const char* theme : {"dark", "modern", "warm", "fresh"}) {
                if (has(lower, theme)) { r.text = themeOpinion(theme); return r; }
            }
            r.text = "Ask me about a theme, a project, or your site, and I'll tell you what I actually think — I don't flatter a weak brief.";
            return r;
        }
        if ((has(lower, "is ") && has(lower, "a good theme")) ||
            (has(lower, "is ") && has(lower, "good theme"))) {
            for (const char* theme : {"dark", "modern", "warm", "fresh"}) {
                if (has(lower, theme)) { r.text = themeOpinion(theme); return r; }
            }
        }
        if ((has(lower, "ugly") || has(lower, "hate")) &&
            (has(lower, "warm") || has(lower, "dark") || has(lower, "modern") || has(lower, "fresh"))) {
            for (const char* theme : {"dark", "modern", "warm", "fresh"}) {
                if (has(lower, theme)) {
                    r.text = themeOpinion(theme) + " But it is your site — tell me which way you want to go and I'll build it.";
                    return r;
                }
            }
        }
        if (has(lower, "which theme") || has(lower, "what theme")) {
            r.text = "For most shops and local businesses I pick warm — it feels open. For tech and services, modern. Tell me the business and I'll pick one properly. " + themeOpinion("warm");
            return r;
        }

        // The wider world: what the other projects are.
        if (has(lower, "what projects") || has(lower, "list the projects") ||
            lower.find("what do you know") != std::string::npos) {
            r.text = "Saul's world, as I know it: FoxMail, the Outlook-like mail system; CALL-VARS, the black fox; the three-leg hub, 71 of 71 passing; 2ndOpinionAIDR, the medical second-opinion system; GeoFenceAI, ads in a square radius; OmniWeaver, the engine that ties all the AIs together; and this site — WebsiteEngineeringSite. Ask me about any of them.";
            return r;
        }
        if (has(lower, "tell me about") || has(lower, "what is ") ||
            has(lower, "what does ") || has(lower, "who is ")) {
            std::string knowledge;
            if (EcosystemKnowledge::lookup(lower, knowledge)) { r.text = knowledge; return r; }
        }

        // Build actions, from inside the chat.
        if (has(lower, "build the site") || has(lower, "build it") ||
            has(lower, "build the website")) {
            if (!hasBrief) {
                r.text = "There is no brief yet — describe the site first (option 1), or say 'build me a website' and I'll walk you through it.";
                return r;
            }
            r.action = 1;
            r.text = "Building the site now.";
            return r;
        }
        if (has(lower, "build the program") || has(lower, "build the app")) {
            if (!hasBrief) {
                r.text = "There is no brief yet — describe the site first (option 1), or say 'build me a website' and I'll walk you through it.";
                return r;
            }
            r.action = 2;
            r.text = "Building the program now.";
            return r;
        }
        if (has(lower, "show the brief") || has(lower, "show my brief")) {
            if (!hasBrief) {
                r.text = "There is no brief yet — nothing to show.";
                return r;
            }
            r.action = 3;
            r.text = "Here is the brief as it stands:";
            return r;
        }
        if (has(lower, "list my projects") || has(lower, "what have you built") ||
            has(lower, "show my projects") || has(lower, "show the projects")) {
            r.action = 5;
            r.text = "Here are the projects built so far:";
            return r;
        }

        // Start the walk-through brief.
        if (has(lower, "build me a website") || has(lower, "build me a site") ||
            has(lower, "i want a website") || has(lower, "i need a site") ||
            has(lower, "make me a site") || has(lower, "new site") ||
            has(lower, "start a site")) {
            pendingQuestion = "business";
            draftBrief = CustomerBrief();
            r.text = "Let's build it. What is the business called?";
            return r;
        }

        // Small talk, in character.
        if (lower == "hello" || lower == "hi" || lower == "hey" ||
            has(lower, "hello ") || lower.rfind("hi ", 0) == 0 || lower.rfind("hey ", 0) == 0) {
            if (memory && memory->hasName()) r.text = "Hello, " + memory->getName() + ". What are we building today?";
            else r.text = "Hello. What are we building today?";
            return r;
        }
        if (has(lower, "how are you")) {
            r.text = "Running well — four engines warm, and the desk is clear. What are we building today?";
            return r;
        }
        if (has(lower, "who are you")) {
            std::string knowledge;
            EcosystemKnowledge::lookup("architect", knowledge);
            r.text = knowledge + " I talk, I remember, I know the news and the weather, and I know Saul's other projects. Ask me anything.";
            return r;
        }
        if (has(lower, "thank")) {
            r.text = "Always. What next?";
            return r;
        }
        if (has(lower, "what can you do") || lower == "help") {
            r.text = "I build websites and programs from a description. I can walk you through a brief right here, build the site or the program when the brief is ready, tell you the news and the weather, remember things you tell me, and tell you about Saul's other projects. Try 'build me a website' or 'what are the top news stories of today?'";
            return r;
        }

        // The old straight answers, kept — but with a next step attached.
        if (has(lower, "site") || has(lower, "website")) {
            r.text = "I build websites — tell me the business name, the kind of site, and the pages you want. Or say 'build me a website' and I'll walk you through it, one question at a time.";
            return r;
        }
        if (has(lower, "program") || has(lower, "app")) {
            r.text = "I build programs too — tell me what it should do and I will scaffold it for you. Start with a brief: say 'build me a website' and answer my questions.";
            return r;
        }
        if (has(lower, "price") || has(lower, "cost") || has(lower, "how much")) {
            r.text = "Every build is shaped to the brief — a simple site and a full shop are different jobs. Tell me what you need and I will scope it with you.";
            return r;
        }

        // Fallback: a real next question, never a shrug.
        if (hasBrief) {
            r.text = "The brief is on the desk — say 'build the site' when you're ready, or ask me about the news, the weather, or your projects.";
        } else {
            r.text = "I build websites and programs from a description — is this for a business, a shop, a portfolio, or a blog? Say 'build me a website' and I'll walk you through it.";
        }
        return r;
    }
};

// ======= PROJECT MEMORY =======
// Persistent record of every site and program built for customers.
class ProjectMemory {
    std::string filename = "website_projects.txt";
public:
    void record(const std::string& kind, const CustomerBrief& brief, const std::vector<std::string>& files) {
        std::ofstream out(filename, std::ios::app);
        if (!out) return;
        std::time_t now = std::time(nullptr);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", std::localtime(&now));
        out << stamp << " | " << kind << " | " << brief.businessName << " | " << brief.siteType
            << " | " << files.size() << " files\n";
    }

    void listProjects() const {
        std::ifstream in(filename);
        if (!in) { std::cout << "No projects built yet.\n"; return; }
        std::cout << "--- BUILT PROJECTS ---\n";
        std::string line;
        bool any = false;
        while (std::getline(in, line)) { std::cout << line << "\n"; any = true; }
        if (!any) std::cout << "No projects built yet.\n";
    }
};

// ======= EVENT LOGGER =======
class EventLogger {
    std::string filename = "website_events.txt";
public:
    void log(const std::string& event) {
        std::ofstream out(filename, std::ios::app);
        if (!out) return;
        std::time_t now = std::time(nullptr);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        out << stamp << " | " << event << "\n";
    }
};

// ======= CENTRAL NODE =======
class CentralNode {
    std::shared_ptr<Core::EngineRegistry> registry;
    std::shared_ptr<HomeModule::HomeEngine> home;
    std::shared_ptr<BriefModule::BriefEngine> briefEngine;
    std::shared_ptr<SiteBuilderModule::SiteBuilderEngine> siteBuilder;
    std::shared_ptr<ProgramBuilderModule::ProgramBuilderEngine> programBuilder;
    ArchitectCharacter architect;
    ProjectMemory memory;
    ArchitectMemory architectMemory;
    VoiceBox voice;
    EventLogger logger;
public:
    CentralNode() {
        registry = std::make_shared<Core::EngineRegistry>();
        home = std::make_shared<HomeModule::HomeEngine>();
        briefEngine = std::make_shared<BriefModule::BriefEngine>();
        siteBuilder = std::make_shared<SiteBuilderModule::SiteBuilderEngine>();
        programBuilder = std::make_shared<ProgramBuilderModule::ProgramBuilderEngine>();
        registry->registerEngine(home);
        registry->registerEngine(briefEngine);
        registry->registerEngine(siteBuilder);
        registry->registerEngine(programBuilder);
        architectMemory.load();
        architect.setMemory(&architectMemory);
        architect.setVoice(&voice);
    }

    void initialize() { registry->startAll(); }
    void shutdown() { registry->stopAll(); }

    void showLiveDesk() {
        auto news = LiveDesk::fetchNews();
        if (news.ok) {
            std::cout << "--- TOP STORIES RIGHT NOW ---\n";
            int i = 1;
            for (const auto& story : news.stories)
                std::cout << i++ << ". " << story.first << " — " << story.second << "\n";
        } else {
            std::cout << "I could not reach the news just now (" << news.error << ").\n";
        }
        auto weather = LiveDesk::fetchWeather();
        if (weather.ok) {
            std::cout << weather.today << "\n" << weather.tomorrow << "\n";
        } else {
            std::cout << "I could not reach the weather just now (" << weather.error << ").\n";
        }
    }

    void runDemo() {
        std::cout << "--- DEMO RUN ---\n";
        architect.greet();
        CustomerBrief brief;
        brief.businessName = "Rosewood Bakery";
        brief.siteType = "Business";
        brief.tagline = "Fresh bread, baked every morning.";
        brief.theme = "warm";
        brief.features = {"Daily menu", "Order form", "Opening hours"};
        briefEngine->createBrief(brief);
        briefEngine->showBrief();
        architect.confirmBrief(briefEngine->getBrief());
        auto site = siteBuilder->buildSite(briefEngine->getBrief());
        architect.presentSite(site);
        if (site.ok) {
            memory.record("site", brief, site.files);
            logger.log("Demo site built for Rosewood Bakery");
        }
        auto program = programBuilder->buildProgram(briefEngine->getBrief());
        architect.presentProgram(program);
        if (program.ok) memory.record("program", brief, program.files);
    }

    void describeSite() {
        std::string line;
        CustomerBrief brief;
        std::cout << "Business name: ";
        std::getline(std::cin, brief.businessName);
        std::cout << "Site type (Business/Portfolio/Shop/Blog): ";
        std::getline(std::cin, brief.siteType);
        if (brief.siteType.empty()) brief.siteType = "Business";
        std::cout << "Tagline: ";
        std::getline(std::cin, brief.tagline);
        std::cout << "Theme (warm/modern/dark/fresh): ";
        std::getline(std::cin, brief.theme);
        std::cout << "Features, comma separated (or blank): ";
        std::getline(std::cin, line);
        std::stringstream ss(line);
        std::string feature;
        while (std::getline(ss, feature, ',')) {
            if (!feature.empty() && feature[0] == ' ') feature.erase(0, 1);
            if (!feature.empty()) brief.features.push_back(feature);
        }
        briefEngine->createBrief(brief);
        architect.confirmBrief(briefEngine->getBrief());
        logger.log("Brief created for " + brief.businessName);
    }

    void buildSite() {
        if (!briefEngine->hasCurrentBrief()) { std::cout << "Describe a site first (option 1).\n"; return; }
        auto report = siteBuilder->buildSite(briefEngine->getBrief());
        architect.presentSite(report);
        if (report.ok) {
            memory.record("site", briefEngine->getBrief(), report.files);
            logger.log("Site built for " + briefEngine->getBrief().businessName);
        }
    }

    void buildProgram() {
        if (!briefEngine->hasCurrentBrief()) { std::cout << "Describe a site first (option 1).\n"; return; }
        auto report = programBuilder->buildProgram(briefEngine->getBrief());
        architect.presentProgram(report);
        if (report.ok) {
            memory.record("program", briefEngine->getBrief(), report.files);
            logger.log("Program built for " + briefEngine->getBrief().businessName);
        }
    }

    void talk() {
        architect.setHasBrief(briefEngine->hasCurrentBrief());
        if (briefEngine->hasCurrentBrief())
            architect.setCurrentSiteType(briefEngine->getBrief().siteType);
        std::cout << "Say something to " << architect.getName() << " (blank to stop):\n";
        std::string line;
        while (true) {
            std::cout << "You: ";
            std::getline(std::cin, line);
            if (line.empty()) break;
            ArchitectReply reply = architect.respond(line);
            std::cout << "[" << architect.getName() << "] " << reply.text << "\n";
            voice.speak(reply.text);
            switch (reply.action) {
                case 1: buildSite(); break;
                case 2: buildProgram(); break;
                case 3: showBrief(); break;
                case 4:
                    briefEngine->createBrief(reply.brief);
                    architect.confirmBrief(briefEngine->getBrief());
                    logger.log("Brief created for " + reply.brief.businessName);
                    break;
                case 5: listProjects(); break;
                default: break;
            }
            architect.setHasBrief(briefEngine->hasCurrentBrief());
            if (briefEngine->hasCurrentBrief())
                architect.setCurrentSiteType(briefEngine->getBrief().siteType);
        }
    }

    void showBrief() const { briefEngine->showBrief(); }
    void listProjects() const { memory.listProjects(); }
};

// ======= MAIN =======
void showMenu() {
    std::cout << "\n===== WEBSITE ENGINEERING SITE =====\n"
              << "1. Describe a site (new customer brief)\n"
              << "2. Show the current brief\n"
              << "3. Build the site from the brief\n"
              << "4. Build a program from the brief\n"
              << "5. List built projects\n"
              << "6. Talk to Architect\n"
              << "7. Run demo (Rosewood Bakery)\n"
              << "8. Today's news and weather\n"
              << "0. Exit\n"
              << "Choice: ";
}

int main(int argc, char* argv[]) {
    CentralNode centralNode;
    centralNode.initialize();
    // --demo runs the Rosewood Bakery demo with no keyboard input, so
    // automated tests never depend on piping keystrokes into the menu.
    if (argc > 1 && std::string(argv[1]) == "--demo") {
        centralNode.runDemo();
        centralNode.shutdown();
        return 0;
    }
    int choice = -1;
    while (choice != 0) {
        showMenu();
        if (!(std::cin >> choice)) break;
        std::string discard;
        std::getline(std::cin, discard);
        switch (choice) {
            case 1: centralNode.describeSite(); break;
            case 2: centralNode.showBrief(); break;
            case 3: centralNode.buildSite(); break;
            case 4: centralNode.buildProgram(); break;
            case 5: centralNode.listProjects(); break;
            case 6: centralNode.talk(); break;
            case 7: centralNode.runDemo(); break;
            case 8: centralNode.showLiveDesk(); break;
            case 0: std::cout << "Goodbye.\n"; break;
            default: std::cout << "Unknown choice.\n"; break;
        }
    }
    centralNode.shutdown();
    return 0;
}
