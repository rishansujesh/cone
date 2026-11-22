# Cone

A local macOS assistant with a C++20 core. Type a request or record it. The model proposes an action, Cone shows the exact operation, and macOS receives it only after you approve.

## Run it

On Apple Silicon with macOS 14 or later:

```sh
xcode-select --install  # only if Command Line Tools are missing
brew install llama.cpp whisper-cpp
./scripts/download-models
make
./scripts/serve
```

Leave that terminal running. In another terminal in this folder, run `open build/Cone.app`.

Open **Cone** in the macOS menu bar and enable **Listen for “Hey Cone”**. Allow Microphone and Speech Recognition when macOS asks. Try **“Hey Cone, open Calculator”**. The avatar appears while you speak and shows the proposed action afterward. Choose **Approve** to execute short actions and **Review action** to see the full details of longer ones. Toggle **Spoken replies** from the same menu. Wake listening starts off each time you launch the app.

For typed commands, try **Open Calculator**, **List visible windows**, **Create a note named ideas.txt containing test local caching**, or **Read the text in a window**. Choose **Record**, speak, then **Stop recording** to transcribe a command. Check the transcript before hitting **Propose**. To line up a few commands, separate them with ` ; ` and choose **Propose** for each step. For window text, approve the operation and select a window in the macOS picker.

`make test sanitize` runs the C++ approval tests with an additional undefined-behavior sanitizer pass, including replay, expiry, unsupported apps, and escaping the notes directory. With the server running, `./scripts/smoke` checks actual model proposals without executing them.

- **Apps:** open, focus, or request a normal quit for supported apps (Safari, Calculator, TextEdit, Finder). Finder cannot be quit through Cone.
- **Files:** search, read, and create plain-text files in `~/Library/Application Support/JARVIS/Notes`. An existing note cannot be overwritten.
- **Memory:** “Remember that my Cone testing project is called Atlas.” The approved fact is stored in the local SQLite database and can be retrieved by keyword on a related request.
- **Screen:** list visible windows or select one for local OCR. macOS may limit some window titles or require permission.
- **History:** the app shows the action previews, results, and inference metrics for the current session. The server log is separate.

[How the pieces fit together](docs/design.md) · [Run the performance experiments](docs/performance.md)
