# Cone

A local macOS assistant with a C++20 core. Type a request or record it. The model proposes an action, Cone shows the exact operation, and macOS receives it only after you approve.

## Run it

On Apple Silicon with macOS 14 or later:

```sh
xcode-select --install  # only if Command Line Tools are missing
brew install llama.cpp whisper-cpp
./scripts/download-models
make
./scripts/serve 9b
```

Leave that terminal running. In another terminal in this folder, run `open build/Cone.app`.

Open **Cone** in the macOS menu bar and enable **Listen for “Hey Cone”**. Allow Microphone and Speech Recognition when macOS asks. Try **“Hey Cone, open Calculator”**. The avatar appears while you speak and shows the proposed action afterward. Choose **Approve** to execute short actions and **Review action** to see the full details of longer ones. Toggle **Spoken replies** from the same menu. Wake listening starts off each time you launch the app.

For typed commands, try **Open Calculator**, **List visible windows**, **Create a note named ideas.txt containing test local caching**, or **Read the text in a window**. Choose **Record**, speak, then **Stop recording** to transcribe a command. Check the transcript before hitting **Propose**. Ask for several actions in one request, then use **Review action** to approve each step in order. Cancel stops the queue. A failed prerequisite blocks its dependent steps, and independent work can continue. For window text, approve the operation and select a window in the macOS picker.

`make test sanitize` runs the C++ approval tests with an additional undefined-behavior sanitizer pass, including replay, expiry, unsupported apps, and escaping the notes directory. With the server running, `./scripts/smoke` checks actual model proposals without executing them.

- **Apps:** open, focus, or request a normal quit for supported apps (Safari, Chrome, Calculator, TextEdit, Finder). Finder cannot be quit through Cone.
- **Files:** search, read, and create plain-text files in `~/Library/Application Support/JARVIS/Notes`. An existing note cannot be overwritten.
- **Memory:** “Remember that my Cone testing project is called Atlas.” The approved fact is stored in the local SQLite database and can be retrieved by keyword on a related request.
- **Screen:** list visible windows or select one for local OCR. macOS may limit some window titles or require permission.
- **History:** the app shows the action previews, results, and inference metrics for the current session. The server log is separate.

[How the pieces fit together](docs/design.md) · [Run the performance experiments](docs/performance.md)

## Gmail compose

Set the Google account Kon should use with
`defaults write dev.rishansujesh.jarvis GmailAccount -string you@example.com`, then restart Cone.
Sign in to that account in Chrome. Kon matches the account to a single Chrome profile.

Try “Could you draft an email to you@example.com, subject line Interview prep, and just say:
Hi, are you free Friday?” Kon takes the recipient and text from the transcript and previews the
full draft. If you want another action after the email, put the email body in quotes in the transcript.
An approved action opens Gmail compose. Check Gmail’s Drafts folder and confirm the result in Cone. Cone records the handoff before opening Chrome to prevent an automatic duplicate. Choose “I checked and there is no draft” to clear that reservation and review a retry.
Kon currently has no Gmail send action.

## Read public captions or stage a ChatGPT prompt

Install the optional caption adapter with
`uv tool install https://github.com/Panniantong/Agent-Reach/archive/refs/tags/v1.6.1.zip`.
Cone calls only the public YouTube subtitle action on the exact video you supplied.
Ask “Could you read the captions for https://youtu.be/jNQXAC9IVRw?” and approve the read.

Ask “Start a ChatGPT chat and tell it to: Make me a study plan for my upcoming AMD interview.”
After approval, the Chrome bridge opens a new chat and fills the exact prompt. See the Chrome setup below.

## Connect Chrome for LinkedIn and ChatGPT

Run `./scripts/install-chrome-host.py` once from this checkout. In the Chrome profile Kon uses, open `chrome://extensions`, enable **Developer mode**, click **Load unpacked**, then choose the `chrome` folder from this checkout. Chrome grants the bridge page access only on LinkedIn’s feed and profile pages and the ChatGPT new chat page. The extension acts on a short-lived request from Kon and reports the result back to Activity.

- Say “Open the About editor on my LinkedIn profile.” Kon follows a unique **View profile** link from the feed, then finds **Edit** inside **About**. If LinkedIn does not expose the link, set your own profile URL explicitly with `defaults write dev.rishansujesh.jarvis LinkedInProfileURL -string https://www.linkedin.com/in/your-profile/` and restart Kon.
- Say “Start a ChatGPT chat and tell it to: Make me a study plan for my upcoming AMD interview.” Kon fills the exact prompt after approval.
- To send it in the new chat, say “Start a ChatGPT chat and submit this prompt: Make me a study plan for my upcoming AMD interview.” Kon previews the exact text and requires approval. ChatGPT can restore an earlier draft in a new tab. Kon stops if the composer already has text. If submission cannot be confirmed, check the chat before trying again.

`make test-browser` checks the native request protocol and both actions against page fixtures.

## Switching models

Stop the running server with Ctrl-C before starting another. Run `./scripts/serve 9b`
for Qwen3.5-9B, or `./scripts/serve 4b` for the smaller model.
Download the optional 4B model with `./scripts/download-models --with-4b`.
A compatible local GGUF can be tried with `./scripts/serve /absolute/path/model.gguf`.
The server loads one model at a time. Check the model's license and runtime compatibility,
then run `./scripts/smoke` and `python3 scripts/bench-planner.py` to compare its actual
action choices. Different model chat templates and structured-output behavior may require
prompt changes. Use `build/Cone.app/Contents/MacOS/cone --dry-run-workflow "Open Calculator, then list my windows"` to inspect the app planner without running any actions.

To download a larger candidate, run `python3 scripts/download-candidates.py qwen`
or `python3 scripts/download-candidates.py gemma`. The downloader retries after
a Wi-Fi drop and keeps received ranges in `build/<model>.gguf/`. Run the same
command after stopping the process to pick up from disk. Leave those files in
place until the final GGUF passes its SHA-256 check and appears in `models/`.
