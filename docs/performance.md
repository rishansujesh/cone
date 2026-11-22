# Local performance experiments

**Start with the same request twice.** Run `./scripts/smoke` and compare the Calculator requests. Proposal latency measures time from context retrieval through the complete server response. Prefill and decode are reported by the backend. Cached tokens show how much of the previous prompt the server reused. App RSS and server RSS are separate, and RSS alone does not account for all Metal allocations.

| Experiment | Change | Measure |
|---|---|---|
| Warm cache | Repeat a request, then vary its wording | Cached tokens, prefill and proposal latency |
| Context budget | Compare 2K and 4K context by changing the server script | Startup memory, cache usage, latency |
| Quantization | Compare the same model in another GGUF quantization | Memory, latency, proposal accuracy |
| Serving | Compare to [vLLM Metal](https://docs.vllm.ai/projects/vllm-metal/en/latest/) in a separate environment | Cache reuse, latency, memory usage |
| Scheduling later | Submit a voice command during a background summary | Voice p95 latency and aggregate throughput |

Report cold and warm results separately. Compare p50 and p95 over repeated trials with the same model, token limits, prompt set, and approximate system load. Use the server startup log to see runtime buffer allocations and Activity Monitor to watch memory pressure.

The **KV cache** stores attention state from prior tokens so each new token can reuse it. Qwen3.5 is hybrid and also keeps recurrent state for its Gated DeltaNet layers. **GGUF** packages model weights and metadata for llama.cpp. The default model is a 4-bit quantization. Our app lets the inference server own memory allocation and caching. We do not implement a GPU allocator or paged attention inside the assistant.

## First run on an M3 Pro

With a 4K context and one server slot, an example Calculator proposal took **1.25 s with no cached tokens** and **0.43 s on an immediate repeat**. The repeat reused 234 of 238 input tokens. Backend prefill dropped from about 860 ms to 40 ms. Decode stayed near 384 ms. The server reported about **3.2 GiB RSS** after the smoke test. This is a single run with model weights already loaded.
