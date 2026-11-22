#include "../src/policy.hpp"
#include <cassert>
#include "../src/wake.hpp"
using namespace jarvis;
int main() {
    assert(cone::commandAfterWake("Hey, Cone! Open Calculator") == "Open Calculator");
    assert(cone::commandAfterWake("hey cone") == "");
    assert(!cone::commandAfterWake("hey cones"));
    assert(!cone::commandAfterWake("hey there cone"));
    assert(!cone::commandAfterWake("I saw a cone"));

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
