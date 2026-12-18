#include "NotificationManager.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/AchievementNotifier.hpp>
#include <Geode/cocos/CCScheduler.h>

#include <string>

using namespace geode::prelude;

NotificationManager* NotificationManager::create() {
    auto ret = new NotificationManager();
    ret->autorelease();
    inst = ret;
    return ret;
}

NotificationManager* NotificationManager::get() {
    return inst;
}

void NotificationManager::pushNotification(std::string title, std::string msg) {
    m_queue.emplace_back(title, msg);
}

void NotificationManager::update(float) {
    if (!Mod::get()->getSettingValue<bool>("show-while-playing") && PlayLayer::get()) return;
    if (!Mod::get()->getSettingValue<bool>("show-on-editor") && LevelEditorLayer::get()) return;

    if (!m_queue.empty()) {
        for (const auto& notif : m_queue) {
            AchievementNotifier::sharedState()->notifyAchievement(
                notif.title.c_str(),
                notif.msg.c_str(),
                "particle_299_001.png",
                true
            );
        }
        m_queue.clear();
    }
}

$on_game(Loaded) {
    geode::queueInMainThread([] {
        CCScheduler::get()->scheduleUpdateForTarget(NotificationManager::create(), INT_MAX, false);
    });
}
