# Help make RetroModern better

You don't need to be a programmer to help. Tell us what went wrong, what you'd like to do with RetroModern, or what you couldn't figure out.

| What you have | Where it goes |
| --- | --- |
| A problem | [Report a problem](https://github.com/brian-cervino/retromodern/issues/new?template=bug_report.yml) |
| An idea | [Share an idea](https://github.com/brian-cervino/retromodern/issues/new?template=idea.yml) |
| A question | Look in the [manual](https://brian-cervino.github.io/retromodern/guide/), or [ask here](https://github.com/brian-cervino/retromodern/issues/new?template=question.yml) |

You need a free GitHub account to post. Look through the [open issues](https://github.com/brian-cervino/retromodern/issues) first. If someone has already written about yours, add a comment or a thumbs up there. Every idea is read, but not all of them will fit on the FM-1.

RetroModern is a separate project from Hyperlands and Felucca, so please report its problems here.

## Report a problem

These help us find the cause:

- Your version of RetroModern. Tap GLO and go to the last menu, INFO.
- What you pressed and turned, in order.
- The sounds, drum kits and RetroFi effects you were using, if the sound crackled or the FM-1 crashed.
- A photo or a short video. If you see a red screen, photograph its numbers.

## Change the code

- Keep each pull request to one thing. If it's big, share the idea first.
- Understand your change well enough to explain it. You can use AI tools, and the same rules apply.
- Test it on a real FM-1, or say that you haven't.
- Run the tests in [BUILDING.md](BUILDING.md#run-the-tests).
- Start new files with the GPL-3.0-only SPDX header, and credit any code that comes from someone else.

By contributing, you agree that your work is licensed under GPL-3.0-only.

**Sounds, kits, effects and patterns only go at the end of their lists.** Saved songs store their numbers, so changing the order would change people's songs.

RetroModern's own sounds, kits, effects and visuals are in `styles/retromodern/`. The rest is shared with Hyperlands. If your fix is for something both of them do, say so, and it can go to both.

Two folders belong to other projects and keep their own licenses. Send changes to `firmware/engines/` to [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT), and changes to `firmware/bsp/` to [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0).
