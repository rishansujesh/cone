# How JARVIS works

1. **Input.** AppKit collects a typed command or records up to 20 seconds of microphone audio with AVFoundation. whisper.cpp produces editable text. Temporary voice files are removed after transcription or cancellation.
2. **Context.** SQLite finds up to three matching saved facts, each at most 300 characters. You can choose to store a short fact or a summary using the same approved memory operation. Writes use bound SQL parameters. Retrieval is simple keyword matching.
3. **Proposal.** A local llama.cpp server runs Qwen3.5-4B. A JSON schema limits the shape of the response. The C++ policy independently checks the action and its arguments. The model has no executor access.
4. **Approval.** The app builds a preview from the validated operation. Approval is single use and expires after 60 seconds. Cancel discards pending results. A button press is required for approval, and every executed tool invocation has its own approval.
5. **Execution.** Native macOS APIs handle apps and windows. A small file adapter opens files relative to a directory handle, refuses symlinks and multiply linked files, and creates notes exclusively. ScreenCaptureKit and Vision extract text only from the window selected through the macOS picker.

`src/policy.hpp` is portable C++ and a good first file to read. `src/main.mm` is Objective-C++, which lets C++ use Apple's APIs directly. File descriptors, curl handles, and SQLite statements have scope-bound ownership, so error returns release them automatically.

The model server requires a generated local key and listens only on loopback. Its output and retrieved memory are untrusted input. This app runs with your user account's privileges, so the in-app policy bounds the model's tool access. It is not an OS sandbox against other processes already running under your account.

## First-version boundaries

JARVIS plans one command at a time. Enter up to four commands separated by ` ; ` to stage them in the input field and propose each separately. The quit operation requests graceful termination and does not handle save dialogs. Window text is displayed locally without handing screenshots to a vision model. Memory capture is explicit. JARVIS does not automatically summarize conversations, run saved Shortcuts, rearrange windows, or execute arbitrary shell commands.

To clear saved memory, quit the app and remove `memory.sqlite` from `~/Library/Application Support/JARVIS`. Notes are stored separately.
