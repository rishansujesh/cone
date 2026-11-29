(async () => {
    const marker = /^#kon-([0-9a-f]{32})$/.exec(location.hash);
    if (!marker) return;
    const token = marker[1];
    const send = (message) => chrome.runtime.sendMessage({ token, ...message });
    let request;
    try {
        const peek = await send({ mode: "peek" });
        if (!peek?.ok) {
            console.warn("Kon could not open the approved browser request:", peek?.detail);
            return;
        }
        if (peek.action === "linkedin_about" && /^\/feed\/?$/.test(location.pathname)) {
            try {
                const profile = peek.profile || await KonActions.linkedInProfile();
                location.replace(new URL(profile + location.hash, location.origin));
                return;
            } catch (error) {
                // Claim the failed discovery on the feed so the app receives a specific error.
                request = await send({ mode: "claim", discoveryFailed: true });
                if (!request?.ok) return;
                throw error;
            }
        }
        request = await send({ mode: "claim" });
        if (!request?.ok) return;
        history.replaceState(history.state, "", location.pathname + location.search);
        const authorize = async () => {
            const result = await send({ mode: "authorize", action: request.action });
            if (!result?.ok) throw new Error("The Kon approval expired or was canceled.");
        };
        const detail = request.action === "linkedin_about" ? await KonActions.openAbout(authorize) :
            await KonActions.fillChat(request.prompt, request.action === "chat_submit", authorize);
        await send({ mode: "report", action: request.action, status: "completed", detail });
    } catch (error) {
        if (request?.ok)
            await send({ mode: "report", action: request.action, status: "failed",
                detail: String(error.message || error).slice(0, 250) }).catch(() => {});
    }
})();
