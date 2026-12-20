// main.cpp - Minecraft C++ Launcher

#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdlib>
#include <regex>
#include <windows.h>
#include <wininet.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <wincrypt.h>
#include <thread>
#include <chrono>
#include <algorithm>
#include <ctime>
#include <functional>
#include <atomic>
#include <mutex>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "advapi32.lib")

namespace fs = std::filesystem;

const std::string BASE_DIR = ".minecraft";
const std::string VERSIONS_DIR = BASE_DIR + "/versions";
const std::string LIBRARIES_DIR = BASE_DIR + "/libraries";
const std::string ASSETS_DIR = BASE_DIR + "/assets";
const std::string CONFIG_FILE = "launcher_config.txt";
const std::string USER_CONFIG_FILE = "user.json";
const std::string VERSION_MANIFEST_URL = "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";
const std::string MODRINTH_API_BASE = "https://api.modrinth.com/v2";
const std::string FEEDBACK_CONFIG = "feedback.txt";

// ===== Microsoft 正版登录 (OAuth 设备代码流程) =====
// 应用受支持的帐户类型为「个人 Microsoft 帐户用户」，使用 /consumers/ 端点。
const std::string MS_CLIENT_ID = "365e07b7-d41c-47f9-a7df-a369640ae5d5";
const std::string MS_DEVICECODE_URL = "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode";
const std::string MS_TOKEN_URL = "https://login.microsoftonline.com/consumers/oauth2/v2.0/token";
const std::string XBOX_USER_AUTH_URL = "https://user.auth.xboxlive.com/user/authenticate";
const std::string XSTS_AUTH_URL = "https://xsts.auth.xboxlive.com/xsts/authorize";
const std::string MC_LOGIN_URL = "https://api.minecraftservices.com/authentication/login_with_xbox";
const std::string MC_PROFILE_URL = "https://api.minecraftservices.com/minecraft/profile";

const int COLOR_DEFAULT = 7;
const int COLOR_GREEN = 10;
const int COLOR_RED = 12;
const int COLOR_YELLOW = 14;
const int COLOR_CYAN = 11;

struct GameVersion {
    std::string version;
    std::string jarPath;
    std::string minMemory = "";
    std::string maxMemory = "";
    std::string javaPath = "java";
    bool useOptimization = false;
    std::string additionalJvmArgs = "";
    std::string mainClass;
    std::string assetIndex;
};

struct User {
    std::string name;
    std::string uuid;
    std::string type;          // "offline" 或 "msa" (正版)
    std::string accessToken;   // Minecraft access token (正版)
    std::string refreshToken;  // Microsoft refresh token (用于刷新)
};

struct ModrinthDependency {
    std::string projectId;
    std::string dependencyType;
};

struct ModrinthProject {
    std::string projectId;
    std::string slug;
    std::string title;
    std::string description;
    std::string author;
    std::vector<std::string> versions;
    std::vector<std::string> categories;
    int downloads;
};

struct ModrinthVersion {
    std::string versionNumber;
    std::vector<std::string> gameVersions;
    std::vector<std::string> loaders;
    std::string downloadUrl;
    std::string filename;
    std::vector<ModrinthDependency> dependencies;
};

std::map<std::string, GameVersion> games;
std::map<std::string, std::string> options;
std::vector<User> g_users;
User g_currentUser;
std::string g_javaPath = "java";
int g_javaVersion = 0;

void setConsoleColor(int color);
void resetConsoleColor();
void clearScreen();
void showSeparator();
void showTitle(const std::string& title);
void showSuccess(const std::string& message);
void showError(const std::string& message);
void showInfo(const std::string& message);
void showDebug(const std::string& message);

bool directoryExists(const std::string& path);
bool createDirectory(const std::string& path);
bool removeDirectory(const std::string& path);
bool fileExists(const std::string& path);
std::string detectJavaPath();
std::string formatFileSize(DWORD size);
void createDirectories();

std::string downloadToString(const std::string& url);
bool downloadFileSilent(const std::string& url, const std::string& outputPath);
std::string getVersionManifest();
std::string getVersionInfo(const std::string& version);

void loadConfigs();
void saveConfigs();
void loadOptions();      // 添加
void saveOptions();      // 添加

void loadUsers();
void saveUsers();
std::string generateUUID(const std::string& username);
void registerUser();
void switchUser();
void deleteUser();
void microsoftLogin();
bool refreshMicrosoftLogin(User& user);

void installGame();
void startGame();
void deleteGame();
void configureVersion();
void configureStartupOptions();

void installLauncher();
void installMod();
void listMods();

void sendFeedback();
void about();
void listInstalledGames();  // 添加

std::string gbkToUtf8(const std::string& gbkStr);
std::string urlEncode(const std::string& str);
std::string replaceArg(const std::string& str, const std::string& from, const std::string& to);
std::vector<ModrinthProject> searchModrinth(const std::string& query);
std::vector<ModrinthVersion> getModrinthVersions(const std::string& projectId);
void downloadModWithDependencies(const std::string& projectId, const std::string& versionNumber,
    const std::string& modsDir, const std::string& mcVersion,
    std::vector<std::string>& downloaded);
void downloadModFromModrinth(const std::string& projectId, const std::string& mcVersion, const std::string& modsDir);
void downloadMod();

void showMenu();

void setConsoleColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void resetConsoleColor() { 
    setConsoleColor(COLOR_DEFAULT); 
}

void clearScreen() { system("cls"); }

void showSeparator() {
    std::cout << "========================================" << std::endl;
}

void showTitle(const std::string& title) {
    setConsoleColor(COLOR_CYAN);
    showSeparator();
    std::cout << "  " << title << std::endl;
    showSeparator();
    resetConsoleColor();
}

void showSuccess(const std::string& message) {
    setConsoleColor(COLOR_GREEN);
    std::cout << "[OK] " << message << std::endl;
    resetConsoleColor();
}

void showError(const std::string& message) {
    setConsoleColor(COLOR_RED);
    std::cout << "[ERROR] " << message << std::endl;
    resetConsoleColor();
}

void showInfo(const std::string& message) {
    setConsoleColor(COLOR_YELLOW);
    std::cout << "[INFO] " << message << std::endl;
    resetConsoleColor();
}

void showDebug(const std::string& message) {
    setConsoleColor(COLOR_CYAN);
    std::cout << "[DEBUG] " << message << std::endl;
    resetConsoleColor();
}

bool directoryExists(const std::string& path) {
    DWORD attrib = GetFileAttributesA(path.c_str());
    return (attrib != INVALID_FILE_ATTRIBUTES && (attrib & FILE_ATTRIBUTE_DIRECTORY));
}

bool createDirectory(const std::string& path) {
    if (directoryExists(path)) return true;
    size_t pos = path.find_last_of("/\\");
    if (pos != std::string::npos) {
        std::string parent = path.substr(0, pos);
        if (!directoryExists(parent)) createDirectory(parent);
    }
    return CreateDirectoryA(path.c_str(), NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool removeDirectory(const std::string& path) {
    std::string cmd = "rmdir /s /q \"" + path + "\"";
    return system(cmd.c_str()) == 0;
}

bool fileExists(const std::string& path) {
    DWORD attrib = GetFileAttributesA(path.c_str());
    return (attrib != INVALID_FILE_ATTRIBUTES && !(attrib & FILE_ATTRIBUTE_DIRECTORY));
}

std::string formatFileSize(DWORD size) {
    if (size >= 1024 * 1024) {
        double mb = static_cast<double>(size) / (1024 * 1024);
        char buf[32];
        sprintf_s(buf, "%.1f MB", mb);
        return std::string(buf);
    }
    else if (size >= 1024) {
        return std::to_string(size / 1024) + " KB";
    }
    else {
        return std::to_string(size) + " B";
    }
}

void createDirectories() {
    if (!directoryExists(BASE_DIR)) createDirectory(BASE_DIR);
    if (!directoryExists(VERSIONS_DIR)) createDirectory(VERSIONS_DIR);
    if (!directoryExists(LIBRARIES_DIR)) createDirectory(LIBRARIES_DIR);
    if (!directoryExists(ASSETS_DIR)) createDirectory(ASSETS_DIR);
    if (!directoryExists(ASSETS_DIR + "/indexes")) createDirectory(ASSETS_DIR + "/indexes");
    if (!directoryExists(ASSETS_DIR + "/objects")) createDirectory(ASSETS_DIR + "/objects");
}

std::string detectJavaPath() {
    int highestVersion = 0;
    std::string bestJavaPath = "java";
    showInfo("正在检测Java版本...");
    std::string cmd = "where java 2>nul";
    FILE* pipe = _popen(cmd.c_str(), "r");
    if (pipe != NULL) {
        char buffer[256];
        std::vector<std::string> javaPaths;
        while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
            std::string path = buffer;
            if (!path.empty() && path[path.length() - 1] == '\n') path.erase(path.length() - 1);
            if (!path.empty() && path[path.length() - 1] == '\r') path.erase(path.length() - 1);
            if (!path.empty()) javaPaths.push_back(path);
        }
        _pclose(pipe);
        for (size_t i = 0; i < javaPaths.size(); i++) {
            std::string versionCmd = "\"" + javaPaths[i] + "\" -version 2>&1";
            FILE* versionPipe = _popen(versionCmd.c_str(), "r");
            if (versionPipe != NULL) {
                char versionBuffer[512];
                while (fgets(versionBuffer, sizeof(versionBuffer), versionPipe) != NULL) {
                    std::string line = versionBuffer;
                    size_t pos = line.find("version");
                    if (pos != std::string::npos) {
                        size_t start = line.find("\"", pos);
                        if (start != std::string::npos) {
                            size_t end = line.find("\"", start + 1);
                            if (end != std::string::npos) {
                                std::string verStr = line.substr(start + 1, end - start - 1);
                                size_t dotPos = verStr.find(".");
                                if (dotPos != std::string::npos) {
                                    int majorVer = atoi(verStr.substr(0, dotPos).c_str());
                                    if (majorVer > highestVersion) {
                                        highestVersion = majorVer;
                                        bestJavaPath = javaPaths[i];
                                    }
                                }
                            }
                        }
                        break;
                    }
                }
                _pclose(versionPipe);
            }
        }
    }
    if (highestVersion == 0) {
        FILE* testPipe = _popen("java -version 2>&1", "r");
        if (testPipe != NULL) {
            char testBuffer[512];
            while (fgets(testBuffer, sizeof(testBuffer), testPipe) != NULL) {
                std::string line = testBuffer;
                if (line.find("version") != std::string::npos) {
                    bestJavaPath = "java";
                    highestVersion = 1;
                    break;
                }
            }
            _pclose(testPipe);
        }
    }
    g_javaVersion = highestVersion;
    if (highestVersion > 0) {
        showSuccess("找到Java版本: " + std::to_string(highestVersion));
        showInfo("Java路径: " + bestJavaPath);
        return bestJavaPath;
    }
    return "";
}

std::string downloadToString(const std::string& url) {
    HINTERNET hInternet = InternetOpenA("MinecraftCppLauncher/1.0", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) {
        showError("InternetOpen失败");
        return "";
    }
    DWORD timeout = 30000;
    InternetSetOptionA(hInternet, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionA(hInternet, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE;
    HINTERNET hFile = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, flags, 0);
    if (!hFile) {
        DWORD error = GetLastError();
        showError("无法打开URL: " + url + " (错误代码: " + std::to_string(error) + ")");
        InternetCloseHandle(hInternet);
        return "";
    }
    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    HttpQueryInfoA(hFile, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &statusCode, &statusCodeSize, NULL);
    if (statusCode != 200) {
        showError("HTTP错误: " + std::to_string(statusCode));
        InternetCloseHandle(hFile);
        InternetCloseHandle(hInternet);
        return "";
    }
    std::string result;
    char buffer[8192];
    DWORD bytesRead;
    while (InternetReadFile(hFile, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        result.append(buffer, bytesRead);
    }
    InternetCloseHandle(hFile);
    InternetCloseHandle(hInternet);
    return result;
}

bool downloadFileSilent(const std::string& url, const std::string& outputPath) {
    HINTERNET hInternet = InternetOpenA("MinecraftCppLauncher/1.0", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) return false;
    DWORD timeout = 60000;
    InternetSetOptionA(hInternet, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionA(hInternet, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE;
    HINTERNET hFile = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, flags, 0);
    if (!hFile) {
        InternetCloseHandle(hInternet);
        return false;
    }
    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    HttpQueryInfoA(hFile, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &statusCode, &statusCodeSize, NULL);
    if (statusCode != 200) {
        InternetCloseHandle(hFile);
        InternetCloseHandle(hInternet);
        return false;
    }
    HANDLE hOutput = CreateFileA(outputPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hOutput == INVALID_HANDLE_VALUE) {
        InternetCloseHandle(hFile);
        InternetCloseHandle(hInternet);
        return false;
    }
    char buffer[8192];
    DWORD bytesRead;
    while (InternetReadFile(hFile, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        DWORD bytesWritten;
        WriteFile(hOutput, buffer, bytesRead, &bytesWritten, NULL);
    }
    CloseHandle(hOutput);
    InternetCloseHandle(hFile);
    InternetCloseHandle(hInternet);
    return true;
}

// ===== 通用 HTTP 请求（支持 GET/POST + 自定义头 + 请求体） =====
struct HttpResult {
    DWORD statusCode = 0;
    std::string body;
    bool success = false;
};

HttpResult httpRequest(const std::string& method, const std::string& url,
    const std::string& body = "",
    const std::vector<std::string>& headers = {},
    const std::string& contentType = "") {
    HttpResult result;

    URL_COMPONENTSA comp;
    ZeroMemory(&comp, sizeof(comp));
    comp.dwStructSize = sizeof(comp);
    char host[512] = { 0 };
    char path[4096] = { 0 };
    comp.lpszHostName = host;
    comp.dwHostNameLength = sizeof(host);
    comp.lpszUrlPath = path;
    comp.dwUrlPathLength = sizeof(path);
    comp.dwSchemeLength = 1;

    if (!InternetCrackUrlA(url.c_str(), (DWORD)url.size(), 0, &comp)) {
        showError("URL 解析失败: " + url);
        return result;
    }

    HINTERNET hInternet = InternetOpenA("MinecraftCppLauncher/1.0", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) {
        showError("InternetOpen 失败");
        return result;
    }

    DWORD timeout = 30000;
    InternetSetOptionA(hInternet, INTERNET_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    InternetSetOptionA(hInternet, INTERNET_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));

    HINTERNET hConnect = InternetConnectA(hInternet, host, INTERNET_DEFAULT_HTTPS_PORT,
        NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        showError("InternetConnect 失败: " + std::string(host));
        InternetCloseHandle(hInternet);
        return result;
    }

    DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE;
    HINTERNET hRequest = HttpOpenRequestA(hConnect, method.c_str(), path,
        NULL, NULL, NULL, flags, 0);
    if (!hRequest) {
        showError("HttpOpenRequest 失败");
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return result;
    }

    std::string headerStr;
    headerStr += "Accept: application/json\r\n";
    if (!contentType.empty()) {
        headerStr += "Content-Type: " + contentType + "\r\n";
    }
    for (const auto& h : headers) {
        headerStr += h + "\r\n";
    }

    const char* sendBody = nullptr;
    DWORD sendBodyLen = 0;
    if (!body.empty()) {
        sendBody = body.c_str();
        sendBodyLen = (DWORD)body.size();
    }

    BOOL sent = HttpSendRequestA(hRequest, headerStr.c_str(), (DWORD)headerStr.size(),
        (LPVOID)sendBody, sendBodyLen);
    if (!sent) {
        DWORD err = GetLastError();
        showError("HttpSendRequest 失败 (错误代码: " + std::to_string(err) + ")");
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return result;
    }

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);
    HttpQueryInfoA(hRequest, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &statusCode, &statusSize, NULL);
    result.statusCode = statusCode;

    char buffer[8192];
    DWORD bytesRead = 0;
    while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        result.body.append(buffer, bytesRead);
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);

    result.success = (statusCode >= 200 && statusCode < 300);
    return result;
}

std::string getVersionManifest() {
    std::string result = downloadToString(VERSION_MANIFEST_URL);
    if (result.empty()) showError("无法获取版本清单");
    return result;
}

std::string getVersionInfo(const std::string& version) {
    showInfo("正在获取版本信息: " + version);
    std::string manifestJson = getVersionManifest();
    if (manifestJson.empty()) return "";
    try {
        json manifest = json::parse(manifestJson);
        if (!manifest.contains("versions") || !manifest["versions"].is_array()) {
            showError("版本清单格式错误");
            return "";
        }
        for (const auto& v : manifest["versions"]) {
            if (!v.contains("id") || !v["id"].is_string()) continue;
            if (v["id"] == version) {
                if (v.contains("url") && v["url"].is_string()) {
                    return downloadToString(v["url"]);
                }
            }
        }
        std::vector<std::string> matches;
        for (const auto& v : manifest["versions"]) {
            if (!v.contains("id") || !v["id"].is_string()) continue;
            std::string id = v["id"];
            if (id.find(version) != std::string::npos) matches.push_back(id);
        }
        if (matches.empty()) {
            showError("未找到版本: " + version);
            return "";
        }
        if (matches.size() == 1) {
            showInfo("找到匹配版本: " + matches[0]);
            return getVersionInfo(matches[0]);
        }
        showInfo("找到匹配的版本:");
        showSeparator();
        for (size_t i = 0; i < matches.size() && i < 20; i++) {
            std::cout << "  " << (i + 1) << ". " << matches[i] << std::endl;
        }
        showSeparator();
        int choice;
        std::cout << "请选择版本 (输入编号): ";
        std::cin >> choice;
        if (std::cin.fail() || choice < 1 || choice > static_cast<int>(matches.size())) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            showError("输入无效");
            return "";
        }
        return getVersionInfo(matches[choice - 1]);
    }
    catch (const json::parse_error& e) {
        showError("JSON解析错误: " + std::string(e.what()));
        return "";
    }
    catch (const std::exception& e) {
        showError("错误: " + std::string(e.what()));
        return "";
    }
}

// ===== MD5 哈希 =====
std::string md5(const std::string& input) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    BYTE rgbHash[16];
    DWORD cbHash = 16;

    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        return "";
    }

    if (!CryptCreateHash(hProv, CALG_MD5, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return "";
    }

    if (!CryptHashData(hHash, (const BYTE*)input.c_str(), (DWORD)input.length(), 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    if (!CryptGetHashParam(hHash, HP_HASHVAL, rgbHash, &cbHash, 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }

    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);

    char uuid[37];
    sprintf_s(uuid, sizeof(uuid),
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        rgbHash[0], rgbHash[1], rgbHash[2], rgbHash[3],
        rgbHash[4], rgbHash[5],
        rgbHash[6], rgbHash[7],
        rgbHash[8], rgbHash[9],
        rgbHash[10], rgbHash[11], rgbHash[12], rgbHash[13], rgbHash[14], rgbHash[15]);

    return std::string(uuid);
}

std::string generateUUID(const std::string& username) {
    if (!username.empty()) {
        return md5(username);
    }
    char uuid[37];
    sprintf_s(uuid, sizeof(uuid),
        "%08x-%04x-%04x-%04x-%012x",
        rand() & 0xFFFFFFFF,
        rand() & 0xFFFF,
        (rand() & 0xFFFF) | 0x4000,
        (rand() & 0xFFFF) | 0x8000,
        (rand() & 0xFFFFFFFF));
    return std::string(uuid);
}

void loadUsers() {
    g_users.clear();
    if (!fileExists(USER_CONFIG_FILE)) return;
    std::ifstream file(USER_CONFIG_FILE);
    if (!file.is_open()) return;
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    try {
        json data = json::parse(content);
        if (data.contains("users") && data["users"].is_array()) {
            for (const auto& u : data["users"]) {
                User user;
                user.name = u.value("name", "Player");
                if (u.contains("uuid") && u["uuid"].is_string() && !u["uuid"].get<std::string>().empty()) {
                    user.uuid = u["uuid"];
                }
                else {
                    user.uuid = generateUUID(user.name);
                }
                user.type = u.value("type", "offline");
                user.accessToken = u.value("accessToken", "");
                user.refreshToken = u.value("refreshToken", "");
                g_users.push_back(user);
            }
        }
        if (data.contains("current") && data["current"].is_string()) {
            std::string currentName = data["current"];
            for (const auto& u : g_users) {
                if (u.name == currentName) {
                    g_currentUser = u;
                    break;
                }
            }
        }
    }
    catch (...) {}
    if (g_currentUser.name.empty() && !g_users.empty()) {
        g_currentUser = g_users[0];
    }
}

void saveUsers() {
    json data;
    json usersArray = json::array();
    for (const auto& u : g_users) {
        json user;
        user["name"] = u.name;
        user["uuid"] = u.uuid;
        user["type"] = u.type;
        user["accessToken"] = u.accessToken;
        user["refreshToken"] = u.refreshToken;
        usersArray.push_back(user);
    }
    data["users"] = usersArray;
    data["current"] = g_currentUser.name;
    std::ofstream file(USER_CONFIG_FILE);
    if (file.is_open()) {
        file << data.dump(2);
        file.close();
    }
}

void registerUser() {
    clearScreen();
    showTitle("注册账号");
    showSeparator();
    std::cout << "  1. 离线账号 (无需正版)" << std::endl;
    std::cout << "  2. Microsoft 正版登录" << std::endl;
    showSeparator();
    int typeChoice;
    std::cout << "请选择账户类型 (0=取消): ";
    std::cin >> typeChoice;
    if (std::cin.fail() || typeChoice < 0 || typeChoice > 2) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        showError("输入无效");
        return;
    }
    if (typeChoice == 0) {
        showInfo("已取消");
        return;
    }
    if (typeChoice == 2) {
        microsoftLogin();
        return;
    }

    // 离线账号注册
    std::string name;
    std::cout << "请输入用户名: ";
    std::cin >> name;
    if (name.empty()) {
        showError("用户名不能为空");
        return;
    }
    for (const auto& u : g_users) {
        if (u.name == name) {
            showError("用户名已存在");
            return;
        }
    }
    User user;
    user.name = name;
    user.uuid = generateUUID(name);
    user.type = "offline";
    g_users.push_back(user);
    g_currentUser = user;
    saveUsers();
    showSuccess("账号注册成功！");
    showInfo("用户名: " + user.name);
    showInfo("UUID: " + user.uuid);
    showInfo("类型: 离线账号");
    std::cout << std::endl;
    showInfo("按任意键继续...");
    std::cin.ignore();
    std::cin.get();
}

void switchUser() {
    clearScreen();
    showTitle("切换用户");
    if (g_users.empty()) {
        showInfo("没有用户，请先注册");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::cout << "当前用户: ";
    setConsoleColor(COLOR_GREEN);
    std::cout << g_currentUser.name << std::endl;
    resetConsoleColor();
    std::cout << std::endl;
    showSeparator();
    for (size_t i = 0; i < g_users.size(); i++) {
        std::cout << "  " << (i + 1) << ". ";
        setConsoleColor(COLOR_GREEN);
        std::cout << g_users[i].name;
        resetConsoleColor();
        if (g_users[i].name == g_currentUser.name) {
            std::cout << " <当前>";
        }
        std::cout << std::endl;
    }
    std::cout << "  " << (g_users.size() + 1) << ". 添加新用户 (离线)" << std::endl;
    std::cout << "  " << (g_users.size() + 2) << ". Microsoft 正版登录" << std::endl;
    std::cout << "  " << (g_users.size() + 3) << ". 删除用户" << std::endl;
    showSeparator();
    int choice;
    std::cout << "请选择 (输入编号, 0=取消): ";
    std::cin >> choice;
    if (std::cin.fail() || choice < 0 || choice > static_cast<int>(g_users.size() + 3)) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        showError("输入无效");
        return;
    }
    if (choice == 0) {
        showInfo("已取消");
        return;
    }
    if (choice == static_cast<int>(g_users.size() + 1)) {
        registerUser();
        return;
    }
    if (choice == static_cast<int>(g_users.size() + 2)) {
        microsoftLogin();
        return;
    }
    if (choice == static_cast<int>(g_users.size() + 3)) {
        deleteUser();
        return;
    }
    g_currentUser = g_users[choice - 1];
    saveUsers();
    showSuccess("已切换到用户: " + g_currentUser.name);
}

// 删除用户
void deleteUser() {
    clearScreen();
    showTitle("删除用户");
    if (g_users.empty()) {
        showInfo("没有用户可删除");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    showSeparator();
    for (size_t i = 0; i < g_users.size(); i++) {
        std::cout << "  " << (i + 1) << ". ";
        setConsoleColor(COLOR_GREEN);
        std::cout << g_users[i].name;
        resetConsoleColor();
        if (g_users[i].type == "msa") std::cout << " [正版]";
        if (g_users[i].name == g_currentUser.name) std::cout << " <当前>";
        std::cout << std::endl;
    }
    showSeparator();
    int choice;
    std::cout << "请选择要删除的用户 (0=取消): ";
    std::cin >> choice;
    if (std::cin.fail() || choice < 0 || choice > static_cast<int>(g_users.size())) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        showError("输入无效");
        return;
    }
    if (choice == 0) {
        showInfo("已取消");
        return;
    }
    User target = g_users[choice - 1];
    std::string confirm;
    std::cout << "确定要删除用户 \"" << target.name << "\" 吗? (y/N): ";
    std::cin >> confirm;
    if (confirm != "y" && confirm != "Y") {
        showInfo("已取消删除");
        return;
    }
    bool wasCurrent = (target.name == g_currentUser.name);
    g_users.erase(g_users.begin() + (choice - 1));
    if (wasCurrent) {
        if (!g_users.empty()) {
            g_currentUser = g_users[0];
        }
        else {
            g_currentUser = User();
        }
    }
    saveUsers();
    showSuccess("已删除用户: " + target.name);
    if (g_users.empty()) {
        showInfo("已无用户，下次启动将引导注册");
    }
}

// ===== Microsoft 正版登录 =====

// 用 Microsoft access token 换取 Minecraft access token + 玩家档案
bool authenticateWithMicrosoftToken(const std::string& msAccessToken, User& outUser) {
    // 1. Xbox Live 用户认证
    json xblBody;
    xblBody["Properties"]["AuthMethod"] = "RPS";
    xblBody["Properties"]["SiteName"] = "user.auth.xboxlive.com";
    xblBody["Properties"]["RpsTicket"] = "d=" + msAccessToken;
    xblBody["RelyingParty"] = "http://auth.xboxlive.com";
    xblBody["TokenType"] = "JWT";

    HttpResult xblRes = httpRequest("POST", XBOX_USER_AUTH_URL, xblBody.dump(), {}, "application/json");
    if (!xblRes.success) {
        showError("Xbox Live 认证失败 (HTTP " + std::to_string(xblRes.statusCode) + ")");
        return false;
    }
    std::string xblToken;
    std::string uhs;
    try {
        json xblJson = json::parse(xblRes.body);
        xblToken = xblJson.value("Token", "");
        if (xblJson.contains("DisplayClaims") && xblJson["DisplayClaims"].contains("xui") &&
            xblJson["DisplayClaims"]["xui"].is_array() && !xblJson["DisplayClaims"]["xui"].empty()) {
            uhs = xblJson["DisplayClaims"]["xui"][0].value("uhs", "");
        }
    }
    catch (...) {
        showError("解析 Xbox Live 响应失败");
        return false;
    }
    if (xblToken.empty() || uhs.empty()) {
        showError("Xbox Live 令牌为空");
        return false;
    }

    // 2. XSTS 认证
    json xstsBody;
    xstsBody["Properties"]["SandboxId"] = "RETAIL";
    json userTokens = json::array();
    userTokens.push_back(xblToken);
    xstsBody["Properties"]["UserTokens"] = userTokens;
    xstsBody["RelyingParty"] = "rp://api.minecraftservices.com/";
    xstsBody["TokenType"] = "JWT";

    HttpResult xstsRes = httpRequest("POST", XSTS_AUTH_URL, xstsBody.dump(), {}, "application/json");
    if (!xstsRes.success) {
        std::string errMsg = "XSTS 认证失败 (HTTP " + std::to_string(xstsRes.statusCode) + ")";
        try {
            json e = json::parse(xstsRes.body);
            long long xerr = e.value("XErr", 0LL);
            if (xerr == 2148916233) errMsg += " (该账户没有 Xbox Live 档案，请先到 xbox.com 登录创建)";
            else if (xerr == 2148916235) errMsg += " (该地区不支持 Xbox Live)";
            else if (xerr == 2148916238) errMsg += " (该账户是未成年人账户，需家长同意)";
            else if (xerr != 0) errMsg += " (XErr: " + std::to_string(xerr) + ")";
        }
        catch (...) {}
        showError(errMsg);
        return false;
    }
    std::string xstsToken;
    try {
        json xstsJson = json::parse(xstsRes.body);
        xstsToken = xstsJson.value("Token", "");
        if (xstsJson.contains("DisplayClaims") && xstsJson["DisplayClaims"].contains("xui") &&
            xstsJson["DisplayClaims"]["xui"].is_array() && !xstsJson["DisplayClaims"]["xui"].empty()) {
            uhs = xstsJson["DisplayClaims"]["xui"][0].value("uhs", "");
        }
    }
    catch (...) {
        showError("解析 XSTS 响应失败");
        return false;
    }
    if (xstsToken.empty()) {
        showError("XSTS 令牌为空");
        return false;
    }

    // 3. Minecraft 登录
    json mcBody;
    mcBody["identityToken"] = "XBL3.0 x=" + uhs + ";" + xstsToken;
    HttpResult mcRes = httpRequest("POST", MC_LOGIN_URL, mcBody.dump(), {}, "application/json");
    if (!mcRes.success) {
        showError("Minecraft 登录失败 (HTTP " + std::to_string(mcRes.statusCode) + ")");
        if (!mcRes.body.empty()) {
            try {
                json e = json::parse(mcRes.body);
                std::string err = e.value("error", "");
                std::string msg = e.value("errorMessage", "");
                std::string desc = e.value("error_description", "");
                if (!err.empty()) showInfo("错误: " + err);
                if (!msg.empty()) showInfo(msg);
                else if (!desc.empty()) showInfo(desc);
                else showInfo(mcRes.body);
            }
            catch (...) {
                showInfo(mcRes.body);
            }
        }
        return false;
    }
    std::string mcAccessToken;
    try {
        json mcJson = json::parse(mcRes.body);
        mcAccessToken = mcJson.value("access_token", "");
    }
    catch (...) {
        showError("解析 Minecraft 登录响应失败");
        return false;
    }
    if (mcAccessToken.empty()) {
        showError("Minecraft access token 为空");
        return false;
    }

    // 4. 获取玩家档案
    HttpResult profileRes = httpRequest("GET", MC_PROFILE_URL, "",
        { "Authorization: Bearer " + mcAccessToken }, "");
    if (!profileRes.success) {
        showError("获取玩家档案失败 (HTTP " + std::to_string(profileRes.statusCode) + ")");
        return false;
    }
    std::string mcUuid, mcName;
    try {
        json profileJson = json::parse(profileRes.body);
        mcUuid = profileJson.value("id", "");
        mcName = profileJson.value("name", "");
    }
    catch (...) {
        showError("解析玩家档案失败");
        return false;
    }
    if (mcName.empty() || mcUuid.empty()) {
        showError("玩家档案为空（该账户可能未拥有 Minecraft）");
        return false;
    }

    // UUID 补连字符 (32位 -> 8-4-4-4-12)
    std::string uuidWithDashes = mcUuid;
    if (mcUuid.size() == 32) {
        uuidWithDashes = mcUuid.substr(0, 8) + "-" + mcUuid.substr(8, 4) + "-" + mcUuid.substr(12, 4) + "-" +
            mcUuid.substr(16, 4) + "-" + mcUuid.substr(20, 12);
    }

    outUser.name = mcName;
    outUser.uuid = uuidWithDashes;
    outUser.type = "msa";
    outUser.accessToken = mcAccessToken;
    return true;
}

// 设备代码流程：获取 Microsoft access_token 和 refresh_token
bool microsoftDeviceCodeLogin(User& outUser) {
    clearScreen();
    showTitle("Microsoft 正版登录");

    // 1. 请求设备代码
    std::string scope = urlEncode("XboxLive.signin offline_access");
    std::string deviceBody = "client_id=" + MS_CLIENT_ID + "&scope=" + scope;

    showInfo("正在请求登录验证码...");
    HttpResult deviceRes = httpRequest("POST", MS_DEVICECODE_URL, deviceBody, {},
        "application/x-www-form-urlencoded");
    if (!deviceRes.success) {
        showError("请求设备代码失败 (HTTP " + std::to_string(deviceRes.statusCode) + ")");
        try {
            json e = json::parse(deviceRes.body);
            std::string err = e.value("error", "");
            std::string desc = e.value("error_description", "");
            if (!err.empty()) showInfo("错误代码: " + err);
            if (!desc.empty()) showInfo(desc);
        }
        catch (...) {}
        return false;
    }

    std::string deviceCode, userCode, verificationUri;
    int expiresIn = 900, interval = 5;
    try {
        json d = json::parse(deviceRes.body);
        deviceCode = d.value("device_code", "");
        userCode = d.value("user_code", "");
        verificationUri = d.value("verification_uri", "");
        expiresIn = d.value("expires_in", 900);
        interval = d.value("interval", 5);
    }
    catch (...) {
        showError("解析设备代码响应失败");
        return false;
    }
    if (deviceCode.empty() || userCode.empty()) {
        showError("设备代码为空");
        return false;
    }
    if (interval < 5) interval = 5;

    // 2. 提示用户
    showSeparator();
    std::cout << "  请在浏览器中打开: " << verificationUri << std::endl;
    std::cout << "  验证码: ";
    setConsoleColor(COLOR_GREEN);
    std::cout << userCode;
    resetConsoleColor();
    std::cout << std::endl;
    showSeparator();
    showInfo("正在尝试自动打开浏览器...");
    ShellExecuteA(NULL, "open", verificationUri.c_str(), NULL, NULL, SW_SHOWNORMAL);
    showInfo("请在浏览器中登录 Microsoft 账户并输入上述验证码");
    showInfo("等待授权中...");

    // 3. 轮询令牌
    std::string accessToken, refreshToken;
    time_t startTime = time(nullptr);
    bool success = false;
    while (time(nullptr) - startTime < expiresIn) {
        std::this_thread::sleep_for(std::chrono::seconds(interval));

        std::string tokenBody = "grant_type=urn:ietf:params:oauth:grant-type:device_code"
            "&client_id=" + MS_CLIENT_ID +
            "&device_code=" + urlEncode(deviceCode);

        HttpResult tokenRes = httpRequest("POST", MS_TOKEN_URL, tokenBody, {},
            "application/x-www-form-urlencoded");

        if (tokenRes.success) {
            try {
                json t = json::parse(tokenRes.body);
                accessToken = t.value("access_token", "");
                refreshToken = t.value("refresh_token", "");
                if (!accessToken.empty()) {
                    success = true;
                    break;
                }
            }
            catch (...) {}
        }
        else {
            std::string err;
            try {
                json e = json::parse(tokenRes.body);
                err = e.value("error", "");
            }
            catch (...) {}
            if (err == "authorization_pending") {
                continue;
            }
            else if (err == "slow_down") {
                interval += 5;
                continue;
            }
            else if (err == "authorization_declined") {
                showError("用户拒绝了授权");
                return false;
            }
            else if (err == "expired_token") {
                showError("验证码已过期，请重试");
                return false;
            }
            else {
                showError("令牌请求失败: " + (err.empty() ? tokenRes.body : err));
                return false;
            }
        }
    }

    if (!success || accessToken.empty()) {
        showError("登录超时");
        return false;
    }

    showInfo("Microsoft 账户授权成功，正在获取 Minecraft 档案...");

    // 4. 用 access token 换取 Minecraft 账号
    User authUser;
    if (!authenticateWithMicrosoftToken(accessToken, authUser)) {
        return false;
    }
    authUser.refreshToken = refreshToken;
    outUser = authUser;
    return true;
}

// 正版登录入口（在切换用户中调用）
void microsoftLogin() {
    User newUser;
    if (!microsoftDeviceCodeLogin(newUser)) {
        showInfo("登录失败或已取消");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }

    // 已存在同名正版用户则刷新
    for (size_t i = 0; i < g_users.size(); i++) {
        if (g_users[i].type == "msa" && g_users[i].uuid == newUser.uuid) {
            g_users[i] = newUser;
            g_currentUser = g_users[i];
            saveUsers();
            showSuccess("已刷新并切换正版用户: " + newUser.name);
            std::cout << "\n按任意键继续...";
            std::cin.ignore();
            std::cin.get();
            return;
        }
    }

    g_users.push_back(newUser);
    g_currentUser = newUser;
    saveUsers();
    showSuccess("正版登录成功！");
    showInfo("用户名: " + newUser.name);
    showInfo("UUID: " + newUser.uuid);
    showInfo("账户类型: Microsoft 正版");
    std::cout << "\n按任意键继续...";
    std::cin.ignore();
    std::cin.get();
}

// 用 Microsoft refresh token 刷新 access token（并重新换取 Minecraft token）
bool refreshMicrosoftLogin(User& user) {
    if (user.refreshToken.empty()) return false;

    std::string body = "grant_type=refresh_token&client_id=" + MS_CLIENT_ID +
        "&refresh_token=" + urlEncode(user.refreshToken) +
        "&scope=" + urlEncode("XboxLive.signin offline_access");

    HttpResult res = httpRequest("POST", MS_TOKEN_URL, body, {}, "application/x-www-form-urlencoded");
    if (!res.success) return false;

    std::string accessToken, refreshToken;
    try {
        json t = json::parse(res.body);
        accessToken = t.value("access_token", "");
        refreshToken = t.value("refresh_token", "");
    }
    catch (...) {
        return false;
    }
    if (accessToken.empty()) return false;

    User authUser;
    if (!authenticateWithMicrosoftToken(accessToken, authUser)) return false;
    authUser.refreshToken = refreshToken.empty() ? user.refreshToken : refreshToken;
    user = authUser;
    return true;
}

void loadConfigs() {
    std::ifstream file(CONFIG_FILE);
    if (!file.is_open()) return;
    std::string line;
    GameVersion currentGame;
    bool inGame = false;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (line.find("[Game:") == 0) {
            if (inGame) {
                games[currentGame.version] = currentGame;
                currentGame = GameVersion();
            }
            std::string version = line.substr(6, line.find(']') - 6);
            currentGame.version = version;
            inGame = true;
        }
        else if (line.find("jarPath=") == 0) {
            currentGame.jarPath = line.substr(8);
        }
        else if (line.find("minMemory=") == 0) {
            currentGame.minMemory = line.substr(10);
        }
        else if (line.find("maxMemory=") == 0) {
            currentGame.maxMemory = line.substr(10);
        }
        else if (line.find("javaPath=") == 0) {
            currentGame.javaPath = line.substr(9);
        }
        else if (line.find("useOptimization=") == 0) {
            currentGame.useOptimization = (line.substr(16) == "true");
        }
        else if (line.find("additionalJvmArgs=") == 0) {
            currentGame.additionalJvmArgs = line.substr(18);
        }
        else if (line.find("mainClass=") == 0) {
            currentGame.mainClass = line.substr(10);
        }
        else if (line.find("assetIndex=") == 0) {
            currentGame.assetIndex = line.substr(12);
        }
    }
    if (inGame) games[currentGame.version] = currentGame;
    file.close();
    loadOptions();
}

void saveConfigs() {
    std::ofstream file(CONFIG_FILE);
    if (!file.is_open()) {
        showError("无法保存配置文件");
        return;
    }
    for (std::map<std::string, GameVersion>::const_iterator it = games.begin(); it != games.end(); ++it) {
        const std::string& version = it->first;
        const GameVersion& game = it->second;
        file << "[Game:" << version << "]" << std::endl;
        file << "jarPath=" << game.jarPath << std::endl;
        if (!game.minMemory.empty()) file << "minMemory=" << game.minMemory << std::endl;
        if (!game.maxMemory.empty()) file << "maxMemory=" << game.maxMemory << std::endl;
        file << "javaPath=" << game.javaPath << std::endl;
        file << "useOptimization=" << (game.useOptimization ? "true" : "false") << std::endl;
        if (!game.additionalJvmArgs.empty()) file << "additionalJvmArgs=" << game.additionalJvmArgs << std::endl;
        if (!game.mainClass.empty()) file << "mainClass=" << game.mainClass << std::endl;
        if (!game.assetIndex.empty()) file << "assetIndex=" << game.assetIndex << std::endl;
        file << std::endl;
    }
    file.close();
    saveOptions();
}

void loadOptions() {
    std::string optionsPath = BASE_DIR + "/options.txt";
    if (!fileExists(optionsPath)) return;
    std::ifstream file(optionsPath);
    if (!file.is_open()) return;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t pos = line.find(':');
        if (pos != std::string::npos) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            options[key] = value;
        }
    }
    file.close();
}

void saveOptions() {
    std::string optionsPath = BASE_DIR + "/options.txt";
    std::ofstream file(optionsPath);
    if (!file.is_open()) {
        showError("无法保存 options.txt");
        return;
    }
    std::map<std::string, std::string> defaults;
    defaults["renderDistance"] = "12";
    defaults["maxFps"] = "120";
    defaults["graphicsMode"] = "1";
    defaults["guiScale"] = "0";
    defaults["fullscreen"] = "false";
    defaults["enableVsync"] = "true";
    defaults["lang"] = "zh_cn";
    defaults["mouseSensitivity"] = "0.5";
    defaults["gamma"] = "0.5";
    defaults["particles"] = "0";
    defaults["ao"] = "true";
    for (std::map<std::string, std::string>::const_iterator it = defaults.begin(); it != defaults.end(); ++it) {
        if (options.find(it->first) != options.end()) {
            file << it->first << ":" << options[it->first] << std::endl;
        }
        else {
            file << it->first << ":" << it->second << std::endl;
        }
    }
    file.close();
}

std::string replaceArg(const std::string& str, const std::string& from, const std::string& to) {
    std::string result = str;
    size_t pos = 0;
    while ((pos = result.find(from, pos)) != std::string::npos) {
        result.replace(pos, from.length(), to);
        pos += to.length();
    }
    return result;
}

// ===== 安装游戏（多线程下载 + 总进度条） =====
void installGame() {
    clearScreen();
    showTitle("安装Minecraft游戏");

    std::string versionInput;
    std::cout << "请输入要安装的Minecraft版本 (例如: 1.20.1): ";
    std::cin >> versionInput;

    std::string versionJson = getVersionInfo(versionInput);
    if (versionJson.empty()) {
        showError("无法获取版本信息");
        return;
    }

    std::string version = versionInput;
    std::string versionDir = VERSIONS_DIR + "/" + version;

    if (directoryExists(versionDir)) {
        showError("版本 " + version + " 已存在");
        return;
    }

    createDirectories();
    if (!createDirectory(versionDir)) {
        showError("无法创建版本目录");
        return;
    }

    std::string modsDir = versionDir + "/mods";
    createDirectory(modsDir);
    std::string nativesDir = versionDir + "/natives";
    createDirectory(nativesDir);

    try {
        json info = json::parse(versionJson);

        std::string jarUrl = "";
        std::string mainClass = "";
        std::string assetIndex = "";

        if (info.contains("downloads") && info["downloads"].contains("client")) {
            jarUrl = info["downloads"]["client"]["url"];
        }
        if (info.contains("mainClass") && info["mainClass"].is_string()) {
            mainClass = info["mainClass"];
        }
        if (info.contains("assetIndex") && info["assetIndex"].contains("id")) {
            assetIndex = info["assetIndex"]["id"];
        }

        if (jarUrl.empty()) {
            showError("该版本没有客户端jar");
            removeDirectory(versionDir);
            return;
        }

        // 保存元数据
        std::string metaPath = versionDir + "/" + version + ".json";
        std::ofstream metaFile(metaPath);
        if (metaFile.is_open()) {
            metaFile << versionJson;
            metaFile.close();
            showInfo("已保存元数据: " + version + ".json");
        }
        else {
            showError("无法保存元数据文件");
            removeDirectory(versionDir);
            return;
        }

        // ===== 收集下载任务（不包括 client.jar） =====
        struct DownloadItem {
            std::string url;
            std::string path;
        };
        std::vector<DownloadItem> downloads;

        // 1. 依赖库
        if (info.contains("libraries") && info["libraries"].is_array()) {
            for (const auto& lib : info["libraries"]) {
                if (!lib.contains("downloads") || !lib["downloads"].contains("artifact")) continue;
                if (!lib["downloads"]["artifact"].contains("url")) continue;

                bool skip = false;
                if (lib.contains("rules") && lib["rules"].is_array()) {
                    bool allow = false;
                    for (const auto& rule : lib["rules"]) {
                        if (rule.contains("action") && rule["action"] == "allow") {
                            if (rule.contains("os") && rule["os"].contains("name")) {
                                std::string osName = rule["os"]["name"];
                                if (osName == "windows") allow = true;
                            }
                            else {
                                allow = true;
                            }
                        }
                    }
                    if (!allow) skip = true;
                }
                if (skip) continue;

                std::string libUrl = lib["downloads"]["artifact"]["url"];
                std::string libPath = lib["downloads"]["artifact"]["path"];
                if (!libUrl.empty() && !libPath.empty()) {
                    std::string fullPath = LIBRARIES_DIR + "/" + libPath;
                    std::replace(fullPath.begin(), fullPath.end(), '/', '\\');
                    downloads.push_back({ libUrl, fullPath });
                }
            }
        }

        // 2. 资源索引
        if (info.contains("assetIndex") && info["assetIndex"].contains("url")) {
            std::string assetUrl = info["assetIndex"]["url"];
            std::string assetIndexId = info["assetIndex"]["id"];
            std::string assetIndexPath = ASSETS_DIR + "/indexes/" + assetIndexId + ".json";
            std::replace(assetIndexPath.begin(), assetIndexPath.end(), '/', '\\');
            std::string assetIndexDir = ASSETS_DIR + "/indexes";
            std::replace(assetIndexDir.begin(), assetIndexDir.end(), '/', '\\');
            if (!directoryExists(assetIndexDir)) createDirectory(assetIndexDir);
            downloads.push_back({ assetUrl, assetIndexPath });

            // 3. 资源文件
            showInfo("正在解析资源索引...");
            std::string indexContent = downloadToString(assetUrl);
            if (!indexContent.empty()) {
                try {
                    json assetJson = json::parse(indexContent);
                    if (assetJson.contains("objects") && assetJson["objects"].is_object()) {
                        for (auto it = assetJson["objects"].begin(); it != assetJson["objects"].end(); ++it) {
                            std::string hash = it.value()["hash"];
                            std::string assetPath = ASSETS_DIR + "/objects/" + hash.substr(0, 2) + "/" + hash;
                            std::replace(assetPath.begin(), assetPath.end(), '/', '\\');
                            std::string url = "https://resources.download.minecraft.net/" + hash.substr(0, 2) + "/" + hash;
                            downloads.push_back({ url, assetPath });
                        }
                    }
                }
                catch (const json::parse_error& e) {
                    showError("解析资源索引失败");
                }
            }
        }

        // ===== 创建所有目录 =====
        showInfo("准备下载 " + std::to_string(downloads.size()) + " 个资源文件...");
        for (const auto& item : downloads) {
            std::string dir = item.path.substr(0, item.path.find_last_of("\\"));
            if (!directoryExists(dir)) createDirectory(dir);
        }

        // ===== 多线程下载资源 =====
        int total = (int)downloads.size();
        std::atomic<int> completed(0);

        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        int threadCount = sysInfo.dwNumberOfProcessors;
        if (threadCount < 2) threadCount = 2;
        if (threadCount > 8) threadCount = 8;

        int chunkSize = (total + threadCount - 1) / threadCount;
        std::vector<std::thread> threads;
        std::vector<DownloadItem> tasks = downloads;

        int lastPercent = -1;
        std::mutex progressMutex;

        for (int t = 0; t < threadCount; t++) {
            int start = t * chunkSize;
            int end = (t == threadCount - 1) ? total : start + chunkSize;
            if (start >= total) break;
            threads.emplace_back([&tasks, start, end, &completed, total, &progressMutex, &lastPercent]() {
                for (int i = start; i < end; i++) {
                    if (!fileExists(tasks[i].path)) {
                        downloadFileSilent(tasks[i].url, tasks[i].path);
                    }
                    int now = ++completed;
                    int percent = (now * 100) / total;

                    std::lock_guard<std::mutex> lock(progressMutex);
                    if (percent != lastPercent) {
                        lastPercent = percent;
                        std::cout << "\r总进度: [";
                        int barLen = (percent * 50) / 100;
                        for (int j = 0; j < 50; j++) {
                            if (j < barLen) std::cout << "█";
                            else if (j == barLen) std::cout << ">";
                            else std::cout << " ";
                        }
                        std::cout << "] " << percent << "% (" << now << "/" << total << ")" << std::flush;
                    }
                }
                });
        }

        for (auto& th : threads) th.join();

        // 显示100%
        std::cout << "\r总进度: [";
        for (int j = 0; j < 50; j++) std::cout << "█";
        std::cout << "] 100% (" << total << "/" << total << ")" << std::endl;
        showSuccess("所有资源文件下载完成！");

        // ===== 最后下载 client.jar =====
        std::string jarPath = versionDir + "/" + version + ".jar";
        showInfo("下载客户端jar...");
        if (!fileExists(jarPath)) {
            if (!downloadFileSilent(jarUrl, jarPath)) {
                showError("下载客户端jar失败");
                removeDirectory(versionDir);
                return;
            }
        }
        showSuccess("客户端jar下载完成！");

        GameVersion game;
        game.version = version;
        game.jarPath = jarPath;
        game.mainClass = mainClass;
        game.assetIndex = assetIndex;
        game.useOptimization = false;
        game.minMemory = "";
        game.maxMemory = "";
        games[version] = game;
        saveConfigs();

        showSuccess("游戏安装完成！");
        showInfo("版本: " + version);
        showInfo("位置: " + versionDir);

    }
    catch (const json::parse_error& e) {
        showError("JSON解析错误: " + std::string(e.what()));
        removeDirectory(versionDir);
    }
    catch (const std::exception& e) {
        showError("错误: " + std::string(e.what()));
        removeDirectory(versionDir);
    }
}

// ===== 启动游戏 =====
void startGame() {
    clearScreen();
    showTitle("启动Minecraft游戏");

    if (games.empty()) {
        showError("没有已安装的游戏");
        return;
    }

    listInstalledGames();

    std::string version;
    std::cout << "请输入要启动的版本: ";
    std::cin >> version;

    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        return;
    }

    GameVersion& game = it->second;

    if (!fileExists(game.jarPath)) {
        showError("客户端jar文件不存在: " + game.jarPath);
        return;
    }

    std::string versionDir = VERSIONS_DIR + "/" + version;
    std::string metaPath = versionDir + "/" + version + ".json";

    if (!fileExists(metaPath)) {
        showError("元数据文件不存在: " + metaPath);
        return;
    }

    if (g_currentUser.name.empty()) {
        showError("没有登录用户，请先注册或切换用户");
        return;
    }

    // 正版用户：启动前尝试刷新令牌
    if (g_currentUser.type == "msa" && !g_currentUser.refreshToken.empty()) {
        showInfo("正在刷新正版登录令牌...");
        User refreshed = g_currentUser;
        if (refreshMicrosoftLogin(refreshed)) {
            g_currentUser = refreshed;
            for (size_t i = 0; i < g_users.size(); i++) {
                if (g_users[i].type == "msa" && g_users[i].uuid == g_currentUser.uuid) {
                    g_users[i] = g_currentUser;
                    break;
                }
            }
            saveUsers();
            showSuccess("令牌刷新成功");
        }
        else {
            showInfo("令牌刷新失败，将尝试使用现有令牌启动（若失败请重新正版登录）");
        }
    }

    json info;
    std::string assetIndex = "5";
    std::string mainClass = "net.minecraft.client.main.Main";
    try {
        std::ifstream metaFile(metaPath);
        std::string content((std::istreambuf_iterator<char>(metaFile)), std::istreambuf_iterator<char>());
        metaFile.close();
        info = json::parse(content);
        if (info.contains("assetIndex") && info["assetIndex"].contains("id")) {
            assetIndex = info["assetIndex"]["id"];
        }
        if (info.contains("mainClass") && info["mainClass"].is_string()) {
            mainClass = info["mainClass"];
        }
    }
    catch (const std::exception& e) {
        showError("读取元数据失败: " + std::string(e.what()));
        return;
    }

    std::string nativesDir = versionDir + "/natives";
    if (!directoryExists(nativesDir)) {
        createDirectory(nativesDir);
    }

    // ===== 构建 classpath =====
    std::string classpath = version + ".jar";

    WIN32_FIND_DATAA findData;
    std::function<void(const std::string&)> walkDir = [&](const std::string& dir) {
        std::string search = dir + "\\*";
        HANDLE hFind2 = FindFirstFileA(search.c_str(), &findData);
        if (hFind2 != INVALID_HANDLE_VALUE) {
            do {
                std::string name = findData.cFileName;
                if (name != "." && name != "..") {
                    std::string fullPath = dir + "\\" + name;
                    if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                        walkDir(fullPath);
                    }
                    else if (name.find(".jar") != std::string::npos) {
                        std::string relPath = fullPath;
                        size_t pos = relPath.find("libraries");
                        if (pos != std::string::npos) {
                            relPath = "..\\..\\" + relPath.substr(pos);
                        }
                        classpath += ";" + relPath;
                    }
                }
            } while (FindNextFileA(hFind2, &findData));
            FindClose(hFind2);
        }
        };

    walkDir(LIBRARIES_DIR);

    // ===== 构建 JVM 参数 =====
    std::string jvmArgs = "";
    if (!game.minMemory.empty()) jvmArgs += " -Xms" + game.minMemory;
    if (!game.maxMemory.empty()) jvmArgs += " -Xmx" + game.maxMemory;

    if (game.useOptimization) {
        jvmArgs += " -XX:+UseG1GC -XX:+ParallelRefProcEnabled -XX:MaxGCPauseMillis=200";
        jvmArgs += " -XX:+UnlockExperimentalVMOptions -XX:+DisableExplicitGC";
        jvmArgs += " -XX:+AlwaysPreTouch -XX:G1NewSizePercent=30 -XX:G1MaxNewSizePercent=40";
        jvmArgs += " -XX:G1HeapRegionSize=8M -XX:G1ReservePercent=20 -XX:G1HeapWastePercent=5";
        jvmArgs += " -XX:G1MixedGCCountTarget=4 -XX:InitiatingHeapOccupancyPercent=15";
        jvmArgs += " -XX:G1MixedGCLiveThresholdPercent=90 -XX:G1RSetUpdatingPauseTimePercent=5";
        jvmArgs += " -XX:SurvivorRatio=32 -XX:+PerfDisableSharedMem -XX:MaxTenuringThreshold=1";
        jvmArgs += " -Dusing.aikars.flags=https://mcflags.emc.gs";
    }

    if (!game.additionalJvmArgs.empty()) {
        jvmArgs += " " + game.additionalJvmArgs;
    }

    jvmArgs += " -XX:HeapDumpPath=MojangTricksIntelDriversForPerformance_javaw.exe_minecraft.exe.heapdump";
    jvmArgs += " -Xss1M";
    jvmArgs += " -Djava.library.path=natives";
    jvmArgs += " -Djna.tmpdir=natives";
    jvmArgs += " -Dorg.lwjgl.system.SharedLibraryExtractPath=natives";
    jvmArgs += " -Dio.netty.native.workdir=natives";
    jvmArgs += " -Dminecraft.launcher.brand=MinecraftCppLauncher";
    jvmArgs += " -Dminecraft.launcher.version=1.0";

    // ===== 游戏参数 =====
    std::string accessToken = g_currentUser.uuid;
    std::string userType = "legacy";
    if (g_currentUser.type == "msa") {
        accessToken = g_currentUser.accessToken;
        userType = "msa";
    }
    std::string gameArgs = "";
    gameArgs += " --username " + g_currentUser.name;
    gameArgs += " --version " + version;
    gameArgs += " --gameDir .";
    gameArgs += " --assetsDir ..\\..\\assets";
    gameArgs += " --assetIndex " + assetIndex;
    gameArgs += " --uuid " + g_currentUser.uuid;
    gameArgs += " --accessToken " + accessToken;
    gameArgs += " --userType " + userType;
    gameArgs += " --versionType release";

    // ===== 组装最终命令 =====
    std::string javaCmd = "java" + jvmArgs + " -cp \"" + classpath + "\" " + mainClass + gameArgs;

    // ===== 创建启动脚本 =====
    std::string startScript = versionDir + "/launch.bat";
    std::ofstream script(startScript);
    if (!script.is_open()) {
        showError("无法创建启动脚本");
        return;
    }

    script << "@echo off" << std::endl;
    script << "title Minecraft " << version << std::endl;
    script << "cd /d \"" << versionDir << "\"" << std::endl;
    script << "echo ========================================" << std::endl;
    script << "echo   Minecraft " << version << std::endl;
    script << "echo   用户: " << g_currentUser.name << std::endl;
    script << "echo ========================================" << std::endl;
    script << "echo." << std::endl;
    script << javaCmd << std::endl;
    script << "echo." << std::endl;
    script << "echo 游戏已退出" << std::endl;
    script << "pause" << std::endl;
    script.close();

    showInfo("正在启动Minecraft...");
    showInfo("用户: " + g_currentUser.name);
    showInfo("版本: " + version);

    char currentDir[MAX_PATH];
    GetCurrentDirectoryA(MAX_PATH, currentDir);
    std::string absStartScript = std::string(currentDir) + "\\" + startScript;

    std::string cmd = "\"" + absStartScript + "\"";
    system(cmd.c_str());

    showSuccess("Minecraft已启动！");
}

void deleteGame() {
    clearScreen();
    showTitle("删除Minecraft游戏");
    if (games.empty()) {
        showError("没有已安装的游戏");
        return;
    }
    listInstalledGames();
    std::string version;
    std::cout << "请输入要删除的版本: ";
    std::cin >> version;
    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        return;
    }
    char confirm;
    std::cout << "确认删除版本 " << version << " 吗? (y/n): ";
    std::cin >> confirm;
    if (confirm != 'y' && confirm != 'Y') {
        showInfo("取消删除");
        return;
    }
    std::string versionDir = VERSIONS_DIR + "/" + version;
    showInfo("正在删除游戏目录...");
    if (!removeDirectory(versionDir)) {
        showError("删除目录失败，请手动删除: " + versionDir);
        return;
    }
    games.erase(it);
    saveConfigs();
    showSuccess("游戏已删除！");
}

void configureVersion() {
    clearScreen();
    showTitle("修改版本配置 (options.txt)");
    std::string optionsPath = BASE_DIR + "/options.txt";
    if (!fileExists(optionsPath)) {
        showInfo("options.txt 不存在，将创建默认配置");
        saveOptions();
    }
    loadOptions();
    std::cout << "\n当前配置:" << std::endl;
    showSeparator();
    std::cout << "  renderDistance   : " << (options.count("renderDistance") ? options["renderDistance"] : "12") << " (渲染距离)" << std::endl;
    std::cout << "  maxFps           : " << (options.count("maxFps") ? options["maxFps"] : "120") << " (最大FPS)" << std::endl;
    std::cout << "  graphicsMode     : " << (options.count("graphicsMode") ? options["graphicsMode"] : "1") << " (画质: 0=流畅, 1=高品质)" << std::endl;
    std::cout << "  guiScale         : " << (options.count("guiScale") ? options["guiScale"] : "0") << " (GUI缩放: 0=自动)" << std::endl;
    std::cout << "  fullscreen       : " << (options.count("fullscreen") ? options["fullscreen"] : "false") << " (全屏)" << std::endl;
    std::cout << "  enableVsync      : " << (options.count("enableVsync") ? options["enableVsync"] : "true") << " (垂直同步)" << std::endl;
    std::cout << "  lang             : " << (options.count("lang") ? options["lang"] : "zh_cn") << " (语言)" << std::endl;
    std::cout << "  mouseSensitivity : " << (options.count("mouseSensitivity") ? options["mouseSensitivity"] : "0.5") << " (鼠标灵敏度)" << std::endl;
    std::cout << "  gamma            : " << (options.count("gamma") ? options["gamma"] : "0.5") << " (亮度)" << std::endl;
    std::cout << "  particles        : " << (options.count("particles") ? options["particles"] : "0") << " (粒子: 0=全部, 1=减少, 2=最少)" << std::endl;
    std::cout << "  ao               : " << (options.count("ao") ? options["ao"] : "true") << " (平滑光照)" << std::endl;
    showSeparator();
    std::cout << "\n配置说明:" << std::endl;
    showSeparator();
    std::cout << "  renderDistance   : 渲染距离 (2-32, 默认12)" << std::endl;
    std::cout << "  maxFps           : 最大帧率 (10-260, 默认120)" << std::endl;
    std::cout << "  graphicsMode     : 画质 (0=流畅, 1=高品质)" << std::endl;
    std::cout << "  guiScale         : GUI缩放 (0=自动, 1-4)" << std::endl;
    std::cout << "  fullscreen       : 全屏 (true/false)" << std::endl;
    std::cout << "  enableVsync      : 垂直同步 (true/false)" << std::endl;
    std::cout << "  lang             : 语言 (zh_cn, en_us, ja_jp 等)" << std::endl;
    std::cout << "  mouseSensitivity : 鼠标灵敏度 (0.0-1.0)" << std::endl;
    std::cout << "  gamma            : 亮度 (0.0-1.0)" << std::endl;
    std::cout << "  particles        : 粒子 (0=全部, 1=减少, 2=最少)" << std::endl;
    std::cout << "  ao               : 平滑光照 (true/false)" << std::endl;
    showSeparator();
    std::string key, value;
    while (true) {
        std::cout << "\n请输入配置key (输入quit退出): ";
        std::cin >> key;
        if (key == "quit") break;
        std::cout << "请输入配置value (留空则删除该配置): ";
        std::cin.ignore();
        std::getline(std::cin, value);
        if (value.empty()) {
            options.erase(key);
            showSuccess("已删除配置: " + key);
        }
        else {
            options[key] = value;
            showSuccess("配置已更新: " + key + " = " + value);
        }
        saveOptions();
    }
    showInfo("配置完成");
}

void configureStartupOptions() {
    clearScreen();
    showTitle("配置启动选项 (Java参数)");
    if (games.empty()) {
        showError("没有已安装的游戏");
        return;
    }
    listInstalledGames();
    std::string version;
    std::cout << "请输入要配置启动选项的版本: ";
    std::cin >> version;
    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        return;
    }
    clearScreen();
    showTitle("配置启动选项: " + version);
    std::cout << "\n当前启动配置:" << std::endl;
    showSeparator();
    std::cout << "  最小内存: " << (it->second.minMemory.empty() ? "未设置(默认)" : it->second.minMemory) << std::endl;
    std::cout << "  最大内存: " << (it->second.maxMemory.empty() ? "未设置(默认)" : it->second.maxMemory) << std::endl;
    std::cout << "  性能优化: " << (it->second.useOptimization ? "启用" : "禁用") << std::endl;
    std::cout << "  额外JVM参数: " << (it->second.additionalJvmArgs.empty() ? "无" : it->second.additionalJvmArgs) << std::endl;
    showSeparator();
    std::cout << "\n启动命令格式: java [内存参数] [JVM参数] -cp [classpath] net.minecraft.client.main.Main [游戏参数]" << std::endl;
    std::cout << std::endl;
    std::string input;
    std::cout << "最小内存 (例如: 1024M, 2G) [当前: " << (it->second.minMemory.empty() ? "未设置" : it->second.minMemory) << "]: ";
    std::cin.ignore();
    std::getline(std::cin, input);
    if (!input.empty()) {
        it->second.minMemory = input;
        showSuccess("最小内存已更新: " + input);
    }
    std::cout << "最大内存 (例如: 2048M, 4G) [当前: " << (it->second.maxMemory.empty() ? "未设置" : it->second.maxMemory) << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) {
        it->second.maxMemory = input;
        showSuccess("最大内存已更新: " + input);
    }
    std::cout << "是否启用性能优化? (true/false) [当前: " << (it->second.useOptimization ? "true" : "false") << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) {
        it->second.useOptimization = (input == "true" || input == "1" || input == "yes");
        showSuccess("性能优化设置已更新: " + std::string(it->second.useOptimization ? "启用" : "禁用"));
    }
    std::cout << "额外JVM参数 (例如: -XX:+UseG1GC) [当前: " << (it->second.additionalJvmArgs.empty() ? "无" : it->second.additionalJvmArgs) << "]: ";
    std::getline(std::cin, input);
    if (!input.empty()) {
        it->second.additionalJvmArgs = input;
        showSuccess("额外JVM参数已更新: " + input);
    }
    saveConfigs();
    std::cout << std::endl;
    std::cout << "生成的启动命令:" << std::endl;
    showSeparator();
    std::string cmd = "java";
    if (!it->second.minMemory.empty()) cmd += " -Xms" + it->second.minMemory;
    if (!it->second.maxMemory.empty()) cmd += " -Xmx" + it->second.maxMemory;
    if (!it->second.additionalJvmArgs.empty()) cmd += " " + it->second.additionalJvmArgs;
    if (it->second.useOptimization) {
        cmd += " -XX:+UseG1GC -XX:+ParallelRefProcEnabled -XX:MaxGCPauseMillis=200";
    }
    cmd += " -cp [classpath] " + it->second.mainClass + " [游戏参数]";
    std::cout << "  " << cmd << std::endl;
    showSeparator();
    showSuccess("启动选项已更新！");
}

void installLauncher() {
    clearScreen();
    showTitle("安装启动器");
    std::string exePath;
    char selfPath[MAX_PATH];
    GetModuleFileNameA(NULL, selfPath, MAX_PATH);
    exePath = std::string(selfPath);
    showInfo("当前启动器路径: " + exePath);
    std::string installPath = "MinecraftCppLauncher.exe";
    char confirm;
    std::cout << "是否将启动器复制到当前目录? (y/n): ";
    std::cin >> confirm;
    if (confirm != 'y' && confirm != 'Y') {
        showInfo("已取消");
        return;
    }
    if (CopyFileA(exePath.c_str(), installPath.c_str(), FALSE)) {
        showSuccess("启动器已安装到: " + installPath);
    }
    else {
        DWORD error = GetLastError();
        showError("安装失败，错误代码: " + std::to_string(error));
    }
}

// ===== 安装MOD（版本隔离） =====
void installMod() {
    clearScreen();
    showTitle("安装MOD");
    if (games.empty()) {
        showError("没有已安装的游戏，请先安装游戏");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    listInstalledGames();
    std::string version;
    std::cout << "请输入要安装MOD的版本: ";
    std::cin >> version;
    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::string versionDir = VERSIONS_DIR + "/" + version;
    std::string modsDir = versionDir + "/mods";
    if (!directoryExists(modsDir)) {
        if (!createDirectory(modsDir)) {
            showError("无法创建 mods 目录: " + modsDir);
            std::cout << "\n按任意键继续...";
            std::cin.ignore();
            std::cin.get();
            return;
        }
        showInfo("已创建 mods 目录");
    }

    std::string filter = "Java Archive (*.jar)\0*.jar\0All Files (*.*)\0*.*\0";
    std::string selectedFile;
    OPENFILENAMEA ofn;
    char fileName[MAX_PATH] = "";
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = NULL;
    ofn.lpstrFilter = filter.c_str();
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = "选择模组文件 (.jar)";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameA(&ofn)) {
        showInfo("未选择文件，已取消安装");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    selectedFile = std::string(fileName);
    if (!fileExists(selectedFile)) {
        showError("源文件不存在: " + selectedFile);
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    size_t lastSlash = selectedFile.find_last_of("/\\");
    std::string fileNameOnly = (lastSlash != std::string::npos) ? selectedFile.substr(lastSlash + 1) : selectedFile;
    std::string targetPath = modsDir + "/" + fileNameOnly;
    if (fileExists(targetPath)) {
        char confirm2;
        std::cout << "文件 " << fileNameOnly << " 已存在，是否覆盖? (y/n): ";
        std::cin >> confirm2;
        if (confirm2 != 'y' && confirm2 != 'Y') {
            showInfo("已取消安装");
            std::cout << "\n按任意键继续...";
            std::cin.ignore();
            std::cin.get();
            return;
        }
    }
    showInfo("正在复制模组文件...");
    int wideLen1 = MultiByteToWideChar(CP_ACP, 0, selectedFile.c_str(), -1, NULL, 0);
    int wideLen2 = MultiByteToWideChar(CP_ACP, 0, targetPath.c_str(), -1, NULL, 0);
    if (wideLen1 > 0 && wideLen2 > 0) {
        std::wstring wSource(wideLen1, L'\0');
        std::wstring wTarget(wideLen2, L'\0');
        MultiByteToWideChar(CP_ACP, 0, selectedFile.c_str(), -1, &wSource[0], wideLen1);
        MultiByteToWideChar(CP_ACP, 0, targetPath.c_str(), -1, &wTarget[0], wideLen2);
        if (CopyFileW(wSource.c_str(), wTarget.c_str(), FALSE)) {
            showSuccess("模组安装成功！");
            showInfo("文件: " + fileNameOnly);
            showInfo("位置: " + targetPath);
        }
        else {
            DWORD error = GetLastError();
            showError("复制文件失败，错误代码: " + std::to_string(error));
        }
    }
    else {
        showError("路径转换失败");
    }
    std::cout << "\n按任意键继续...";
    std::cin.ignore();
    std::cin.get();
}

void listMods() {
    clearScreen();
    showTitle("查看已安装的模组");
    if (games.empty()) {
        showError("没有已安装的游戏");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    listInstalledGames();
    std::string version;
    std::cout << "请输入要查看的版本: ";
    std::cin >> version;
    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::string versionDir = VERSIONS_DIR + "/" + version;
    std::string modsDir = versionDir + "/mods";
    if (!directoryExists(modsDir)) {
        setConsoleColor(COLOR_YELLOW);
        std::cout << "\n该版本尚未安装任何模组" << std::endl;
        resetConsoleColor();
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    WIN32_FIND_DATAA findData;
    std::string searchPath = modsDir + "\\*.jar";
    HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        setConsoleColor(COLOR_YELLOW);
        std::cout << "\n该版本尚未安装任何模组" << std::endl;
        resetConsoleColor();
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::vector<std::string> modFiles;
    do {
        std::string fileName = findData.cFileName;
        if (fileName != "." && fileName != "..") modFiles.push_back(fileName);
    } while (FindNextFileA(hFind, &findData));
    FindClose(hFind);
    if (modFiles.empty()) {
        setConsoleColor(COLOR_YELLOW);
        std::cout << "\n该版本尚未安装任何模组" << std::endl;
        resetConsoleColor();
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::cout << std::endl;
    showSeparator();
    std::cout << "版本 " << version << " 已安装的模组 (" << modFiles.size() << " 个):" << std::endl;
    showSeparator();
    std::sort(modFiles.begin(), modFiles.end());
    for (size_t i = 0; i < modFiles.size(); i++) {
        setConsoleColor(COLOR_GREEN);
        std::cout << "  " << (i + 1) << ". ";
        resetConsoleColor();
        std::cout << modFiles[i] << std::endl;
    }
    showSeparator();
    std::cout << std::endl;
    showInfo("模组目录: " + modsDir);
    std::cout << std::endl;
    char confirm;
    std::cout << "是否要删除某个模组? (y/n): ";
    std::cin >> confirm;
    if (confirm == 'y' || confirm == 'Y') {
        int choice;
        std::cout << "请输入要删除的模组编号 (0=取消): ";
        std::cin >> choice;
        if (std::cin.fail() || choice < 0 || choice > static_cast<int>(modFiles.size())) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            showError("输入无效");
            std::cout << "\n按任意键继续...";
            std::cin.ignore();
            std::cin.get();
            return;
        }
        if (choice == 0) {
            showInfo("已取消删除");
            std::cout << "\n按任意键继续...";
            std::cin.ignore();
            std::cin.get();
            return;
        }
        std::string selectedMod = modFiles[choice - 1];
        std::string modPath = modsDir + "/" + selectedMod;
        char confirm2;
        std::cout << "确认删除 " << selectedMod << " ? (y/n): ";
        std::cin >> confirm2;
        if (confirm2 == 'y' || confirm2 == 'Y') {
            if (DeleteFileA(modPath.c_str())) {
                showSuccess("已删除: " + selectedMod);
            }
            else {
                DWORD error = GetLastError();
                showError("删除失败，错误代码: " + std::to_string(error));
            }
        }
        else {
            showInfo("已取消删除");
        }
    }
    std::cout << "\n按任意键继续...";
    std::cin.ignore();
    std::cin.get();
}

void sendFeedback() {
    clearScreen();
    showTitle("发送反馈");
    std::string feedbackFile = FEEDBACK_CONFIG;
    if (!fileExists(feedbackFile)) {
        showError("未找到 feedback.txt 配置文件");
        showInfo("请在程序根目录创建 feedback.txt，内容为:");
        showInfo("server=<反馈服务器地址>");
        std::cout << std::endl;
        showInfo("示例: server=192.168.1.100");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::string serverAddr = "";
    std::ifstream file(feedbackFile);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            if (line.find("server=") == 0) {
                serverAddr = line.substr(7);
                while (!serverAddr.empty() && (serverAddr.back() == '\r' || serverAddr.back() == '\n' || serverAddr.back() == ' ')) {
                    serverAddr.pop_back();
                }
                break;
            }
        }
        file.close();
    }
    if (serverAddr.empty()) {
        showError("feedback.txt 中未配置 server 地址");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::cout << "反馈服务器: " << serverAddr << std::endl;
    std::cout << std::endl;
    std::cout << "请输入反馈内容 (连续输入两个空行结束输入):" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    std::string feedbackData;
    std::string line;
    int emptyLineCount = 0;
    std::cin.ignore();
    while (true) {
        std::getline(std::cin, line);
        bool isEmpty = true;
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
                isEmpty = false;
                break;
            }
        }
        if (isEmpty) {
            emptyLineCount++;
            if (emptyLineCount >= 2) break;
        }
        else {
            emptyLineCount = 0;
            if (!feedbackData.empty()) feedbackData += "\n";
            feedbackData += line;
        }
    }
    if (feedbackData.empty()) {
        showInfo("反馈内容为空，取消发送");
        std::cout << "\n按任意键继续...";
        std::cin.get();
        return;
    }
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "反馈内容:" << std::endl;
    std::cout << feedbackData << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    char confirm;
    std::cout << "确认发送? (y/n): ";
    std::cin >> confirm;
    if (confirm != 'y' && confirm != 'Y') {
        showInfo("已取消发送");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    time_t now = time(nullptr);
    struct tm* tm_info = localtime(&now);
    char dateBuf[20], timeBuf[20];
    strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", tm_info);
    strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", tm_info);
    std::string escapedData = feedbackData;
    size_t pos = 0;
    while ((pos = escapedData.find("\\", pos)) != std::string::npos) {
        escapedData.replace(pos, 1, "\\\\");
        pos += 2;
    }
    pos = 0;
    while ((pos = escapedData.find("\"", pos)) != std::string::npos) {
        escapedData.replace(pos, 1, "\\\"");
        pos += 2;
    }
    std::string jsonData = "{";
    jsonData += "\"day\":\"" + std::string(dateBuf) + "\",";
    jsonData += "\"time\":\"" + std::string(timeBuf) + "\",";
    jsonData += "\"data\":\"" + escapedData + "\"";
    jsonData += "}";
    showInfo("正在发送反馈...");
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        showError("网络初始化失败");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        showError("创建 socket 失败");
        WSACleanup();
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    DWORD timeout = 5000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    sockaddr_in serverAddr_in;
    serverAddr_in.sin_family = AF_INET;
    serverAddr_in.sin_port = htons(7767);
    serverAddr_in.sin_addr.s_addr = inet_addr(serverAddr.c_str());
    int sendResult = sendto(sock, jsonData.c_str(), jsonData.length(), 0, (sockaddr*)&serverAddr_in, sizeof(serverAddr_in));
    if (sendResult == SOCKET_ERROR) {
        showError("发送失败，错误代码: " + std::to_string(WSAGetLastError()));
    }
    else {
        showSuccess("反馈发送成功！");
    }
    closesocket(sock);
    WSACleanup();
    std::cout << "\n按任意键继续...";
    std::cin.ignore();
    std::cin.get();
}

void about() {
    clearScreen();
    showTitle("关于");
    std::cout << "Minecraft C++ Launcher" << std::endl;
    std::cout << "作者: skc" << std::endl;
    std::cout << "GitHub: https://github.com/skc-cmd/Minecraft-Cpp-Launcher" << std::endl;
    std::cout << "本程序使用GPL V3开源许可证" << std::endl;
    std::cout << std::endl;
    std::cout << "基于服务器启动器架构开发" << std::endl;
    std::cout << "支持安装、启动、模组管理等功能" << std::endl;
}

std::string gbkToUtf8(const std::string& gbkStr) {
    if (gbkStr.empty()) return "";
    int unicodeLen = MultiByteToWideChar(CP_ACP, 0, gbkStr.c_str(), -1, NULL, 0);
    if (unicodeLen == 0) return gbkStr;
    std::wstring wideStr(unicodeLen, L'\0');
    MultiByteToWideChar(CP_ACP, 0, gbkStr.c_str(), -1, &wideStr[0], unicodeLen);
    int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), -1, NULL, 0, NULL, NULL);
    if (utf8Len == 0) return gbkStr;
    std::string utf8Str(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wideStr.c_str(), -1, &utf8Str[0], utf8Len, NULL, NULL);
    if (!utf8Str.empty() && utf8Str.back() == '\0') utf8Str.pop_back();
    return utf8Str;
}

std::string urlEncode(const std::string& str) {
    std::string encoded;
    for (unsigned char c : str) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += c;
        }
        else {
            char buf[4];
            sprintf_s(buf, sizeof(buf), "%%%02X", c);
            encoded += buf;
        }
    }
    return encoded;
}

std::vector<ModrinthProject> searchModrinth(const std::string& query) {
    std::vector<ModrinthProject> results;
    std::string utf8Query = gbkToUtf8(query);
    std::string encodedQuery = urlEncode(utf8Query);
    std::string url = MODRINTH_API_BASE + "/search?query=" + encodedQuery + "&limit=20";
    std::string response = downloadToString(url);
    if (response.empty()) return results;
    try {
        json data = json::parse(response);
        if (!data.contains("hits") || !data["hits"].is_array()) return results;
        for (const auto& hit : data["hits"]) {
            ModrinthProject project;
            project.projectId = hit.value("project_id", "");
            project.slug = hit.value("slug", "");
            project.title = hit.value("title", "");
            project.description = hit.value("description", "");
            project.author = hit.value("author", "");
            project.downloads = hit.value("downloads", 0);
            if (hit.contains("versions") && hit["versions"].is_array()) {
                for (const auto& v : hit["versions"]) {
                    if (v.is_string()) project.versions.push_back(v.get<std::string>());
                }
            }
            if (hit.contains("categories") && hit["categories"].is_array()) {
                for (const auto& cat : hit["categories"]) {
                    if (cat.is_string()) project.categories.push_back(cat.get<std::string>());
                }
            }
            if (!project.projectId.empty()) results.push_back(project);
        }
    }
    catch (const json::parse_error& e) {
        showError("解析搜索响应失败");
    }
    return results;
}

std::vector<ModrinthVersion> getModrinthVersions(const std::string& projectId) {
    std::vector<ModrinthVersion> results;
    std::string url = MODRINTH_API_BASE + "/project/" + projectId + "/version";
    std::string response = downloadToString(url);
    if (response.empty()) return results;
    try {
        json data = json::parse(response);
        if (!data.is_array()) return results;
        for (const auto& v : data) {
            ModrinthVersion version;
            version.versionNumber = v.value("version_number", "");

            if (v.contains("game_versions") && v["game_versions"].is_array()) {
                for (const auto& gv : v["game_versions"]) {
                    if (gv.is_string()) version.gameVersions.push_back(gv.get<std::string>());
                }
            }

            if (v.contains("loaders") && v["loaders"].is_array()) {
                for (const auto& loader : v["loaders"]) {
                    if (loader.is_string()) version.loaders.push_back(loader.get<std::string>());
                }
            }

            // 解析 dependencies
            if (v.contains("dependencies") && v["dependencies"].is_array()) {
                for (const auto& dep : v["dependencies"]) {
                    ModrinthDependency dependency;
                    dependency.projectId = dep.value("project_id", "");
                    dependency.dependencyType = dep.value("dependency_type", "");
                    if (!dependency.projectId.empty()) {
                        version.dependencies.push_back(dependency);
                    }
                }
            }

            if (v.contains("files") && v["files"].is_array() && !v["files"].empty()) {
                const auto& file = v["files"][0];
                version.downloadUrl = file.value("url", "");
                version.filename = file.value("filename", "");
            }

            if (!version.versionNumber.empty() && !version.downloadUrl.empty()) {
                results.push_back(version);
            }
        }
    }
    catch (const json::parse_error& e) {
        showError("解析版本信息失败");
    }
    return results;
}

void downloadModWithDependencies(const std::string& projectId, const std::string& versionNumber,
    const std::string& modsDir, const std::string& mcVersion,
    std::vector<std::string>& downloaded) {
    for (const auto& id : downloaded) {
        if (id == projectId) return;
    }

    std::vector<ModrinthVersion> versions = getModrinthVersions(projectId);
    if (versions.empty()) {
        showError("无法获取 " + projectId + " 的版本信息");
        return;
    }

    ModrinthVersion* selectedVersion = nullptr;
    for (auto& v : versions) {
        bool supportsFabric = false;
        for (const auto& loader : v.loaders) {
            if (loader == "fabric" || loader == "quilt") {
                supportsFabric = true;
                break;
            }
        }
        if (!supportsFabric) continue;

        for (const auto& gv : v.gameVersions) {
            if (gv == mcVersion) {
                selectedVersion = &v;
                break;
            }
        }
        if (selectedVersion) break;
    }

    if (selectedVersion == nullptr) {
        showError("找不到 " + projectId + " 支持 Fabric 和 MC " + mcVersion + " 的版本");
        return;
    }

    for (const auto& dep : selectedVersion->dependencies) {
        if (dep.dependencyType == "required") {
            downloadModWithDependencies(dep.projectId, "", modsDir, mcVersion, downloaded);
        }
    }

    std::string filePath = modsDir + "/" + selectedVersion->filename;
    if (fileExists(filePath)) {
        showInfo("模组已存在，跳过: " + selectedVersion->filename);
        downloaded.push_back(projectId);
        return;
    }

    showInfo("正在下载: " + selectedVersion->filename);
    if (downloadFileSilent(selectedVersion->downloadUrl, filePath)) {
        downloaded.push_back(projectId);
        showSuccess("下载完成: " + selectedVersion->filename);
    }
    else {
        showError("下载失败: " + selectedVersion->filename);
    }
}

void downloadModFromModrinth(const std::string& projectId, const std::string& mcVersion, const std::string& modsDir) {
    std::vector<ModrinthVersion> versions = getModrinthVersions(projectId);
    if (versions.empty()) {
        showError("无法获取该模组的版本信息");
        return;
    }

    std::vector<ModrinthVersion> compatibleVersions;
    for (auto& v : versions) {
        bool supportsFabric = false;
        for (const auto& loader : v.loaders) {
            if (loader == "fabric" || loader == "quilt") {
                supportsFabric = true;
                break;
            }
        }
        if (!supportsFabric) continue;

        for (const auto& gv : v.gameVersions) {
            if (gv == mcVersion) {
                compatibleVersions.push_back(v);
                break;
            }
        }
    }

    if (compatibleVersions.empty()) {
        showError("该模组没有支持 Fabric 和 MC " + mcVersion + " 的版本");
        return;
    }

    std::cout << std::endl;
    showSeparator();
    std::cout << "可用的版本 (MC " << mcVersion << "):" << std::endl;
    showSeparator();

    for (size_t i = 0; i < compatibleVersions.size() && i < 20; i++) {
        std::cout << "  " << (i + 1) << ". ";
        setConsoleColor(COLOR_GREEN);
        std::cout << compatibleVersions[i].versionNumber;
        resetConsoleColor();

        bool hasRequired = false;
        for (const auto& dep : compatibleVersions[i].dependencies) {
            if (dep.dependencyType == "required") {
                if (!hasRequired) {
                    std::cout << " (需要前置: ";
                    hasRequired = true;
                }
                else {
                    std::cout << ", ";
                }
                std::cout << dep.projectId;
            }
        }
        if (hasRequired) {
            std::cout << ")";
        }

        if (!compatibleVersions[i].loaders.empty()) {
            std::cout << " [";
            for (size_t j = 0; j < compatibleVersions[i].loaders.size(); j++) {
                std::cout << compatibleVersions[i].loaders[j];
                if (j < compatibleVersions[i].loaders.size() - 1) std::cout << ", ";
            }
            std::cout << "]";
        }
        std::cout << std::endl;
    }
    showSeparator();

    int choice;
    std::cout << "请选择版本 (输入编号, 0=取消): ";
    std::cin >> choice;

    if (std::cin.fail() || choice < 0 || choice > static_cast<int>(compatibleVersions.size())) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        showError("输入无效");
        return;
    }

    if (choice == 0) {
        showInfo("已取消");
        return;
    }

    if (!directoryExists(modsDir)) {
        createDirectory(modsDir);
    }

    std::vector<std::string> downloaded;
    downloadModWithDependencies(projectId, compatibleVersions[choice - 1].versionNumber,
        modsDir, mcVersion, downloaded);

    std::cout << std::endl;
    showSuccess("下载完成！共下载 " + std::to_string(downloaded.size()) + " 个模组");
    showInfo("模组位置: " + modsDir);
}

void downloadMod() {
    clearScreen();
    showTitle("从Modrinth搜索并下载模组");
    if (games.empty()) {
        showError("没有已安装的游戏，请先安装游戏");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    listInstalledGames();
    std::string version;
    std::cout << "请选择MC版本: ";
    std::cin >> version;
    std::map<std::string, GameVersion>::iterator it = games.find(version);
    if (it == games.end()) {
        showError("版本 " + version + " 不存在");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::string versionDir = VERSIONS_DIR + "/" + version;
    std::string modsDir = versionDir + "/mods";
    if (!directoryExists(modsDir)) createDirectory(modsDir);
    std::string query;
    std::cout << "\n请输入模组名称或关键词（请使用英语搜索）: ";
    std::cin.ignore();
    std::getline(std::cin, query);
    if (query.empty()) {
        showInfo("已取消");
        std::cout << std::endl << "按任意键继续...";
        std::cin.get();
        return;
    }
    showInfo("正在搜索: " + query);
    std::vector<ModrinthProject> results = searchModrinth(query);
    if (results.empty()) {
        showError("未找到匹配的模组");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    std::cout << std::endl;
    showSeparator();
    std::cout << "搜索结果:" << std::endl;
    showSeparator();
    for (size_t i = 0; i < results.size() && i < 20; i++) {
        std::cout << "  " << (i + 1) << ". ";
        setConsoleColor(COLOR_GREEN);
        std::cout << results[i].title;
        resetConsoleColor();
        if (!results[i].author.empty()) {
            std::cout << " (作者: " << results[i].author << ")";
        }
        std::cout << std::endl;
        std::string desc = results[i].description;
        desc.erase(std::remove(desc.begin(), desc.end(), '\n'), desc.end());
        if (desc.length() > 40) desc = desc.substr(0, 40) + "...";
        std::cout << "     " << desc << std::endl;
    }
    showSeparator();
    int choice;
    std::cout << "请选择模组 (输入编号, 0=取消): ";
    std::cin >> choice;
    if (std::cin.fail() || choice < 0 || choice > static_cast<int>(results.size())) {
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        showError("输入无效");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    if (choice == 0) {
        showInfo("已取消");
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
        return;
    }
    ModrinthProject selected = results[choice - 1];
    showInfo("已选择: " + selected.title);
    downloadModFromModrinth(selected.projectId, version, modsDir);
    std::cout << "\n按任意键继续...";
    std::cin.ignore();
    std::cin.get();
}

void listInstalledGames() {
    if (games.empty()) {
        std::cout << "  没有已安装的游戏" << std::endl;
        return;
    }
    std::cout << "\n已安装的游戏:" << std::endl;
    showSeparator();
    for (std::map<std::string, GameVersion>::const_iterator it = games.begin(); it != games.end(); ++it) {
        const std::string& version = it->first;
        const GameVersion& game = it->second;
        setConsoleColor(COLOR_GREEN);
        std::cout << "  - " << version;
        resetConsoleColor();
        std::vector<std::string> tags;
        if (!game.minMemory.empty() || !game.maxMemory.empty()) {
            std::string mem;
            if (!game.minMemory.empty()) mem += game.minMemory;
            if (!game.minMemory.empty() && !game.maxMemory.empty()) mem += "/";
            if (!game.maxMemory.empty()) mem += game.maxMemory;
            tags.push_back("内存: " + mem);
        }
        if (game.useOptimization) tags.push_back("优化启用");
        if (!tags.empty()) {
            std::cout << " [";
            for (size_t i = 0; i < tags.size(); i++) {
                std::cout << tags[i];
                if (i < tags.size() - 1) std::cout << ", ";
            }
            std::cout << "]";
        }
        std::cout << std::endl;
    }
    showSeparator();
    std::cout << std::endl;
}

void showMenu() {
    clearScreen();
    showTitle("Minecraft C++ Launcher");
    std::cout << "当前用户: ";
    setConsoleColor(COLOR_GREEN);
    std::cout << (g_currentUser.name.empty() ? "未登录" : g_currentUser.name) << std::endl;
    resetConsoleColor();
    showSeparator();
    setConsoleColor(COLOR_CYAN);
    std::cout << "  1. 安装游戏" << std::endl;
    std::cout << "  2. 启动游戏" << std::endl;
    std::cout << "  3. 删除游戏" << std::endl;
    std::cout << "  4. 修改版本配置 (options.txt)" << std::endl;
    std::cout << "  5. 配置启动选项 (Java参数)" << std::endl;
    std::cout << "  6. 安装启动器" << std::endl;
    std::cout << "  7. 安装MOD (复制文件到mods文件夹)" << std::endl;
    std::cout << "  8. 从Modrinth安装MOD" << std::endl;
    std::cout << "  9. 查看已安装的模组" << std::endl;
    std::cout << "  10. 查看已安装的游戏" << std::endl;
    std::cout << "  11. 发送反馈" << std::endl;
    std::cout << "  12. 关于" << std::endl;
    std::cout << "  13. 切换用户" << std::endl;
    std::cout << "  0. 退出" << std::endl;
    resetConsoleColor();
    showSeparator();
    std::cout << "请选择操作: ";
}

int main() {
    SetConsoleTitleA("Minecraft C++ Launcher");
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    srand((unsigned)time(NULL));
    createDirectories();
    loadUsers();

    if (g_users.empty()) {
        clearScreen();
        showTitle("欢迎使用 Minecraft C++ Launcher");
        showInfo("首次使用，请注册账号");
        std::cout << std::endl;
        registerUser();
        clearScreen();
    }

    loadConfigs();

    showTitle("Minecraft C++ Launcher");
    g_javaPath = detectJavaPath();
    if (g_javaPath.empty()) {
        showError("未找到Java!");
        showSeparator();
        showInfo("请安装Java以运行Minecraft");
        showInfo("推荐下载: Java 26");
        showInfo("下载链接: https://download.oracle.com/java/26/latest/jdk-26_windows-x64_bin.msi");
        showSeparator();
        std::cout << "\n按任意键退出...";
        std::cin.ignore();
        std::cin.get();
        return 1;
    }

    if (g_javaVersion < 17) {
        setConsoleColor(COLOR_YELLOW);
        showInfo("警告: Java版本低于17，Minecraft 1.18+ 需要Java 17");
        resetConsoleColor();
        std::cout << std::endl;
    }

    int choice;
    while (true) {
        showMenu();
        std::cin >> choice;
        switch (choice) {
        case 0:
            clearScreen();
            showTitle("程序退出");
            showInfo("感谢使用Minecraft C++ Launcher");
            return 0;
        case 1: installGame(); break;
        case 2: startGame(); break;
        case 3: deleteGame(); break;
        case 4: configureVersion(); break;
        case 5: configureStartupOptions(); break;
        case 6: installLauncher(); break;
        case 7: installMod(); break;
        case 8: downloadMod(); break;
        case 9: listMods(); break;
        case 10:
            clearScreen();
            showTitle("已安装的游戏");
            listInstalledGames();
            break;
        case 11: sendFeedback(); break;
        case 12: about(); break;
        case 13: switchUser(); break;
        default:
            showError("无效选择，请重试");
            break;
        }
        std::cout << "\n按任意键继续...";
        std::cin.ignore();
        std::cin.get();
    }
    return 0;
}