#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>

#include <Geode/binding/NotificationsPage.hpp>

class MentionsPage : public geode::Popup {
public:
    static MentionsPage* create(NotificationsPage* notificationsPage);
private:
    NotificationsPage* m_notificationsPage;

    geode::ScrollLayer* m_list;

    bool init(NotificationsPage* notificationsPage);

    void loadMentions();

    void onClose(CCObject* sender) override;
};
