#include "MentionManager.hpp"

#include <Geode/Geode.hpp>
#include <Geode/Result.hpp>

#include <Geode/utils/async.hpp>
#include <Geode/utils/base64.hpp>
#include <Geode/utils/random.hpp>
#include <Geode/utils/string.hpp>
#include <Geode/utils/ZStringView.hpp>

#include <types/UserMention.hpp>
#include <types/Source.hpp>
#include <core/notifications/NotificationManager.hpp>

#include <XblazeAPI.hpp>
#include <utils.hpp>
#include <core/filtering.hpp>

#include <arc/prelude.hpp>
#include <asp/time.hpp>
#include <asp/time/detail.hpp>

#include <cctype>
#include <deque>
#include <ranges>
#include <vector>
#include <string>

using namespace geode::prelude;

MentionManager::MentionManager() {
    // Load mentions
    m_mentions = std::ranges::to<std::deque<UserMention>>(
        Mod::get()->getSavedValue<std::vector<UserMention>>("mention-history")
    );
}

MentionManager* MentionManager::get() {
    static MentionManager* inst = new MentionManager();
    return inst;
}

arc::Future<> MentionManager::getSources() {
    auto mod = Mod::get();

    // Load levels
    if (mod->getSettingValue<bool>("daily-lvl")) {
        co_await this->getDailyLvl();
    }
    if (mod->getSettingValue<bool>("weekly-demon")) {
        co_await this->getWeeklyDemon();
    }
    if (mod->getSettingValue<bool>("event-lvl")) {
        co_await this->getEventLvl();
    }

    if (mod->getSettingValue<bool>("use-custom-ids")) {
        auto ids = mod->getSettingValue<std::string>("custom-ids");
        auto split = string::split(ids, ",");

        auto lock = co_await m_sources.lock();
        lock->reserve(split.size());

        for (const auto& id : split) {
            auto num = stoicm(string::trim(id));
            if (num.isErr()) {
                log::error("Could not get level ID: {}", num.unwrapErr());
                continue;
            }
            lock->emplace_back(SourceType::Level, num.unwrap());
        }
    }

    // Load group chats
    if (mod->getSettingValue<bool>("check-group-chats")) {
        auto lock = co_await m_sources.lock();

        auto accMan = GJAccountManager::get();
        auto res = co_await xblazeapi::requestGDServers("getGJThreads.php", xblazeapi::bodyString({
            { "accountID", utils::numToString(accMan->m_accountID) },
            { "gjp2", accMan->m_GJP2 },
            { "secret", xblazeapi::SECRET },
            { "filter", "2" } // 2 = Group Chats
        }));

        if (res.isErr()) {
            log::error("Failed to get group chats: {}", res.unwrapErr());
            co_return;
        }

        auto meta = string::split(res.unwrap(), "#");
        auto threads = string::split(meta[0], "|");
        for (const auto& thread : threads) {
            auto split = string::split(thread, ":");

            auto id = stoicm(split[0]);
            if (id.isErr()) {
                log::error("Could not get thread ID: {}", id.unwrapErr());
                continue;
            }
            lock->emplace_back(SourceType::GroupChat, id.unwrap());
        }
        co_await xblazeapi::sleepMillis(500);
    }
}

arc::Future<> MentionManager::getDailyLvl() {
    return getSpecialLvlSource(LevelType::Daily);
}

arc::Future<> MentionManager::getWeeklyDemon() {
    return getSpecialLvlSource(LevelType::Daily);
}

arc::Future<> MentionManager::getEventLvl() {
    return getSpecialLvlSource(LevelType::Daily);
}

void MentionManager::start() {
    m_pollTask.spawn(
        "Mention Manager",
        poll(),
        [] {}
    );
}

void MentionManager::save() {
    log::info("Saving mentions...");
    Mod::get()->setSavedValue("mention-history", std::ranges::to<std::vector<UserMention>>(m_mentions));
    log::info("Sucessfully saved mentions!");
}

std::deque<UserMention> MentionManager::getMentions() const {
    // May make this a mutex later
    return m_mentions;
}

arc::Future<> MentionManager::poll() {
    while (true) {
        std::vector<Source> sources;
        {
            auto lock = co_await m_sources.lock();
            sources = *lock;
        }

        for (const auto& source : sources) {
            m_aliases = getListSetting("aliases");
            std::erase(m_aliases, "everyone");

            auto res = co_await [this, &source] {
                if (source.type == SourceType::Level) {
                    return searchLevelComments(source.id);
                } else {
                    return searchGroupChatMessages(source.id);
                }
            }();
            if (res.isErr()) {
                bool exit = co_await handleError(std::move(res).unwrapErr());
                if (exit) co_return;
            }

            if (!m_queue.empty()) {
                if (m_queue.size() > Mod::get()->getSettingValue<int>("max-notifications")) {
                    notifyMentions(m_queue.size());
                } else {
                    for (const auto& mention : m_queue) {
                        notifyMention(mention);
                    }
                }
                m_queue.clear();
            }
            co_await xblazeapi::sleepSecs(
                Mod::get()->getSettingValue<int>("refresh-rate")
            );
        }
    }
}

arc::Future<Result<>> MentionManager::searchLevelComments(int levelID) {
    auto res = co_await xblazeapi::requestGDServers("getGJComments21.php", xblazeapi::bodyString({
        { "levelID", utils::numToString(levelID) },
        { "page", "0" },
        { "secret", xblazeapi::SECRET }
    }));
    if (res.isErr()) {
        if (res.unwrapErr() == 429) {
            co_return Err("Rate limited");
        }
        co_return Err("Could not get comments for level ID '{}': {}", levelID, res.unwrapErr());
    }

    auto meta = string::split(res.unwrap(), "#");
    auto comments = string::split(res.unwrap(), "|");
    for (const auto& comment : comments) {
        auto split = string::split(comment, ":");
        auto commentStr = xblazeapi::formatResponse(split[0], "~");
        auto authorStr = xblazeapi::formatResponse(split[1], "~");

        auto str = base64::decodeString(commentStr["2"]);
        if (str.isErr()) {
            log::error("Could not decode base64: {}", str.unwrapErr());
            continue;
        }

        if (containsMention(str.unwrap())) {
            auto mention = UserMention{
                MentionType::Comment,
                str.unwrap(),
                authorStr["1"],
                stoicm(authorStr["16"], -1),
                levelID,
                SourceType::Level,
                stoicm(commentStr["6"], -1),
                asp::Instant::fromRawNanos(secsToNanos(stoicm(commentStr["15"], 0)))
            };
            if (skipMention(mention)) continue; // moved the sea of checks elsewhere

            addMention(mention);
            m_queue.push_back(mention);
        }
    }

    co_return Ok();
}

arc::Future<Result<>> MentionManager::searchGroupChatMessages(int threadID) {
    auto accMan = GJAccountManager::get();
    auto res = co_await xblazeapi::requestGDServers("getGJThreadMessages.php", xblazeapi::bodyString({
        { "accountID", utils::numToString(accMan->m_accountID) },
        { "gjp2", accMan->m_GJP2 },
        { "secret", xblazeapi::SECRET },
        { "threadID", utils::numToString(threadID) }
    }));
    if (res.isErr()) {
        if (res.unwrapErr() == 429) {
            co_return Err("Rate limited");
        }
        co_return Err("Could not get messages for thread ID '{}': {}", threadID, res.unwrapErr());
    }

    auto splitMetadata = string::split(res.unwrap(), "#");
    auto messages = string::split(splitMetadata[0], "|");

    for (const auto& message : messages) {
        auto split = string::split(message, ":");

        // System messages have "accountID" (2nd list item) set to 0
        // We don't care about those so we skip them
        if (split[1] == "0") {
            log::debug("Found system message, skipping...");
            continue;
        }

        // If the message is deleted (5th list item is 1) skip it
        if (split[4] == "1") continue;

        auto str = base64::decodeString(split[2]);
        if (str.isErr()) {
            log::error("Could not decode base64: {}", str.unwrapErr());
            continue;
        }

        if (containsMention(str.unwrap())) {
            int accountID = stoicm(split[1], -1);

            // Find username
            auto users = string::split(splitMetadata[1], "|");
            std::string username = "user";
            for (const auto& user : users) {
                auto data = xblazeapi::formatResponse(user, ":");
                if (stoicm(data["16"], 0) == accountID) {
                    username = data["1"];
                    break;
                }
            }

            auto mention = UserMention{
                MentionType::DM,
                str.unwrap(),
                username,
                accountID,
                threadID,
                SourceType::GroupChat,
                stoicm(split[0], -1),
                asp::Instant::fromRawNanos(secsToNanos(stoicm(split[3], 0)))
            };
            if (skipMention(mention)) continue; // ditto

            addMention(mention);
            m_queue.push_back(mention);
        }
    }
    
    co_return Ok();
}

arc::Future<bool> MentionManager::handleError(std::string error) {
    if (!co_await doWeHaveInternet()) {
        log::error("No internet connection!");
        co_await pauseUntilWeHaveInternet();
        log::info("Back online");
        co_return false;
    }

    if (error == "Rate limited") {
        xblazeapi::quickNotificationTS(
            "User Mentions: Rate limited by the Geometry Dash servers\nPlease restart your game once the rate limit ends",
            NotificationIcon::Error
        );
        co_return true;
    }

    log::error("{}", error);
    co_return false;
}

bool MentionManager::containsMention(const std::string& message) {
    auto findMention = [](const std::string& message, std::string username) {
        std::string mention = fmt::format("@{}", username);
        std::string msg = message;
        if (Mod::get()->getSettingValue<bool>("case-sensitive")) {
            string::toLowerIP(mention);
            string::toLowerIP(msg);
        }

        size_t pos;
        while ((pos = msg.find(mention, pos)) != std::string::npos) {
            size_t end = pos + mention.size();
            // So @xblaze123 doesn't get caught if I'm looking for @xblaze
            if (end == message.size() || !std::isalnum(message[end])) {
                return true;
            }
            pos = end;
        }
        return false;
    };

    if (findMention(message, GJAccountManager::get()->m_username)) {
        return true;
    }
    
    if (
        Mod::get()->getSettingValue<bool>("enable-everyone") &&
        findMention(message, "everyone")
    ) {
        return true;
    }

    for (const auto& alias : m_aliases) {
        if (findMention(message, alias)) {
            return true;
        }
    }
    return false;
}

inline bool MentionManager::isOwnMention(const UserMention& mention) {
    return mention.accountID == GJAccountManager::get()->m_accountID;
}

inline bool MentionManager::skipMention(const UserMention& mention) {
    return (
        mentionExists(mention) ||
        (Mod::get()->getSettingValue<bool>("ignore-self") && isOwnMention(mention)) ||
        skipInappropriate(mention.message) ||
        filtering::hasBlacklistedWords(mention.message) ||
        filtering::isUserHidden(mention.username)
    );
}

inline bool MentionManager::skipInappropriate(std::string_view message) {
    return (
        Mod::get()->getSettingValue<bool>("hide-inappropriate-comments") &&
        filtering::isInappropriate(message)
    );
}

bool MentionManager::mentionExists(const UserMention& other) {
    for (const auto& mention : m_mentions) {
        if (mention == other) {
            log::info("Mention under message ID '{}' was previously detected, skipping...", mention.messageID);
            return true;
        }
    }
    return false;
}

void MentionManager::addMention(const UserMention& mention) {
    m_mentions.push_front(mention);
    if (m_mentions.size() > 20) {
        m_mentions.pop_back();
    }
}

void MentionManager::notifyMention(const UserMention& mention) {
    NotificationManager::get()->pushNotification(
        fmt::format("@{} mentioned you!", mention.username),
        mention.message
    );
}

void MentionManager::notifyMentions(int mentions) {
    NotificationManager::get()->pushNotification(
        fmt::format("@{} new mentions!", mentions),
        random::chance(.1f) ? "Never gonna give you up!" : "Check them out!"
    );
}

arc::Future<bool> MentionManager::doWeHaveInternet() {
    #ifdef GEODE_IS_MOBILE
    if (Mod::get()->getSettingValue<bool>("internal-internet-check")) {
        co_return GameToolbox::doWeHaveInternet();
    }
    #endif
    co_return co_await xblazeapi::doWeHaveInternet();
}

arc::Future<> MentionManager::getSpecialLvlSource(LevelType type) {
    auto lock = co_await m_sources.lock();
    auto id = co_await getSpecialID(type);
    if (id.isOk()) {
        lock->emplace_back(SourceType::Level, id.unwrap());
    } else {
        log::error("Could not get level ID: {}", id.unwrapErr());
    }
    co_await xblazeapi::sleepMillis(500);
}
