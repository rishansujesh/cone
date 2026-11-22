#include "../src/policy.hpp"
#include <cassert>
using namespace jarvis;
int main() {
    assert(valid({Tool::open, "Calculator", ""}));
    assert(!valid({Tool::open, "Terminal", ""}));
    assert(!valid({Tool::quit, "Finder", ""}));
    assert(!valid({Tool::read, "../secrets.txt", ""}));
    assert(!valid({Tool::note, "/tmp/test.txt", "abc"}));
    assert(!valid({Tool::note, "a.txt", std::string(2001, 'a')}));
    assert(!valid({Tool::capture, "Safari", ""}));
    Pending rejected({Tool::note, "test.txt", "hello"});
    assert(!rejected.decide(false));
    assert(!rejected.decide(true));
    Pending approved({Tool::open, "Safari", ""});
    assert(approved.preview().target == "Safari");
    assert(approved.decide(true)->target == "Safari");
    assert(!approved.decide(true));
    Pending expired({Tool::open, "Safari", ""}, std::chrono::seconds(0));
    assert(!expired.decide(true));
}
