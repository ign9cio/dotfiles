"""Check repository-relative inline links and heading anchors, including new docs."""
from pathlib import Path
import re
import subprocess
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parents[1]


def prose(path):
    fence = None
    for number, line in enumerate(path.read_text().splitlines(), 1):
        if fence:
            if line.strip() == fence:
                fence = None
        elif match := re.match(r"\s*(`{3,}|~{3,})", line):
            fence = match[1]
        else:
            yield number, line


def headings(path):
    for _, line in prose(path):
        if match := re.match(r"^#{1,6}\s+(.+)", line):
            yield re.sub(r"[^\w -]", "", match[1].strip().lower()).replace(" ", "-")


def main():
    names = subprocess.check_output(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", "*.md"],
        cwd=ROOT, text=True,
    )
    docs = [ROOT / name for name in names.split("\0") if name and (ROOT / name).is_file()]
    anchors = {path: set(headings(path)) for path in docs}
    errors = []
    count = 0
    for doc in docs:
        for number, line in prose(doc):
            for link in re.findall(r"\]\(([^ )]+)\)", line):
                url = urlsplit(link)
                if url.scheme or url.netloc:
                    continue
                target = (doc.parent / unquote(url.path)).resolve() if url.path else doc
                count += 1
                if not target.is_relative_to(ROOT) or not target.exists():
                    errors.append(f"{doc.relative_to(ROOT)}:{number}: missing path: {link}")
                elif url.fragment and target in anchors and unquote(url.fragment) not in anchors[target]:
                    errors.append(f"{doc.relative_to(ROOT)}:{number}: missing heading: {link}")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"Checked {count} local links across {len(docs)} Markdown files.")


if __name__ == "__main__":
    main()
