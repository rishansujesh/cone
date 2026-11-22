#pragma once
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace jarvis {
enum class Tool { open, quit, windows, search, read, note, remember, capture, focus };
struct Action {
    Tool tool;
    std::string target;
    std::string text;
};

inline std::optional<std::string_view> bundle(std::string_view name) {
    if (name == "Safari") return "com.apple.Safari";
    if (name == "Calculator") return "com.apple.calculator";
    if (name == "TextEdit") return "com.apple.TextEdit";
    if (name == "Finder") return "com.apple.finder";
    return std::nullopt;
}

inline bool valid(const Action& action) {
    if (action.target.size() > 160 || action.text.size() > 2000) return false;
    for (const unsigned char c : action.target)
        if (c < 32 || c == 127) return false;
    for (const unsigned char c : action.text)
        if ((c < 32 && c != 10 && c != 9) || c == 127) return false;
    switch (action.tool) {
        case Tool::open:
        case Tool::focus: return bundle(action.target) && action.text.empty();
        case Tool::quit: return bundle(action.target) && action.target != "Finder" && action.text.empty();
        case Tool::windows:
        case Tool::capture: return action.target.empty() && action.text.empty();
        case Tool::search: return !action.target.empty() && action.text.empty();
        case Tool::remember: return action.target.empty() && !action.text.empty();
        case Tool::read:
        case Tool::note:
            return !action.target.empty() && action.target.front() != '.' &&
                action.target.ends_with(".txt") && action.target.find('/') == std::string::npos &&
                (action.tool == Tool::read ? action.text.empty() : !action.text.empty());
    }
    return false;
}

// An approval belongs to this immutable proposal and can only be consumed once.
class Pending {
    std::optional<Action> action_;
    std::chrono::steady_clock::time_point deadline_;
public:
    explicit Pending(Action action, std::chrono::seconds ttl = std::chrono::seconds(60))
        : action_(std::move(action)), deadline_(std::chrono::steady_clock::now() + ttl) {
        if (!valid(*action_)) throw std::invalid_argument("Action rejected by policy");
    }
    Pending(const Pending&) = delete;
    Pending& operator=(const Pending&) = delete;
    const Action& preview() const { return action_.value(); }
    std::optional<Action> decide(bool yes) {
        auto action = std::exchange(action_, std::nullopt);
        if (!yes || std::chrono::steady_clock::now() >= deadline_) return std::nullopt;
        return action;
    }
};
}
