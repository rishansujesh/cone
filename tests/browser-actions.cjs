const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const vm = require("node:vm");

class Element {
    constructor(value = "", attributes = {}) {
        this.textContent = this.innerText = value;
        this.attributes = attributes;
        this.children = new Map();
    }
    getAttribute(key) { return this.attributes[key] || null; }
    getClientRects() { return [{}]; }
    querySelectorAll(selector) { return this.children.get(selector) || []; }
    focus() {}
    dispatchEvent() {}
}
class Textarea extends Element {
    set value(text) { this.textContent = text; }
    get value() { return this.textContent; }
}
const code = fs.readFileSync(path.join(__dirname, "../chrome/actions.js"), "utf8");
const fixture = (host) => {
    const document = new Element();
    let now = 0;
    const context = vm.createContext({
        document, location: { origin: "https://" + host }, URL,
        HTMLElement: Element, HTMLTextAreaElement: Textarea,
        InputEvent: class {},
        Date: { now: () => now },
        setTimeout(callback, delay) { now += delay; callback(); }
    });
    vm.runInContext(code, context);
    return { document, actions: context.KonActions };
};

test("LinkedIn chooses the About section edit control and verifies the editor", async () => {
    const { document, actions } = fixture("www.linkedin.com");
    const about = new Element("About");
    const section = new Element();
    const edit = new Element("", { "aria-label": "Edit about" });
    const dialog = new Element("", { "aria-label": "Edit about" });
    const dialogs = '[role="dialog"], dialog[open]';
    about.closest = (selector) => selector === "section" ? section : null;
    document.children.set("h2, h3, [role=heading]", [about]);
    section.children.set("button, a", [edit]);
    edit.click = () => document.children.set(dialogs, [dialog]);
    assert.match(await actions.openAbout(async () => {}), /editor is open/);
    section.children.set("button, a", [edit, edit]);
    await assert.rejects(actions.openAbout(async () => {}), /identify one edit control/);
});

test("ChatGPT fills verbatim and clicks Send only with submission authorization", async () => {
    const { document, actions } = fixture("chatgpt.com");
    const prompt = "Make me a plan. Keep A+B & punctuation.";
    const composer = new Textarea();
    const send = new Element();
    let clicks = 0;
    const messages = '[data-message-author-role="user"], [data-user-message-bubble="true"]';
    document.children.set("#prompt-textarea, [data-composer-markdown][contenteditable=true][role=textbox]", [composer]);
    document.children.set('button[data-testid="send-button"], button[aria-label="Send prompt"], button[aria-label="Send"]', [send]);
    send.click = () => {
        clicks++;
        document.children.set(messages, [new Element(composer.value)]);
    };
    assert.match(await actions.fillChat(prompt, false, async () => {}), /in the ChatGPT composer/);
    assert.equal(composer.value, prompt);
    assert.equal(clicks, 0);
    await assert.rejects(actions.fillChat(prompt, true, async () => {}), /empty new chat/);

    composer.value = "";
    let checks = 0;
    await assert.rejects(actions.fillChat(prompt, true, async () => {
        if (++checks === 2) throw new Error("Approval canceled.");
    }), /Approval canceled/);
    assert.equal(clicks, 0);

    composer.value = "";
    assert.match(await actions.fillChat(prompt, true, async () => {}), /appeared in the new/);
    assert.equal(clicks, 1);
});
