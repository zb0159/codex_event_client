#pragma once

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>
#include <utility>

namespace detail_ini {

inline std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

inline std::string toLowerTrim(const std::string& s) {
    std::string t = trim(s);
    for (size_t i = 0; i < t.size(); ++i) {
        t[i] = (char)tolower((unsigned char)t[i]);
    }
    return t;
}

inline std::string parseValue(const std::string& raw) {
    std::string s = trim(raw);
    if (s.empty()) {
        return "";
    }
    if (s[0] == '"' || s[0] == '\'') {
        char quote = s[0];
        size_t close = s.find(quote, 1);
        if (close != std::string::npos) {
            return s.substr(1, close - 1);
        }
    }
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '#' || s[i] == ';') {
            return trim(s.substr(0, i));
        }
    }
    return s;
}

inline std::map<std::pair<std::string, std::string>, std::string>& iniStore() {
    static std::map<std::pair<std::string, std::string>, std::string> store;
    return store;
}

} // namespace detail_ini

inline void iniFileLoad(const char* filename) {
    auto& store = detail_ini::iniStore();
    store.clear();
    if (!filename) {
        return;
    }
    FILE* fp = fopen(filename, "rb");
    if (!fp) {
        return;
    }

    char buf[4096];
    std::string currentSection;
    bool firstLine = true;
    while (fgets(buf, sizeof(buf), fp)) {
        std::string line(buf);
        if (firstLine) {
            firstLine = false;
            if (line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF) {
                line.erase(0, 3);
            }
        }
        line = detail_ini::trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        if (line[0] == '[') {
            size_t close = line.find(']');
            if (close != std::string::npos) {
                currentSection = detail_ini::toLowerTrim(line.substr(1, close - 1));
            }
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = detail_ini::toLowerTrim(line.substr(0, eq));
        std::string val = detail_ini::parseValue(line.substr(eq + 1));
        if (!key.empty()) {
            store[std::make_pair(currentSection, key)] = val;
        }
    }
    fclose(fp);
}

inline void iniGetString(const char* section, const char* key, char* outBuf, size_t bufSize, const char* defaultVal) {
    if (!outBuf || bufSize == 0) {
        return;
    }
    std::string sec = section ? detail_ini::toLowerTrim(section) : "";
    std::string k = key ? detail_ini::toLowerTrim(key) : "";
    const char* result = defaultVal ? defaultVal : "";
    auto& store = detail_ini::iniStore();
    auto it = store.find(std::make_pair(sec, k));
    if (it != store.end() && !it->second.empty()) {
        result = it->second.c_str();
    }
    strncpy(outBuf, result, bufSize - 1);
    outBuf[bufSize - 1] = '\0';
}

inline int iniGetInt(const char* section, const char* key, int defaultVal) {
    std::string sec = section ? detail_ini::toLowerTrim(section) : "";
    std::string k = key ? detail_ini::toLowerTrim(key) : "";
    auto& store = detail_ini::iniStore();
    auto it = store.find(std::make_pair(sec, k));
    if (it == store.end() || it->second.empty()) {
        return defaultVal;
    }
    char* endPtr = NULL;
    long val = strtol(it->second.c_str(), &endPtr, 0);
    if (endPtr == it->second.c_str() || *endPtr != '\0') {
        return defaultVal;
    }
    return (int)val;
}
