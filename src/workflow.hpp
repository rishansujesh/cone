#pragma once
#include "policy.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace jarvis {
enum class State { queued, waiting, running, completed, failed, canceled };
enum class Priority { interactive, background };
inline const char* stateName(State state) {
    switch (state) {
        case State::queued: return "Queued";
        case State::waiting: return "Waiting for you";
        case State::running: return "Running";
        case State::completed: return "Completed";
        case State::failed: return "Failed";
        case State::canceled: return "Canceled";
    }
    return "";
}

struct Task {
    std::size_t id;
    std::optional<Action> action;
    Priority priority;
    State state;
    std::vector<std::size_t> requiresTasks;
};

// Owned and mutated on the UI thread. Workers return results tagged with the UI generation.
class Workflow {
    std::vector<Task> tasks_;
public:
    static constexpr std::size_t maxTasks = 12;
    const auto& tasks() const { return tasks_; }

    std::size_t add(std::optional<Action> action, Priority priority, State state = State::queued,
                    std::vector<std::size_t> requiresTasks = {}) {
        const auto id = tasks_.size() + 1;
        if (id > maxTasks || (action && !valid(*action)) ||
            std::any_of(requiresTasks.begin(), requiresTasks.end(), [id](auto dep) { return !dep || dep >= id; }))
            return 0;
        tasks_.push_back({id, std::move(action), priority, state, std::move(requiresTasks)});
        return id;
    }

    bool move(std::size_t id, State from, State to) {
        if (!id || id > tasks_.size() || tasks_[id - 1].state != from) return false;
        tasks_[id - 1].state = to;
        return true;
    }

    bool resolve(std::size_t id, Action action) {
        if (!valid(action) || !id || id > tasks_.size()) return false;
        auto& task = tasks_[id - 1];
        if (task.state != State::waiting || !task.action || task.action->tool != Tool::clarify_draft)
            return false;
        task.action = std::move(action);
        task.state = State::queued;
        return true;
    }

    void cancel() {
        for (auto& task : tasks_)
            if (task.state == State::queued || task.state == State::running || task.state == State::waiting)
                task.state = State::canceled;
    }

    std::vector<std::size_t> cancelBlockedDependencies() {
        std::vector<std::size_t> canceled;
        for (auto& task : tasks_) {
            if (task.state != State::queued) continue;
            if (std::any_of(task.requiresTasks.begin(), task.requiresTasks.end(), [&](auto id) {
                    const auto state = tasks_[id - 1].state;
                    return state == State::failed || state == State::canceled;
                })) {
                task.state = State::canceled;
                canceled.push_back(task.id);
            }
        }
        return canceled;
    }

    const Task* next() const {
        const Task* next = nullptr;
        for (const auto& task : tasks_) {
            if (task.state != State::queued ||
                !std::all_of(task.requiresTasks.begin(), task.requiresTasks.end(),
                    [&](auto id) { return tasks_[id - 1].state == State::completed; })) continue;
            if (!next || (next->priority == Priority::background && task.priority == Priority::interactive))
                next = &task;
        }
        return next;
    }
};
}
