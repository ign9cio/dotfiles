"""Report dangling home links into this checkout or the installed Fuji package."""
import os
from pathlib import Path


home = Path.home()
config = Path(os.environ.get("XDG_CONFIG_HOME") or home / ".config")
data = Path(os.environ.get("XDG_DATA_HOME") or home / ".local/share")
sources = (Path(__file__).resolve().parents[1], Path("/usr/share/fuji"))


def candidates():
    yield home / ".zshrc"
    for root in {config, data, home / ".local/bin", home / ".mozilla/firefox"}:
        if root.is_dir():
            yield from root.rglob("*")


count = 0
broken = []
for path in candidates():
    if not path.is_symlink():
        continue
    target = (path.parent / path.readlink()).absolute()
    if not any(target.is_relative_to(root) for root in sources):
        continue
    count += 1
    if not path.exists():
        broken.append(f"{path} -> {target}")

print(f"Checked {count} installed links; {len(broken)} dangling.")
if broken:
    raise SystemExit("\n".join(sorted(broken)))
