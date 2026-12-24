#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

#include <Geode/modify/NotificationsPage.hpp>

#include <ui/MentionsPage.hpp>

using namespace geode::prelude;

class $modify(NPHook, NotificationsPage) {
    bool init() {
        if (!NotificationsPage::init()) return false;

        auto spr = CircleButtonSprite::createWithSprite("mentionIcon.png"_spr, 1.f, CircleBaseColor::Cyan);
        spr->setScale(.65f);

        auto btn = Button::createWithNode(spr, [this](Button*) {
            MentionsPage::create(this)->show();
        });
        btn->setID("mentions-btn"_spr);
        btn->setPosition(210.f, -257.f);
        m_buttonMenu->addChild(btn);

        return true;
    }
};
