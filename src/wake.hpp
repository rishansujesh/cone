#pragma once
#include <cctype>
#include <optional>
#include <string>
#include <string_view>

namespace cone {
inline std::optional<std::string> commandAfterWake(std::string_view transcript) {
    size_t pos = 0;
    auto word = [&]() -> std::string {
        while (pos < transcript.size() && !std::isalnum(static_cast<unsigned char>(transcript[pos]))) ++pos;
        const auto start = pos;
        while (pos < transcript.size() && std::isalnum(static_cast<unsigned char>(transcript[pos]))) ++pos;
        std::string result(transcript.substr(start, pos - start));
        for (auto& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return result;
    };
    std::string previous;
    while (pos < transcript.size()) {
        auto current = word();
        if (previous == "hey" && current == "cone") {
            while (pos < transcript.size() && !std::isalnum(static_cast<unsigned char>(transcript[pos]))
                   && static_cast<unsigned char>(transcript[pos]) < 128) ++pos;
            return std::string(transcript.substr(pos));
        }
        previous = current;
    }
    return std::nullopt;
}
}
