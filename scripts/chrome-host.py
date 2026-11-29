#!/usr/bin/env python3
"""Chrome Native Messaging host for the one-shot Kon queue."""
import json
import os
from pathlib import Path
import re
import struct
import sys
import time
from urllib.parse import urlsplit

HOSTS = {
    "linkedin_about": "www.linkedin.com",
    "chat_fill": "chatgpt.com",
    "chat_submit": "chatgpt.com",
}
TOKEN = re.compile(r"[0-9a-f]{32}\Z")


def handle(request, folder, now=None):
    now = time.time() if now is None else now
    token = request.get("token")
    if not isinstance(token, str) or not TOKEN.fullmatch(token):
        raise ValueError("Invalid request token.")
    mode = request.get("mode")
    tab = request.get("tabId")
    if type(tab) is not int or tab < 0:
        raise ValueError("Missing Chrome tab binding.")
    url = urlsplit(request.get("url", ""))
    if url.scheme != "https" or url.username or url.password or url.port is not None:
        raise ValueError("Unsupported browser page.")

    if mode in {"authorize", "report"}:
        if mode == "report" and request.get("status") not in {"completed", "failed"}:
            raise ValueError("Invalid browser result.")
        action = request.get("action")
        if HOSTS.get(action) != url.hostname:
            raise ValueError("Result came from the wrong site.")
        claim = folder / (token + ".claim")
        with claim.open() as file:
            approved = json.load(file)
        if approved["action"] != action or approved["tabId"] != tab or now > approved["expires"]:
            raise ValueError("Result no longer belongs to an active action.")
        if mode == "authorize":
            if url.path.rstrip("/") != approved["claimedPath"]:
                raise ValueError("Chrome navigated away from the approved page.")
            return {"ok": True}
        message = request.get("detail")
        if not isinstance(message, str) or not message or len(message) > 250:
            raise ValueError("Invalid result message.")
        result = folder / (token + ".result")
        temp = result.with_suffix(".tmp")
        with temp.open("x") as file:
            json.dump({"status": request["status"], "detail": message}, file)
        try:
            os.link(temp, result)
        finally:
            temp.unlink(missing_ok=True)
        return {"ok": True}

    if mode not in {"peek", "claim"}:
        raise ValueError("Unsupported request operation.")
    pending = folder / (token + ".request")
    with pending.open() as file:
        approved = json.load(file)
    action = approved.get("action")
    if HOSTS.get(action) != url.hostname or now > approved["expires"]:
        raise ValueError("Request is expired or belongs to a different site.")
    if action == "linkedin_about":
        profile = approved.get("profile")
        current = url.path.rstrip("/")
        if profile and current != profile.rstrip("/") and not (current == "/feed" and (mode == "peek" or request.get("discoveryFailed") is True)):
            raise ValueError("LinkedIn profile did not match the approved profile.")
        if (mode == "claim" and not re.fullmatch(r"/in/[A-Za-z0-9_%.-]+", current)
                and not (current == "/feed" and request.get("discoveryFailed") is True)):
            raise ValueError("The editor action requires a LinkedIn profile page.")
    elif url.path != "/":
        raise ValueError("ChatGPT must be on the new-chat page.")
    if mode == "peek":
        return {"ok": True, "action": action, "profile": approved.get("profile")}
    if action.startswith("chat_"):
        prompt = approved.get("prompt")
        if not isinstance(prompt, str) or not prompt or len(prompt.encode()) > 2000:
            raise ValueError("Invalid prompt.")
    # Chrome can deliver the same marker to several tabs. Rename grants one claim.
    claim = folder / (token + ".claim")
    os.rename(pending, claim)
    approved.update(tabId=tab, claimedPath=url.path.rstrip("/"))
    # r+ cannot recreate the reservation if Kon deleted it during cancellation.
    with claim.open("r+") as file:
        json.dump(approved, file)
        file.truncate()
    return {"ok": True, "action": action, "prompt": approved.get("prompt")}


def main():
    os.umask(0o077)
    folder = Path.home() / "Library/Application Support/JARVIS/browser"
    try:
        header = sys.stdin.buffer.read(4)
        if len(header) != 4:
            return
        size, = struct.unpack("=I", header)
        if not 1 <= size <= 8192:
            raise ValueError("Invalid native message length.")
        packet = json.loads(sys.stdin.buffer.read(size))
        if not isinstance(packet, dict):
            raise ValueError("Invalid native message.")
        response = handle(packet, folder)
    except (OSError, ValueError, KeyError, TypeError) as error:
        response = {"ok": False, "detail": str(error) if isinstance(error, ValueError)
                    else "The approved Kon request is unavailable."}
    body = json.dumps(response).encode()
    sys.stdout.buffer.write(struct.pack("=I", len(body)) + body)
    sys.stdout.buffer.flush()


if __name__ == "__main__":
    main()
