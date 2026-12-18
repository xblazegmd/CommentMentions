#pragma once

#include <Geode/utils/async.hpp>
#include <Geode/utils/ZStringView.hpp>

#include <UserMention.hpp>

#include <vector>
#include <deque>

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

    void start();
    void save();
private:
    MentionManager();

    geode::async::TaskHolder<> m_pollTask;

    std::deque<UserMention> m_mentions;
    std::vector<UserMention> m_queue;
    std::vector<Source> m_sources;

    arc::Future<> poll();

    arc::Future<geode::Result<>> searchLevelComments(int levelID);
    arc::Future<geode::Result<>> searchGroupChatMessages(int threadID);

    void handleNotifications();
    arc::Future<bool> handleError(std::string err);

    inline bool containsMention(std::string_view message);
    inline bool isOwnMention(const UserMention& mention);
    inline bool skipMention(const UserMention& mention);

    bool mentionExists(const UserMention& mention);
    void addMention(const UserMention& mention);

    void notifyMention(const UserMention& mention);
    void notifyMentions(int mentions);
    void pushNotification(geode::ZStringView title, geode::ZStringView message);

    arc::Future<bool> doWeHaveInternet();
};
