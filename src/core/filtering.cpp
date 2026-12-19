#include "filtering.hpp"

#include <Geode/Geode.hpp>
#include <Geode/Result.hpp>
#include <Geode/utils/StringMap.hpp>
#include <Geode/utils/string.hpp>

#include <utils.hpp>

#include <asp/fs.hpp>

#include <cctype>
#include <string>
#include <string_view>
#include <sstream>
#include <vector>

using namespace geode::prelude;
using namespace asp::fs;

static std::vector<std::string> inappropriateWords;
static std::vector<std::string> blacklist;
static std::vector<std::string> whitelist;

geode::Result<> loadInappropriateWords() {
    GEODE_UNWRAP_INTO(auto file, File::open(Mod::get()->getResourcesDir() / "blacklist.txt"));
    GEODE_UNWRAP_INTO(auto content, file.readToString());

    std::stringstream ss(content);
    std::string ln;
    while (std::getline(ss, ln)) {
        if (ln.starts_with("//")) {
            continue;
        }
        inappropriateWords.push_back(std::move(ln));
    }
    return Ok();
}

$execute {
    auto res = loadInappropriateWords();
    if (res.isErr()) {
        log::error("Could not load inappropriate words: {}", res.unwrapErr());
    }

    blacklist = getListSetting("word-blacklist");
    listenForSettingChanges<std::string>("word-blacklist", [](std::string words) {
        blacklist.clear();
        auto split = string::split(words, ",");
        for (const auto& item : split) {
            blacklist.push_back(string::trim(item));
        }
    });

    whitelist = getListSetting("word-whitelist");
    listenForSettingChanges<std::string>("word-whitelist", [](std::string words) {
        whitelist.clear();
        auto split = string::split(words, ",");
        for (const auto& item : split) {
            whitelist.push_back(string::trim(item));
        }
    });
}

std::string normalizeMessage(std::string_view comment) {
    std::string ret;
    for (char c : comment) {
        if (!std::isspace(c)) {
            ret.push_back(c);
        }
    }
    string::toLowerIP(ret);
    return ret;
}

bool isWhitelisted(std::string_view word) {
    for (const auto& w : whitelist) {
        if (w == word) {
            return true;
        }
    }
    return false;
}

namespace filtering {
    bool isInappropriate(std::string_view message) {
        auto normalized = normalizeMessage(message);
        for (const auto& word : inappropriateWords) {
            if (normalized.contains(word)) {
                if (isWhitelisted(word)) {
                    log::debug("Found inappropriate word '{}', however, it'll be ignored as it is whitelisted", word);
                    continue;
                }
                return true;
            }
        }
        return false;
    }

    bool hasBlacklistedWords(std::string_view message) {
        auto normalized = normalizeMessage(message);
        for (const auto& word : blacklist) {
            if (normalized.contains(word)) {
                return true;
            }
        }
        return false;
    }

    bool isUserHidden(std::string_view username) {
        auto hiddenUsers = getListSetting("user-blacklist");
        for (const auto& user : hiddenUsers) {
            if (user == username) {
                return true;
            }
        }
        return false;
    }
}
