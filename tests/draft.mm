#import "../src/draft.h"
#include <cassert>

int main() {
    @autoreleasepool {
        auto first = extractDraft(@"Uh, open Calculator, then draft an email to me@example.com, "
            "subject line C++ & notes, and just say: Hey! Here's A+B, exactly.");
        assert(!first.error);
        assert([first.recipient isEqual:@"me@example.com"]);
        assert([first.subject isEqual:@"C++ & notes"]);
        assert([first.body isEqual:@"Hey! Here's A+B, exactly."]);
        assert([first.request hasPrefix:@"Uh, open Calculator"]);
        assert(![first.request containsString:first.body]);

        auto quoted = extractDraft(@"Make me a Gmail draft to me@example.com, message: "
            "“We can talk on Friday and then open the notes.” After that, open Calculator.");
        assert(!quoted.error);
        assert([quoted.body isEqual:@"We can talk on Friday and then open the notes."]);
        assert([quoted.followingCommand isEqual:@"open Calculator."]);

        assert(extractDraft(@"Can you draft an email to Maya and just say hello?").error);
        assert(extractDraft(@"Draft an email to me@example.com and say hi, and then open Chrome.").error);
        assert(!extractDraft(@"Send an email to me@example.com and say hi.").recipient);
        auto chat = extractRequest(@"Can you start a ChatGPT chat and tell it to: Draft an email, then open Chrome?");
        assert([chat.chatPrompt isEqual:@"Draft an email, then open Chrome?"]);
        assert(!chat.recipient && !chat.error && !chat.submitChat);
        auto submit = extractRequest(@"Start a ChatGPT chat and submit this prompt: Make me a study plan.");
        assert(submit.submitChat && [submit.chatPrompt isEqual:@"Make me a study plan."]);
        auto explicitSubmit = extractRequest(@"Submit this exact prompt in a new ChatGPT chat: Reply with OK.");
        assert(explicitSubmit.submitChat && [explicitSubmit.chatPrompt isEqual:@"Reply with OK."]);
        assert(!extractRequest(@"Open ChatGPT").chatPrompt);
        assert(!extractDraft(@"Open Calculator").error);
    }
}
