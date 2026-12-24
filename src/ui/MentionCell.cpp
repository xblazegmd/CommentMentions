#include "MentionCell.hpp"

#include <Geode/Geode.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/ButtonBackgroundSprite.hpp>
#include <Geode/ui/Layout.hpp>

#include <Geode/binding/SimplePlayer.hpp>

#include <asp/time/DateTime.hpp>
#include <ctime>

using namespace geode::prelude;

MentionCell* MentionCell::create(const UserMention& mention, float width, bool altBg) {
    auto ret = new MentionCell();
    if (ret->init(mention, width, altBg)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MentionCell::init(const UserMention& mention, float width, bool altBg) {
    if (!CCNode::init()) return false;

    m_mention = mention;

    const CCSize size = { width, 100.f };
    this->setContentSize(size);

    auto bg = CCLayerColor::create(altBg ? ccc4(191, 114, 62, 255) : ccc4(161, 88, 44, 255));
    bg->setContentSize(size);
    this->addChild(bg);

    auto mainLayer = CCLayer::create();
    mainLayer->setID("main-layer");
    mainLayer->setContentSize(size);
    mainLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setGap(7)
            ->setAutoScale(false)
    );

    // Top Bar
    auto topBar = CCLayer::create();
    topBar->setID("title-bar");
    topBar->setContentSize({ width - 20, 22 });

    // Title
    auto titleContainer = CCNode::create();
    titleContainer->setID("title");
    titleContainer->setContentWidth(300);
    titleContainer->setAnchorPoint({ 0, .5f });
    titleContainer->setLayout(
        RowLayout::create()
            ->setGap(7)
            ->setAxisAlignment(AxisAlignment::Start)
            ->setAutoScale(false)
    );

    // Icon
    auto icon = EmoteSprite::createWithName("download");
    icon->setScale(1.2f);
    titleContainer->addChild(icon);

    // Name Label
    auto nameLb = Label::create("Some Chat", "bigFont.fnt");
    nameLb->setScale(.55f);
    titleContainer->addChild(nameLb);

    titleContainer->updateLayout();
    topBar->addChildAtPosition(titleContainer, Anchor::Left);

    // "View" Button
    auto viewSpr = ButtonBackgroundSprite::create("View", "bigFont.fnt");
    viewSpr->setScale(.5f);
    viewSpr->setPadding(Padding::uniform(5));

    auto viewBtn = Button::createWithNode(viewSpr, [this](Button*) {
        geode::createQuickPopup(
            "TODO",
            "todo",
            "OK"
        );
    });
    viewBtn->setAnchorPoint({ 1.f, .5f });
    topBar->addChildAtPosition(viewBtn, Anchor::Right);

    mainLayer->addChild(topBar);

    // Message Cell
    auto messageCell = CCNode::create();
    messageCell->setContentSize({ size.width - 20, 50.f });
    messageCell->setAnchorPoint({ .5f, .5f });

    // Background
    auto cellBG = NineSlice::create("square02_small.png");
    cellBG->setContentSize(messageCell->getContentSize());
    cellBG->setOpacity(70);
    messageCell->addChildAtPosition(cellBG, Anchor::Center);

    // More Options button
    
    // Creating the sprite with a label since RobTop does it this way
    // Also I'm lazy :P
    auto optionsBtn = Button::createWithNode(
        Label::create("...", "bigFont.fnt"),
        [this](Button*) {
            geode::createQuickPopup(
                "TODO",
                "todo",
                "OK"
            );
        }
    );
    optionsBtn->setScale(.4f);
    optionsBtn->setOpacity(150);
    messageCell->addChildAtPosition(optionsBtn, Anchor::TopRight, { -10, -3 });

    // Everything else (w layout spam :D)
    auto container = CCNode::create();
    container->setContentSize({ 300.f, 30.f });
    container->setAnchorPoint({ 0, .5f });
    container->setLayout(
        RowLayout::create()
            ->setGap(20)
            ->setAxisAlignment(AxisAlignment::Start)
            ->setAutoScale(false)
    );

    // Player Icon
    auto gman = GameManager::get();

    auto mentionIcon = SimplePlayer::create(0);
    mentionIcon->updatePlayerFrame(1, IconType::Cube);
    mentionIcon->setColors(gman->colorForIdx(0), gman->colorForIdx(3));
    mentionIcon->setGlowOutline(gman->colorForIdx(3));

    mentionIcon->setScale(.8f);
    container->addChild(mentionIcon);

    // Text Container
    auto textContainer = CCNode::create();
    textContainer->setContentHeight(30.f);
    textContainer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setCrossAxisLineAlignment(AxisAlignment::Start)
            ->setGap(2)
            ->setAutoScale(false)
    );

    auto usernameContainer = CCLayer::create();
    usernameContainer->setContentWidth(200);
    usernameContainer->setLayout(
        RowLayout::create()
            ->setAxisAlignment(AxisAlignment::Start)
            ->setGap(2)
            ->setAutoScale(false)
    );

    // Username
    auto usernameLb = Label::create(m_mention.username, "goldFont.fnt");
    usernameLb->setScale(.5f);
    usernameContainer->addChild(usernameLb);

    // Date
    auto dateLb = Label::create(this->getDateStr(), "chatFont.fnt");
    dateLb->setScale(.4f);
    dateLb->setOpacity(100);
    usernameContainer->addChild(dateLb);

    usernameContainer->updateLayout();
    textContainer->addChild(usernameContainer);

    // Text Area
    auto textArea = SimpleTextArea::create(m_mention.message, "chatFont.fnt");
    textArea->setScale(.8f);
    textArea->setWrappingMode(WORD_WRAP);
    textArea->setMaxLines(2);
    textContainer->addChild(textArea);

    textContainer->updateLayout();
    container->addChild(textContainer);

    container->updateLayout();
    messageCell->addChildAtPosition(container, Anchor::Left, { 24, 0 });

    mainLayer->addChild(messageCell);

    mainLayer->updateLayout();
    this->addChildAtPosition(mainLayer, Anchor::Center);

    return true;
}

std::string MentionCell::getDateStr() {
    auto tm = geode::localtime(m_mention.date.to_time_t());
    auto today = geode::localtime(std::time(nullptr));

    // Very basic but if it works it works ig...
    std::string dayStr;
    if (
        tm.tm_year == today.tm_year &&
        tm.tm_yday == today.tm_yday
    ) {
        dayStr = "Today";
    } else if (
        tm.tm_year == today.tm_year &&
        (tm.tm_yday - 1) == today.tm_yday
    ) {
        dayStr = "Yesterday";
    } else {
        dayStr = fmt::format("{:%m/%d/%y}", tm);
    }

    return fmt::format("{} at {:%H:%M}", dayStr, tm);
}
