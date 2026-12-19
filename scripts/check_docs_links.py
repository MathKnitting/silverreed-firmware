"""Check the links of the built documentation site.

Zensical reports broken links inside the pages, but not the anchors, the
redirect pages, or the nav entries that do not exist. Run it after
`uv run task docs-build`:

    uv run task docs-check

Checks:
- every internal link of every page leads to an existing page and anchor,
- every target of the redirect pages (moved pages) exists,
- every page of the nav in zensical.toml exists.
"""

import html
import json
import os
import re
import sys
import tomllib
from pathlib import Path
from urllib.parse import urlparse

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
CONFIG = ROOT / "zensical.toml"

# Links to files that are not pages (assets, feeds...).
SKIPPED_SUFFIXES = re.compile(r"\.(css|js|png|svg|jpg|json|xml|ico|woff2?)$")


def main() -> int:
    if not SITE.is_dir():
        print("site/ not found: run `uv run task docs-build` first")
        return 1
    config = tomllib.loads(CONFIG.read_text())["project"]
    # Absolute links start with the path of site_url, e.g. /silverreed-firmware/
    base_path = urlparse(config["site_url"]).path
    pages = {p: p.read_text() for p in SITE.rglob("*.html")}
    ids = {p: set(re.findall(r'\sid="([^"]+)"', text)) for p, text in pages.items()}
    problems: list[str] = []

    def check(source: Path, href: str) -> None:
        url, _, anchor = href.partition("#")
        if url.startswith(base_path):
            target = SITE / url[len(base_path) :]
        elif url.startswith("/"):
            problems.append(f"absolute link outside the site: {href}")
            return
        else:
            target = Path(os.path.normpath(source.parent / url)) if url else source
        if target.is_dir() or url.endswith("/"):
            target = target / "index.html"
        where = source.relative_to(SITE)
        if not target.is_relative_to(SITE) or not target.exists():
            problems.append(f"{where}: missing page {href}")
        elif anchor and target.suffix == ".html" and anchor not in ids[target]:
            problems.append(f"{where}: missing anchor {href}")

    for page, text in pages.items():
        for href in re.findall(r'href="([^"]+)"', text):
            href = html.unescape(href)
            if re.match(r"^[a-z]+:", href) or SKIPPED_SUFFIXES.search(href.split("#")[0]):
                continue
            check(page, href)
        # Redirect pages: see docs/hardware/esp32-board/index.html
        anchors = re.search(r"var anchors = (\{.*?\});", text, re.S)
        if anchors:
            root = re.search(r'var root = "([^"]*)"', text).group(1)
            default = re.search(r'anchors\[hash\] \|\| "([^"]*)"', text).group(1)
            for target in [default, *json.loads(anchors.group(1)).values()]:
                check(page, root + target)

    def walk(nav: list) -> None:
        for entry in nav:
            for value in [entry] if isinstance(entry, str) else entry.values():
                if isinstance(value, list):
                    walk(value)
                elif not (ROOT / "docs" / value).exists():
                    problems.append(f"zensical.toml: nav page not found: {value}")

    walk(config["nav"])
    for problem in problems:
        print(problem)
    print(f"{len(pages)} pages checked, {len(problems)} problem(s)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
