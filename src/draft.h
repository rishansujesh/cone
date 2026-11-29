#pragma once
#import <Foundation/Foundation.h>

struct DraftInput {
    NSString* request = nil;
    NSString* recipient = nil;
    NSString* subject = nil;
    NSString* body = nil;
    NSString* followingCommand = nil;
    NSString* chatPrompt = nil;
    bool submitChat = false;
    NSString* error = nil;
};

// The planner sees the intent, but the subject and body come directly from the input.
static DraftInput extractDraft(NSString* command) {
    DraftInput result;
    result.request = command;
    auto pattern = [](NSString* source) {
        return [NSRegularExpression regularExpressionWithPattern:source
            options:NSRegularExpressionCaseInsensitive error:nil];
    };
    auto match = [&](NSString* expression, NSRange range) {
        return [pattern(expression) firstMatchInString:command options:0 range:range];
    };
    const NSRange all = NSMakeRange(0, command.length);
    NSString* draftIntent = @"\\b(?:(?:gmail|e-mail|email)\\s+draft\\b|(?:draft|compose|write(?: up)?)\\b(?=[^.!?]{0,45}\\b(?:email|e-mail|gmail)\\b))";
    NSTextCheckingResult* intent = match(draftIntent, all);
    if (!intent) return result;
    result.request = [NSString stringWithFormat:@"%@draft a Gmail email with the provided exact text",
        [command substringToIndex:intent.range.location]];


    NSRange rest = NSMakeRange(NSMaxRange(intent.range), command.length - NSMaxRange(intent.range));
    NSTextCheckingResult* body = match(@"\\b(?:message|body)\\s*(?::|is\\s*[:,]?)\\s*|\\b(?:just say|it should say|have it say|and say)\\s*[:,]?\\s*", rest);
    if (!body) {
        result.error = @"What should the email say? Introduce the exact words with “message:” or “just say”.";
        return result;
    }
    NSRange envelope = NSMakeRange(rest.location, body.range.location - rest.location);
    NSTextCheckingResult* subject = match(@"\\bsubject(?:\\s+(?:line|is|should be|of|called))*\\s*[:,]?\\s*(.+?)\\s*(?:[.,;]\\s*)?(?:\\band\\s+)?$", envelope);
    const NSUInteger beforeSubject = subject ? subject.range.location : body.range.location;
    NSRange addressRange = NSMakeRange(rest.location, beforeSubject - rest.location);
    NSArray* addresses = [pattern(@"[a-z0-9._%+-]+@[a-z0-9.-]+\\.[a-z]{2,}") matchesInString:command options:0 range:addressRange];
    if (addresses.count != 1)
        result.error = @"Which email address should receive the draft? Give one exact address.";
    else if (match(@"\\b(?:cc|bcc)\\b", addressRange))
        result.error = @"This draft supports one To address. Remove CC and BCC from the request.";
    else result.recipient = [command substringWithRange:[addresses.firstObject range]];
    result.subject = subject ? [command substringWithRange:[subject rangeAtIndex:1]] : @"";
    NSUInteger bodyStart = NSMaxRange(body.range);
    NSString* tail = [command substringFromIndex:bodyStart];
    NSString* suffix = @"";
    if ([tail hasPrefix:@"\""] || [tail hasPrefix:@"“"]) {
        NSString* closing = [tail hasPrefix:@"“"] ? @"”" : @"\"";
        NSRange end = [tail rangeOfString:closing options:0 range:NSMakeRange(1, tail.length - 1)];
        if (end.location == NSNotFound) {
            result.error = @"Close the quote around the email text.";
            return result;
        }
        result.body = [tail substringWithRange:NSMakeRange(1, end.location - 1)];
        suffix = [tail substringFromIndex:NSMaxRange(end)];
        if (match(draftIntent,
                  NSMakeRange(command.length - suffix.length, suffix.length))) {
            result.error = @"Give each Gmail draft as a separate request.";
            return result;
        }
    } else {
        if (match(@"\\b(?:and then|after that)\\s+(?:open|launch|quit|close|draft|show|list|send|publish)\\b",
                  NSMakeRange(bodyStart, command.length - bodyStart))) {
            result.error = @"Put the exact email text in quotes if another action follows it.";
            return result;
        }
        result.body = tail;
    }
    if (!result.body.length) {
        result.error = @"What exact text should go in the email?";
        return result;
    }

    result.followingCommand = [suffix stringByReplacingOccurrencesOfString:
        @"^[\\s,.;]*(?:(?:and then|after that|then|and)\\b[\\s,:]*)?"
        withString:@"" options:NSRegularExpressionSearch | NSCaseInsensitiveSearch
        range:NSMakeRange(0, suffix.length)];
    return result;
}

// Text after the prompt delimiter is data, even when it contains email or app commands.
static DraftInput extractRequest(NSString* input) {
    NSRegularExpression* chat = [NSRegularExpression regularExpressionWithPattern:
        @"\\A(?:hey (?:kon|cone)[, ]+)?(?:please |could you |can you )?"
         "(?:start|open) (?:a )?(?:new )?chatgpt (?:chat|conversation)\\s*(?:and )?"
         "(tell it to|ask it to|with (?:this )?prompt|submit(?: (?:this|the) prompt)?)\\s*:?[ \\t]*"
        options:NSRegularExpressionCaseInsensitive error:nil];
    NSTextCheckingResult* start = [chat firstMatchInString:input options:0 range:NSMakeRange(0, input.length)];
    if (!start) {
        NSRegularExpression* submit = [NSRegularExpression regularExpressionWithPattern:
            @"\\A(?:hey (?:kon|cone)[, ]+)?(?:please |could you |can you )?"
             "(submit) (?:this|the) (?:exact )?prompt (?:in|to) (?:a )?(?:new )?chatgpt "
             "(?:chat|conversation)\\s*:[ \\t]*"
            options:NSRegularExpressionCaseInsensitive error:nil];
        start = [submit firstMatchInString:input options:0 range:NSMakeRange(0, input.length)];
    }
    if (!start || NSMaxRange(start.range) == input.length) return extractDraft(input);
    DraftInput result;
    result.request = input;
    result.chatPrompt = [input substringFromIndex:NSMaxRange(start.range)];
    result.submitChat = [[[input substringWithRange:[start rangeAtIndex:1]] lowercaseString] hasPrefix:@"submit"];
    return result;
}
