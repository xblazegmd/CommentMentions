#include "utils.hpp"

#include <Geode/Geode.hpp>

#include <XblazeAPI.hpp>

#include <asp/time/Duration.hpp>
#include <fmt/format.h>
#include <fmt/compile.h>
#include <arc/prelude.hpp>

#include <string>

using namespace geode::prelude;

utils::StringMap<std::string> formatKV(
    const std::string& str,
    geode::utils::StringMap<std::string> map,
    const std::string& sep
) {
    auto kv = xblazeapi::formatResponse(str, sep);

    utils::StringMap<std::string> ret;
    for (const auto& [k, v] : kv) {
        std::string nk = map.contains(k) ? map[k] : k;
        ret[nk] = v;
    }
    return ret;
}

std::vector<std::string> getListSetting(const std::string& setting) {
    auto value = Mod::get()->getSettingValue<std::string>(setting);
    auto split = string::split(value, ",");

    std::vector<std::string> ret;
    for (const auto& item : split) {
        ret.push_back(string::trim(item));
    }
    return ret;
}

void setListSetting(const std::string& setting, const std::vector<std::string> value) {
    auto dat = string::join(value, ", ");
    Mod::get()->setSettingValue(setting, dat);
}

arc::Future<Result<int>> getSpecialID(LevelType type) {
    auto res = co_await xblazeapi::requestGDServers("getGJLevels21.php", xblazeapi::bodyString({
        { "type", utils::numToString(static_cast<int>(type)) },
        { "secret", xblazeapi::SECRET }
    }));
    if (res.isErr()) {
        log::error("{}", res.unwrapErr());
        co_return Err("{}", res.unwrapErr());
    }

    auto daily = string::split(string::split(res.unwrap(), "#")[0], "|")[0];
    auto dailyID = formatKV(daily, {{"1", "daily"}})["daily"];
    auto intDailyID = stoicm(dailyID);

    if (intDailyID.isErr()) {
        co_return Err(intDailyID.unwrapErr());
    }

    co_return Ok(intDailyID.unwrap());
}

arc::Future<> pauseUntilWeHaveInternet() {
    while (true) {
        if (co_await xblazeapi::doWeHaveInternet()) break;
        co_await arc::sleep(asp::Duration::fromSecs(5));
    }
}
