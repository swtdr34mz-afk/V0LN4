# News for the Discord

A new file here (in `main`) is posted to V0LN4's Discord channel by itself (`.github/workflows/news.yml`, the webhook
`DISCORD_WEBHOOK_V0LN4`). New versions do not need a file: they are posted by themselves when they are released.

A news file: `news/<date>-<what>.md`, the head (title, and if wanted url and image), a blank line, the text:

```
title: The V0LN4 video is out
url: https://www.youtube.com/watch?v=...

Soft pads, hard techno, an organism that feels the difference - 3 minutes of V0LN4.
```

A YouTube link as `url`: Discord shows the video's player under the post. Changing or deleting a file posts nothing.
