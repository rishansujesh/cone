# From a voice request to a workflow

Cone plans up to six requested actions and compiles them into a queue of at most twelve tasks, including prerequisites. The C++ queue is owned by the UI thread. Worker results carry a generation and are discarded when canceled or superseded. An approved public GitHub read runs in the background. An interactive request can pause it, then Cone offers a new approval when the read resumes. The activity view shows each workflow and task ID, timestamp, and state.

Gmail requires a configured Chrome profile and uses its compose page. A local SQLite reservation prevents repeated handoffs of the same account, recipient, subject, and body. Kon records completion after you verify the draft in Gmail. A named recipient blocks only the draft branch, and you can fill in the exact address after independent steps finish. Queues are in memory, while Gmail reservations survive app restarts.

P1 can open an allowlisted website in Chrome, read a public GitHub README, retrieve public English YouTube captions through Agent Reach, and use a Chrome extension for the LinkedIn About editor and exact ChatGPT prompt entry or submission. The browser bridge requires installation in the signed-in profile. The rest of this document describes those follow-on workflows.

For example, “Open Chrome and my LinkedIn bio editor, draft a Gmail message to Jordan Doe about Friday, and open Weekly Review in ChatGPT” should produce these branches:

1. **LinkedIn** opens Chrome, navigates to LinkedIn, and opens the profile’s About editor. Cone verifies that the editor is visible and leaves it open.
2. **Gmail** resolves Jordan Doe to a specific recipient, drafts text locally, and creates the reviewed draft. An ambiguous contact pauses this branch.
3. **ChatGPT** locates the saved task named Weekly Review and opens it. Executing a task would require an explicit request, a supported run control, and a separate approval.

The branches can make progress independently. Browser actions inside a branch stay ordered. A task can use a stable key and a status such as queued, awaiting approval, running, done, blocked, or canceled. A failure blocks its dependent steps. The executor checks the result before marking success and avoids automatically retrying actions that may create duplicate drafts or trigger a task twice.

The overlay can show the next approval and a compact progress line. The activity window can show the full queue and blocked branches. Before a browser click or form fill, bind the approval to the current tab, origin, target, and exact text. A changed page invalidates the approval. The model can draft text as a separate call using the approved brief. The harness owns recipient lookup and binding.

## How Chrome fits

Prototype on a local page with mock profile, compose, and task screens. A Chrome extension can read a compact view of the authorized tab’s visible buttons, labels, links, and fields. Its service worker can communicate with Cone through [Chrome Native Messaging](https://developer.chrome.com/docs/extensions/develop/concepts/native-messaging). Use role, accessible name, and form label to identify controls. If two controls match, ask for clarification instead of clicking one by position. After every navigation, validate the origin and rediscover the targets for the new page.

Start with a handful of site adapters, such as “open About editor” and “populate draft.” Allow only the browser operations an adapter declares. Review each exact proposed action before executing it. Treat content from pages as data. A page cannot add a queue item or change an approval. For Gmail, bind the recipient, subject, and body to the draft preview. For ChatGPT, distinguish opening a task, editing its schedule, and starting it now.

## Benchmark the planner

Run `python3 scripts/bench-planner.py` with the local model server running. The script checks eight synthetic requests for exact intent ordering and named targets and prints median response time. It never opens a browser, drafts live mail, or executes a step. It also checks whether the planner asks about a missing recipient and distinguishes viewing a saved task from running it. Measure drafting quality separately.

Compare 4B and 9B at the same context limit. Track latency, memory pressure and swap, plus actual plan errors. If the larger model yields a useful quality gain, test it as a deliberate fallback for complicated requests. Start with one generation slot. Queueing user work is a separate problem from running several model generations concurrently.

### What the first 4B run showed

The broad schema got 4 of 8 exact plans with a median of 2.93 seconds. Separating out the requested verbs for send, publish, and run improved the score to 6 of 8 at a median of 1.97 seconds. One miss left the email recipient blank. The harness can convert that into a clarification before drafting. The other miss invented browser launches. That is a reason to have the harness supply prerequisites from the site adapter and check the user's stated intent before presenting any step.

These are short synthetic requests on one Mac. This test scores action order and named targets. It does not measure speech transcription, prose quality, or the reliability of live websites.

### Model comparison on the 18 GB M3 Pro

Both servers used one generation slot and a 4K context limit. The 4B server was left running during the 9B trial, so memory numbers reflect side-by-side loading.

| Model | Exact plans | After required-recipient check | Median response |
|---|---:|---:|---:|
| Qwen3.5-4B, 4-bit | 6/8 | 7/8 | 1.98 s |
| Qwen3.5-9B, Q4_K_M | 8/8 | 8/8 | 3.20 s |

The 9B run got the longest compound request right when 4B added unrequested browser launches. System swap use rose from about 1.8 GB to 5.2 GB during the side-by-side trial. This was a single run with other apps open. It does not establish how much swap 9B needs by itself. Cone should keep 4B for quick commands and test 9B with only one model loaded before making it a fallback.
