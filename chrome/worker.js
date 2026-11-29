chrome.runtime.onMessage.addListener((message, sender, reply) => {
    if (sender.frameId !== 0 || !Number.isInteger(sender.tab?.id) || !sender.url || !message ||
        !["peek", "claim", "authorize", "report"].includes(message.mode)) return false;
    const url = new URL(sender.url);
    if (url.protocol !== "https:" ||
        !["www.linkedin.com", "chatgpt.com"].includes(url.hostname)) return false;
    // The trusted sender URL wins over any fields received from the page script.
    chrome.runtime.sendNativeMessage("dev.kon.chrome_bridge", { ...message, url: sender.url, tabId: sender.tab.id })
        .then(reply, (error) => {
            console.warn("Kon native messaging:", error.message);
            reply({ ok: false, detail: "Kon’s Chrome host is unavailable." });
        });
    return true;
});
