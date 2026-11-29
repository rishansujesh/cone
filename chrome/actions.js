/* global document, window, HTMLElement, HTMLTextAreaElement, InputEvent */
(() => {
    const text = (value) => String(value || "").trim().replace(/\s+/g, " ");
    const name = (element) => text(element.getAttribute("aria-label") ||
        element.getAttribute("title") || element.textContent);
    const visible = (element) => element instanceof HTMLElement && element.getClientRects().length > 0;
    const query = (root, selector) => [...root.querySelectorAll(selector)].filter(visible);
    const one = (matches, description) => {
        if (matches.length !== 1) throw new Error(`Could not identify one ${description}.`);
        return matches[0];
    };
    const until = async (condition, ms = 7000) => {
        const stop = Date.now() + ms;
        while (Date.now() < stop) {
            const value = condition();
            if (value) return value;
            await new Promise((resolve) => setTimeout(resolve, 125));
        }
        return null;
    };

    const linkedInProfile = async () => await until(() => {
        const links = query(document, 'a[href*="/in/"]').filter((el) => /^view (?:my |your )?profile$/i.test(name(el)));
        const targets = [...new Set(links.map((link) => {
            const url = new URL(link.href);
            return url.origin === location.origin && /^\/in\/[\w%.\-]+\/?$/.test(url.pathname)
                ? url.pathname : null;
        }).filter(Boolean))];
        return targets.length ? one(targets, "LinkedIn View Profile link") : null;
    }, 30000).then((profile) => {
        if (!profile) throw new Error("Could not find your profile from the feed. Set your LinkedIn profile URL in Kon.");
        return profile;
    });

    const aboutSection = () => {
        const sections = [];
        for (const heading of query(document, "h2, h3, [role=heading]")) {
            if (text(heading.textContent).toLowerCase() !== "about") continue;
            const section = heading.closest("section");
            if (section && !sections.includes(section)) sections.push(section);
        }
        return sections;
    };
    const aboutDialog = () => query(document, '[role="dialog"], dialog[open]').some(
        (dialog) => query(dialog, 'h1, h2, h3, [role="heading"]').some(
            (h) => /^edit about$/i.test(text(h.textContent))) ||
        /^edit about$/i.test(name(dialog)));
    const openAbout = async (authorize) => {
        const sections = await until(() => {
            const matches = aboutSection();
            return matches.length ? matches : null;
        }, 30000);
        const section = one(sections || [], "LinkedIn About section");
        const edit = one(query(section, "button, a").filter((item) =>
            /^(?:edit|edit about|edit about section)$/i.test(name(item))),
        "edit control inside the LinkedIn About section");
        await authorize();
        edit.click();
        if (!(await until(aboutDialog))) throw new Error("Clicked Edit About, but could not verify that its editor opened.");
        return "LinkedIn’s About editor is open.";
    };

    const userMessages = '[data-message-author-role="user"], [data-user-message-bubble="true"]';
    const composerText = (control) => control instanceof HTMLTextAreaElement ? control.value :
        control.innerText.replace(/\r\n/g, "\n");
    const fillChat = async (prompt, submit, authorize) => {
        const composer = await until(() => {
            const matches = query(document, '#prompt-textarea, [data-composer-markdown][contenteditable=true][role=textbox]');
            return matches.length ? one(matches, "ChatGPT composer") : null;
        }, 45000);
        if (!composer || composerText(composer).trim() ||
            query(document, userMessages).length)
            throw new Error("ChatGPT did not present an empty new chat.");

        await authorize();
        if (composerText(composer).trim() || query(document, userMessages).length)
            throw new Error("The new chat changed before the prompt could be filled.");
        composer.focus();
        if (composer instanceof HTMLTextAreaElement) {
            Object.getOwnPropertyDescriptor(HTMLTextAreaElement.prototype, "value").set.call(composer, prompt);
            composer.dispatchEvent(new InputEvent("input", { bubbles: true, inputType: "insertText", data: prompt }));
        } else if (composer.isContentEditable) {
            // Insert plain text through the editor so its state and input events stay in sync.
            if (!document.execCommand("insertText", false, prompt)) throw new Error("Could not enter the exact prompt.");
        } else {
            throw new Error("The ChatGPT composer is not editable.");
        }
        if (composerText(composer) !== prompt) throw new Error("The composer text did not match the approved prompt.");
        if (!submit) return "The exact prompt is in the ChatGPT composer.";

        const send = await until(() => {
            const candidates = query(document, 'button[data-testid="send-button"], button[aria-label="Send prompt"], button[aria-label="Send"]')
                .filter((button) => !button.disabled && button.getAttribute("aria-disabled") !== "true");
            return candidates.length ? one(candidates, "ChatGPT Send button") : null;
        });
        if (!send || composerText(composer) !== prompt) throw new Error("The approved prompt is ready, but Send could not be verified.");
        await authorize();
        if (composerText(composer) !== prompt) throw new Error("The prompt changed before submission.");
        send.click();
        if (!(await until(() => query(document, userMessages)
            .some((message) => message.innerText.trim() === prompt.trim()), 20000)))
            throw new Error("Clicked Send once, but could not verify it. Check the chat before retrying.");
        return "The approved prompt appeared in the new ChatGPT chat.";
    };

    globalThis.KonActions = { linkedInProfile, openAbout, fillChat };
})();
