#pragma once

#include <string_view>

namespace filtering {
    bool isInappropriate(std::string_view message);
    bool hasBlacklistedWords(std::string_view message);

    bool isUserHidden(std::string_view username);
}
