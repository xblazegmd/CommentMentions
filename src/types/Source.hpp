#pragma once

enum class SourceType {
    Level,
    GroupChat
};

struct Source {
    SourceType type;
    int id;
};
