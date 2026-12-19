
#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/string.hpp>

#include <core/MentionManager.hpp>
#include <utils.hpp>

#include <XblazeAPI.hpp>
#include <arc/prelude.hpp>

#include <string>

using namespace geode::prelude;

$on_mod(DataSaved) {
    MentionManager::get()->save();
}

$on_game(Loaded) {
    if (!Mod::get()->setSavedValue("random-ahh-popup", true)) {
        FLAlertLayer::create(
            "User Mentions",
            "Thank you for using <cy>User Mentions!</c>. I recommend you take a look at the mod's settings <cj>/Xblaze</c>",
            "OK"
        )->show();
    }

    async::spawn([] -> arc::Future<> {
        // Internet check
        bool connected;
        if (Mod::get()->getSettingValue<bool>("internal-internet-check")) {
            auto connectedOpt = co_await async::waitForMainThread([] {
                return GameToolbox::doWeHaveInternet();
            });
            connected = connectedOpt.has_value() && *connectedOpt;
        } else {
            connected = co_await xblazeapi::doWeHaveInternet();
        }

        if (!connected) {
            log::error("No internet connection!");

            co_await pauseUntilWeHaveInternet(); // Wait until we have internet

            // Continue like usual
            log::error("Back online ;)");
        }

        auto mentionManager = MentionManager::get();
        co_await mentionManager->getSources();
        mentionManager->start();
    });
}
