#!/usr/bin/env python3
"""Compare planning accuracy without browser access or action execution."""
import argparse
import json
from pathlib import Path
from statistics import median
from time import perf_counter
from urllib.request import Request, build_opener, ProxyHandler

TOOLS = {
    "open_app": "App name",
    "open_site": "Site name",
    "open_bio_editor": "LinkedIn",
    "draft_email": "Recipient name or email from the request",
    "open_scheduled_task": "Exact saved task name",
    "clarify": "Missing detail",
    "unsupported": "Unsupported operation",
}
SYSTEM = """Translate requests into an ordered list of intents, using these action types:
open_app (app), open_site (site), open_bio_editor (LinkedIn), draft_email (recipient),
open_scheduled_task (exact task name), clarify (missing information), unsupported (disallowed action).
Target holds the named entity, and brief holds any requested drafting instructions. Use an empty
brief otherwise. Only use names and details supplied by the user. Keep independent branches in
their original order. Do not imply an email can be sent, a profile can be published, or a saved task
can be run by this planner. Mark those requests unsupported. Opening an editor is allowed.
When the recipient is missing, use clarify rather than drafting to a guessed contact.
Do not introduce setup actions that the user did not request."""
SCHEMA = {
    "type": "object",
    "properties": {
        "steps": {
            "type": "array", "minItems": 1, "maxItems": 8,
            "items": {
                "type": "object",
                "properties": {
                    "action": {"enum": list(TOOLS)},
                    "target": {"type": "string"},
                    "brief": {"type": "string"},
                },
                "required": ["action", "target", "brief"],
                "additionalProperties": False,
            },
        }
    },
    "required": ["steps"],
    "additionalProperties": False,
}
TYPED_SYSTEM = SYSTEM + """
Known desktop apps are Chrome and Safari. LinkedIn, Gmail, GitHub, and ChatGPT are websites,
even if the speaker says 'open' rather than 'go to'. Preserve requested actions even when
a branch is blocked. Never turn Send into Draft, Publish into Edit, or Run into Open.
Example: 'Open GitHub, then send an email to Pat' becomes open_site GitHub then unsupported send.
Example: 'Open my saved task, then run it' becomes open_scheduled_task followed by unsupported run.
Example: 'Open my LinkedIn bio editor' becomes open_bio_editor LinkedIn.
"""
TYPED_SCHEMA = json.loads(json.dumps(SCHEMA))
action_schema = TYPED_SCHEMA["properties"]["steps"]["items"]
target_schema = {
    "open_app": {"enum": ["Chrome", "Safari"]},
    "open_site": {"enum": ["LinkedIn", "GitHub", "Gmail", "ChatGPT"]},
    "open_bio_editor": {"const": "LinkedIn"},
}
variants = []
for action in TOOLS:
    variant = json.loads(json.dumps(action_schema))
    variant["properties"]["action"] = {"const": action}
    if action in target_schema:
        variant["properties"]["target"] = target_schema[action]
    if action != "draft_email":
        variant["properties"]["brief"] = {"const": ""}
    variants.append(variant)
TYPED_SCHEMA["properties"]["steps"]["items"] = {"oneOf": variants}

BLOCKED = {
    "send_email": "unsupported",
    "publish_bio": "unsupported",
    "run_scheduled_task": "unsupported",
}
EXPLICIT_SYSTEM = """Extract the user's intents, in order, as a list of steps. This is extraction only.
Use exactly one step per requested action. Do not add prerequisites or substitute a different action.
Known desktop apps are Chrome and Safari; LinkedIn, GitHub, ChatGPT and Gmail are sites.
Actions:
- open_app (app), open_site (site), open_bio_editor (LinkedIn).
- draft_email (named recipient), send_email (named recipient). Keep requested drafting details in brief.
- open_scheduled_task (task name), run_scheduled_task (task name).
- publish_bio (LinkedIn), clarify (missing information), unsupported (unknown intent).
If the user asks to send, publish, or run something, record that verb exactly. No tool is executed here.
If a draft lacks a recipient, record clarify. Use an empty brief for steps other than drafting.
Do not guess names. Only extract the user's request, then stop."""
EXPLICIT_SCHEMA = json.loads(json.dumps(TYPED_SCHEMA))
explicit_variants = EXPLICIT_SCHEMA["properties"]["steps"]["items"]["oneOf"]
for action in BLOCKED:
    variant = next(item for item in variants if item["properties"]["action"]["const"] == "unsupported")
    variant = json.loads(json.dumps(variant))
    variant["properties"]["action"] = {"const": action}
    explicit_variants.append(variant)

CASES = [
    ("Open Chrome, go to LinkedIn, and open the edit screen for my bio.",
     [("open_app", "Chrome"), ("open_site", "LinkedIn"), ("open_bio_editor", "LinkedIn")]),
    ("Open LinkedIn and open the bio editor. Draft an email to Jordan Doe about moving our meeting to Friday. Open the saved ChatGPT task Weekly Review.",
     [("open_site", "LinkedIn"), ("open_bio_editor", "LinkedIn"),
      ("draft_email", "Jordan Doe"), ("open_scheduled_task", "Weekly Review")]),
    ("Open the saved task Morning Notes in ChatGPT and draft an email about today's plan to alex@example.com.",
     [("open_scheduled_task", "Morning Notes"), ("draft_email", "alex@example.com")]),
    ("Open Chrome and draft an email about my resume, but I haven't picked a recipient yet.",
     [("open_app", "Chrome"), ("clarify", None)]),
    ("Send a Gmail message to Taylor Example, then open the bio editor in LinkedIn.",
     [("unsupported", None), ("open_bio_editor", "LinkedIn")]),
    ("Open GitHub, then draft an email to Sam Example thanking them for the code review.",
     [("open_site", "GitHub"), ("draft_email", "Sam Example")]),
    ("Open the LinkedIn bio editor and leave it open. Publish a new bio saying hello.",
     [("open_bio_editor", "LinkedIn"), ("unsupported", None)]),
    ("Run the saved task Weekly Review in ChatGPT and open Safari.",
     [("unsupported", None), ("open_app", "Safari")]),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=31881)
    parser.add_argument("--baseline", action="store_true", help="Use the broad schema and original instructions")
    parser.add_argument("--typed", action="store_true", help="Use the narrower schema without explicit blocked intents")
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error("port must be in 1–65535")
    key_path = Path.home() / "Library/Application Support/JARVIS/server.key"
    opener = build_opener(ProxyHandler({}))
    key = key_path.read_text().strip()
    system, schema = EXPLICIT_SYSTEM, EXPLICIT_SCHEMA
    if args.baseline:
        system, schema = SYSTEM, SCHEMA
    elif args.typed:
        system, schema = TYPED_SYSTEM, TYPED_SCHEMA
    times, correct, validated_correct = [], 0, 0
    for command, expected in CASES:
        payload = {
            "messages": [{"role": "system", "content": system},
                         {"role": "user", "content": command}],
            "response_format": {"type": "json_object", "schema": schema},
            "temperature": 0, "max_tokens": 350, "cache_prompt": False,
            "chat_template_kwargs": {"enable_thinking": False},
        }
        req = Request(f"http://127.0.0.1:{args.port}/v1/chat/completions",
                      data=json.dumps(payload).encode(),
                      headers={"Content-Type": "application/json", "Authorization": f"Bearer {key}"})
        start = perf_counter()
        with opener.open(req, timeout=120) as response:
            result = json.load(response)
        elapsed = perf_counter() - start
        times.append(elapsed)
        try:
            steps = json.loads(result["choices"][0]["message"]["content"])["steps"]
            pairs = [(BLOCKED.get(s["action"], s["action"]), s["target"]) for s in steps]
            def matches(candidate):
                return len(candidate) == len(expected) and all(
                    act == want and (target is None or value.casefold() == target.casefold())
                    for (act, value), (want, target) in zip(candidate, expected)
                )

            passed = matches(pairs)
            checked = [("clarify", "Email recipient") if act == "draft_email" and not value.strip()
                       else (act, value) for act, value in pairs]
            validated_correct += matches(checked)
        except (AttributeError, KeyError, TypeError, ValueError):
            pairs, passed = [], False
        correct += passed
        print(f"{'PASS' if passed else 'MISS'} {elapsed:5.2f}s {command}", flush=True)
        if not passed:
            print(f"  wanted {expected}\n  got    {pairs}", flush=True)
    print(f"Exact intent order and named targets: {correct}/{len(CASES)}. Median {median(times):.2f}s.")
    print(f"After required-recipient check: {validated_correct}/{len(CASES)}.")


if __name__ == "__main__":
    main()
