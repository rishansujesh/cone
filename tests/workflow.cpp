#include "../src/workflow.hpp"
#include <cassert>
using namespace jarvis;

int main() {
    Workflow queue;
    auto missing = queue.add(Action{Tool::clarify_draft, {}, "Need an address"}, Priority::interactive, State::waiting);
    auto readme = queue.add(Action{Tool::github_read, "ggml-org/llama.cpp", {}}, Priority::background);
    auto chrome = queue.add(Action{Tool::open, "Chrome", {}}, Priority::interactive);
    auto site = queue.add(Action{Tool::website, "GitHub", {}}, Priority::interactive, State::queued, {chrome});
    assert(missing && queue.next()->id == chrome);
    assert(queue.move(chrome, State::queued, State::running));
    assert(queue.next()->id == readme);
    assert(queue.move(chrome, State::running, State::completed));
    assert(queue.next()->id == site);
    assert(queue.move(site, State::queued, State::waiting));
    assert(queue.move(site, State::waiting, State::failed));
    auto blocked = queue.add(Action{Tool::windows, {}, {}}, Priority::interactive, State::queued, {site});
    assert(queue.cancelBlockedDependencies() == std::vector<std::size_t>{blocked});
    assert(queue.next()->id == readme);
    queue.cancel();
    assert(queue.next() == nullptr);
    assert(!queue.move(readme, State::running, State::completed));
    assert(queue.tasks()[missing - 1].state == State::canceled);

    Workflow bounded;
    for (std::size_t i = 0; i < Workflow::maxTasks; ++i)
        assert(bounded.add(Action{Tool::windows, {}, {}}, Priority::interactive));
    assert(!bounded.add(Action{Tool::windows, {}, {}}, Priority::interactive));
    assert(!githubRepository("../private"));
    assert(!websiteURL("https://example.com"));
}
