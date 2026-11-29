#!/usr/bin/env python3
"""Download one pinned GGUF, keeping verified range offsets across interruptions."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import fcntl
import hashlib
import http.client
from pathlib import Path
import time
from urllib.request import Request, urlopen

MODELS = {
    "gemma": ("gemma-4-12b.gguf", 7219673216,
              "3712b9bd32cae83a22f67ee7a4466d8d7a4f21646ac8a07d19bf9418e8767a70",
              "ggml-org/gemma-4-12B-it-GGUF/resolve/501d13dba70e3c02b1b12c78fd9e6b08ad413960/gemma-4-12B-it-Q4_0.gguf"),
    "qwen": ("qwen3-14b.gguf", 9001752960,
             "500a8806e85ee9c83f3ae08420295592451379b4f8cf2d0f41c15dffeb6b81f0",
             "Qwen/Qwen3-14B-GGUF/resolve/530227a7d994db8eca5ab5ced2fb692b614357fd/Qwen3-14B-Q4_K_M.gguf"),
}
BLOCK = 1024 * 1024
PARTS = 32


def fetch(url, path, start, end, size):
    delay = 2
    while True:
        have = path.stat().st_size if path.exists() else 0
        if have == end - start:
            return path
        if have > end - start:
            raise ValueError(f"Range file is larger than expected: {path}")
        offset = start + have
        requested = f"{offset}-{end - 1}"
        try:
            with urlopen(Request(url, headers={"Range": f"bytes={requested}"}), timeout=20) as response:
                if response.status != 206 or response.headers.get("Content-Range") != f"bytes {requested}/{size}":
                    raise ValueError(f"Unexpected range response for {requested}")
                with path.open("ab", buffering=0) as dest:
                    remaining = end - offset
                    while remaining:
                        data = response.read1(min(BLOCK, remaining))
                        if not data:
                            raise ConnectionError("Connection ended before the range completed")
                        if dest.write(data) != len(data):
                            raise RuntimeError(f"Short write to {path}")
                        remaining -= len(data)
                        delay = 2
        except (OSError, http.client.HTTPException) as error:
            print(f"{path.parent.name} part {path.name}: {error}; retrying in {delay}s", flush=True)
            time.sleep(delay)
            delay = min(delay * 2, 60)


def download(repo, name, size, digest, url):
    ranges = repo / "build" / name
    ranges.mkdir(parents=True, exist_ok=True)
    models = repo / "models"
    models.mkdir(exist_ok=True)
    output = models / name
    with (ranges / ".lock").open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise SystemExit(f"{name} is already downloading")
        if output.exists() and output.stat().st_size == size:
            print(f"{output} is already present", flush=True)
            return
        stride = (size + PARTS - 1) // PARTS
        parts = [(ranges / str(i), start, min(start + stride, size))
                 for i, start in enumerate(range(0, size, stride))]
        saved = sum(path.stat().st_size for path, _, _ in parts if path.exists())
        print(f"{name}: resuming with {saved:,} of {size:,} bytes on disk", flush=True)
        with ThreadPoolExecutor(max_workers=6) as pool:
            jobs = [pool.submit(fetch, url, path, start, end, size) for path, start, end in parts]
            for job in jobs:
                job.result()
        checksum = hashlib.sha256()
        temporary = output.with_suffix(".part")
        with temporary.open("wb") as dest:
            for path, _, _ in parts:
                with path.open("rb") as source:
                    while data := source.read(BLOCK):
                        checksum.update(data)
                        dest.write(data)
        if checksum.hexdigest() != digest:
            temporary.unlink()
            raise SystemExit(f"{name}: SHA-256 mismatch; range files kept for inspection")
        temporary.replace(output)
        for path, _, _ in parts:
            path.unlink()
        print(f"{name}: verified SHA-256 and installed {output}", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", choices=MODELS)
    name, size, digest, source = MODELS[parser.parse_args().model]
    download(Path(__file__).resolve().parent.parent, name, size, digest, f"https://huggingface.co/{source}")
