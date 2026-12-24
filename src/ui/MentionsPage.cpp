#include "MentionsPage.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <XblazeAPI.hpp>
#include <ui/MentionCell.hpp>

#include <arc/future/Future.hpp>
#include <core/MentionManager.hpp>

using namespace geode::prelude;

MentionsPage* MentionsPage::create(NotificationsPage* notificationsPage) {
    auto ret = new MentionsPage();
    if (ret->init(notificationsPage)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MentionsPage::init(NotificationsPage* notificationsPage) {
    if (!Popup::init(440, 290)) return false;
    m_notificationsPage = notificationsPage;
    m_notificationsPage->setVisible(false);

    this->setTitle("Mentions", "bigFont.fnt");

    // Close button
    this->setCloseButtonSpr(CCSprite::createWithSpriteFrameName("GJ_backBtn_001.png"));
    m_closeBtn->setLayoutOptions(
        m_closeBtn->getLayoutOptions<AnchorLayoutOptions>()
            ->setOffset({ 10, -10 })
    );

    // Settings button
    auto settingsBtn = Button::createWithSpriteFrameName(
        "GJ_optionsBtn02_001.png",
        [this](Button*) {
            geode::openSettingsPopup(Mod::get());
        }
    );
    settingsBtn->setScale(.8f);
    m_mainLayer->addChildAtPosition(settingsBtn, Anchor::BottomLeft, { 10.f, 11.f });

    // List
    const CCSize listSize = { 340.f, 196.f };
    
    auto listContainer = CCNode::create();
    listContainer->setID("mentions-list");
    listContainer->setContentSize(listSize);
    listContainer->setAnchorPoint({ .5f, .5f });

    m_list = ScrollLayer::create(listSize);
    m_list->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(0.f));
    m_list->setTouchEnabled(true);
    listContainer->addChildAtPosition(m_list, Anchor::Center);

    auto borders = ListBorders::create();
    // Why can't I just "listSize + 4"
    borders->setContentSize(ccp(listSize.width + 4, listSize.height + 4));
    listContainer->addChildAtPosition(borders, Anchor::Center);

    m_mainLayer->addChildAtPosition(listContainer, Anchor::Center, { 0, -4.f });
    
    this->loadMentions();
    return true;
}

void MentionsPage::loadMentions() {
    auto mentions = MentionManager::get()->getMentions();

    bool alt = false;
    for (const auto& mention : mentions) {
        auto cell = MentionCell::create(mention, m_list->getContentWidth(), alt);
        m_list->m_contentLayer->addChild(cell);
        alt = !alt;
    }

    m_list->m_contentLayer->updateLayout();
    m_list->moveToTop();
}

void MentionsPage::onClose(CCObject* sender) {
    Popup::onClose(sender);
    m_notificationsPage->setVisible(true);
}
