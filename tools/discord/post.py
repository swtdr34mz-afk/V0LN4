#!/usr/bin/env python3
"""Posts V0LN4's news to its Discord channel (a webhook, the repository secret DISCORD_WEBHOOK_V0LN4).

  post.py release <version>     a new version: its notes from CHANGES.md ('## <version>'), one short line on top for
                                new readers, the picture, the link to the downloads
  post.py news <news/file.md>   a news post written in news/ (a video, a tip, a preview ...): see news/README.md
  --dry                         print what would be posted, post nothing

No secret: nothing is posted (and nothing fails).
"""
import json, os, re, sys, urllib.request

REPO = "swtdr34mz-afk/V0LN4"
NAME = "V0LN4"
INTRO = "V0LN4 is a live visual for your music: living constructions in space, moved by your sound (VST3, AU, LV2, standalone)."
COLOR = 0xE2462F                        # the red pencil
FOOTER = "SWTD AUDIO · swtdr34mz"


def notes(version):
    out, on = [], False
    for line in open("CHANGES.md", encoding="utf-8"):
        if line.startswith("## "):
            on = line[3:].strip() == version
            continue
        if on and line.strip():
            out.append("• " + line.strip()[2:] if line.strip().startswith("- ") else line.strip())
    return "\n".join(out)


def front(path):
    """a news file: 'key: value' lines up to a blank line (title, url, image), then the text"""
    text = open(path, encoding="utf-8").read().replace("\r\n", "\n")
    head, _, body = text.partition("\n\n")
    meta = {}
    for line in head.split("\n"):
        m = re.match(r"(\w+)\s*:\s*(.*)", line)
        if m:
            meta[m.group(1).lower()] = m.group(2).strip()
    if "title" not in meta:            # no head: the first line is the title
        first, _, rest = text.strip().partition("\n")
        meta, body = {"title": first.lstrip("# ").strip()}, rest
    return meta, body.strip()


def post(payload, dry):
    hook = os.environ.get("DISCORD_WEBHOOK_V0LN4", "").strip()
    if dry or not hook:
        print("(dry)" if dry else "no DISCORD_WEBHOOK_V0LN4: not posted")
        print(json.dumps(payload, indent=1, ensure_ascii=False))
        return
    req = urllib.request.Request(hook, data=json.dumps(payload).encode(), method="POST",
                                 headers={"Content-Type": "application/json", "User-Agent": "v0ln4-news"})
    with urllib.request.urlopen(req, timeout=30) as r:
        print("posted", r.status)


def main():
    args = [a for a in sys.argv[1:] if a != "--dry"]
    dry = "--dry" in sys.argv
    if len(args) < 2:
        print(__doc__)
        sys.exit(1)
    kind, what = args[0], args[1]
    if kind == "release":
        v = what.lstrip("v")
        body = notes(v) or f"Version {v}"
        if "no-announce" in body:
            print("no-announce: no post")
            return
        first = v == "0.1.0"
        desc = ("**New in SWTD AUDIO.** " if first else "") + INTRO + "\n\n" + body
        desc += f"\n\n**Download:** https://github.com/{REPO}/releases/tag/v{v}\nBugs and ideas: right here on the Discord."
        post({"username": NAME, "embeds": [{
            "title": f"{NAME} {v}" + (" - out now" if first else ""),
            "url": f"https://github.com/{REPO}/releases/tag/v{v}",
            "description": desc[:4000],
            "color": COLOR,
            "image": {"url": f"https://raw.githubusercontent.com/{REPO}/v{v}/docs/four-techno.png"},
            "footer": {"text": FOOTER}}]}, dry)
    elif kind == "news":
        meta, body = front(what)
        url = meta.get("url", "")
        content = f"**{meta['title']}**\n{body}".strip()
        if url:
            content += f"\n{url}"      # a YouTube link: Discord shows the video's player under it
        payload = {"username": NAME, "content": content[:2000]}
        if meta.get("image"):
            payload["embeds"] = [{"color": COLOR, "image": {"url": meta["image"]}, "footer": {"text": FOOTER}}]
        post(payload, dry)
    else:
        print(__doc__)
        sys.exit(1)


if __name__ == "__main__":
    main()
