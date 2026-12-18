#pragma once

#include <Geode/cocos/base_nodes/CCNode.h>

#include <deque>
#include <string>

class NotificationManager : public cocos2d::CCNode {
public:
    struct Notification {
        std::string title;
        std::string msg;
    };

    static NotificationManager* create();
    static NotificationManager* get();

    void pushNotification(std::string title, std::string msg);
private:
    static inline NotificationManager* inst = nullptr;

    std::deque<Notification> m_queue;

    void update(float);
};
