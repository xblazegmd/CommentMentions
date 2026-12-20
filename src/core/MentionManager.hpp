#pragma once

#include <Geode/utils/async.hpp>
#include <Geode/utils/ZStringView.hpp>

#include <types/UserMention.hpp>
#include <utils.hpp>

#include <arc/sync/Mutex.hpp>
#include <deque>
#include <vector>
#include <string>

enum class SourceType {
    Level,
    GroupChat
};

struct Source {
    SourceType type;
    int id;
};

class MentionManager {
public:
    static MentionManager* get();
    arc::Future<> getSources();

    arc::Future<> getDailyLvl();
    arc::Future<> getWeeklyDemon();
    arc::Future<> getEventLvl();

    void start();
    void save();

    std::deque<UserMention> getMentions() const;
private:
    MentionManager();

    geode::async::TaskHolder<> m_pollTask;

    std::deque<UserMention> m_mentions;
    std::vector<UserMention> m_queue;
    arc::Mutex<std::vector<Source>> m_sources;
    std::vector<std::string> m_aliases;

    arc::Future<> poll();

    arc::Future<geode::Result<>> searchLevelComments(int levelID);
    arc::Future<geode::Result<>> searchGroupChatMessages(int threadID);

    arc::Future<bool> handleError(std::string err);

    bool containsMention(const std::string& message);
    inline bool isOwnMention(const UserMention& mention);
    inline bool skipMention(const UserMention& mention);
    inline bool skipInappropriate(std::string_view message);

    bool mentionExists(const UserMention& mention);
    void addMention(const UserMention& mention);

    void notifyMention(const UserMention& mention);
    void notifyMentions(int mentions);

    arc::Future<bool> doWeHaveInternet();
    arc::Future<> getSpecialLvlSource(LevelType type);
};
