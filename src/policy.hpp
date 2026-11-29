#pragma once
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace jarvis {
enum class Tool { open, quit, windows, search, read, note, remember, capture, focus, draft, website, github_read, youtube_subtitle, linkedin_about, chat_prompt, chat_submit, clarify_draft };
struct Action {
    Tool tool;
    std::string target;
    std::string text;
    std::string subject{};
};

inline std::optional<std::string_view> bundle(std::string_view name) {
    if (name == "Chrome") return "com.google.Chrome";
    if (name == "Safari") return "com.apple.Safari";
    if (name == "Calculator") return "com.apple.calculator";
    if (name == "TextEdit") return "com.apple.TextEdit";
    if (name == "Finder") return "com.apple.finder";
    return std::nullopt;
}

inline std::optional<std::string_view> websiteURL(std::string_view name) {
    if (name == "GitHub") return "https://github.com/";
    if (name == "LinkedIn") return "https://www.linkedin.com/feed/";
    if (name == "ChatGPT") return "https://chatgpt.com/";
    if (name == "YouTube") return "https://www.youtube.com/";
    if (name == "Gmail") return "https://mail.google.com/";
    return std::nullopt;
}

inline bool githubRepository(std::string_view value) {
    const auto slash = value.find('/');
    return slash > 0 && slash != std::string_view::npos && slash + 1 < value.size() &&
        value.find('/', slash + 1) == std::string_view::npos &&
        value.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-/") == std::string_view::npos &&
        value.substr(0, slash) != "." && value.substr(0, slash) != ".." &&
        value.substr(slash + 1) != "." && value.substr(slash + 1) != "..";
}

inline bool youtubeID(std::string_view id) {
    return id.size() == 11 &&
        id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") == std::string_view::npos;
}

inline bool valid(const Action& action) {
    if (action.subject.size() > 200 || (action.tool != Tool::draft && !action.subject.empty())) return false;
    for (const unsigned char c : action.subject)
        if (c < 32 || c == 127) return false;
    if (action.target.size() > 160 || action.text.size() > 2000) return false;
    for (const unsigned char c : action.target)
        if (c < 32 || c == 127) return false;
    for (const unsigned char c : action.text)
        if ((c < 32 && c != 10 && c != 9) || c == 127) return false;
    switch (action.tool) {
        case Tool::youtube_subtitle: return youtubeID(action.target) && action.text.empty();
        case Tool::linkedin_about: return action.target.empty() && action.text.empty();
        case Tool::chat_submit:
        case Tool::chat_prompt: return action.target.empty() && !action.text.empty();
        case Tool::website: return websiteURL(action.target) && action.text.empty();
        case Tool::github_read: return githubRepository(action.target) && action.text.empty();
        case Tool::clarify_draft: return action.target.empty() && !action.text.empty();
        case Tool::draft: {
            const auto at = action.target.find('@');
            return at != 0 && at != std::string::npos && at + 1 < action.target.size() &&
                action.target.find('@', at + 1) == std::string::npos &&
                action.target.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._%+-@") == std::string::npos &&
                !action.text.empty();
        }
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
