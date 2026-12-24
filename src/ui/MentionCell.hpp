#pragma once

#include <Geode/cocos/base_nodes/CCNode.h>
#include <types/UserMention.hpp>

#include <ctime>

class MentionCell : public cocos2d::CCNode {
public:
    static MentionCell* create(const UserMention& mention, float width, bool altBg);
private:
    UserMention m_mention;
    cocos2d::CCLayer* m_mainLayer;

    bool init(const UserMention& mention, float width, bool altBg);

    std::string getDateStr();
};
