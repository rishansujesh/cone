#!/usr/bin/env python3
"""Register this checkout's browser bridge for its extension ID."""
import base64
import hashlib
import json
from pathlib import Path
import tempfile
import os

repo = Path(__file__).resolve().parent.parent
manifest = json.loads((repo / "chrome/manifest.json").read_text())
key = base64.b64decode(manifest["key"], validate=True)
extension_id = hashlib.sha256(key).hexdigest()[:32].translate(
    str.maketrans("0123456789abcdef", "abcdefghijklmnop"))
folder = Path.home() / "Library/Application Support/Google/Chrome/NativeMessagingHosts"
folder.mkdir(parents=True, exist_ok=True)
# Chrome launches this without needing permission to read the checkout in Documents.
host_path = folder / "kon-chrome-host"
with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False) as file:
    source = (repo / "scripts/chrome-host.py").read_text()
    file.write(source.replace("#!/usr/bin/env python3", "#!/usr/bin/python3", 1))
    staged_host = Path(file.name)
staged_host.chmod(0o700)
os.replace(staged_host, host_path)
native = {
    "name": "dev.kon.chrome_bridge",
    "description": "Kon approved browser actions",
    "path": str(host_path),
    "type": "stdio",
    "allowed_origins": [f"chrome-extension://{extension_id}/"],
}
with tempfile.NamedTemporaryFile(mode="w", dir=folder, delete=False) as file:
    json.dump(native, file, indent=2)
    path = Path(file.name)
os.replace(path, folder / "dev.kon.chrome_bridge.json")
print(f"Chrome extension to load: {repo / 'chrome'}")
