# Contributing to xiwide

Bug reports, screenshots of something drawn the wrong shape, fixes and ideas are accepted.

## How things work here

- **The code is written with AI (Claude) and tested in game.** How it works and where its numbers come from: [TECHNICAL.md](TECHNICAL.md).
- **Nothing of Square Enix's is added**, and no file of the game's is changed.
- One of seven: xihdui, ximap, xirange, xiperf, xiwide, imguiscale, xikeys. A change that another one sees (a shared file, what they say
  to each other) is made in both.

## Bugs and ideas

On Ashita, `/xw report` copies what a bug report needs; paste it into a [new issue](https://github.com/xirefined/xiwide/issues/new/choose).
On Windower, paste what `//xw` says instead. Ideas have a form there too.

## Code

**Using an AI assistant?** It reads [AGENTS.md](AGENTS.md) (Claude Code through CLAUDE.md; most others by themselves; else point it there).

- **The addon** is Lua: edit it in the loader's folder or copy it there, then `/addon reload xiwide` (`//lua reload xiwide`).
- **The DLL:** `bash build.sh --no-test` on Linux or WSL (needs gcc-mingw-w64-i686, python3, luajit). TECHNICAL.md says what else a full
  build takes.
- **Tests:** `bash tests/run.sh` (LuaJIT); `bash tools/ci.sh` runs them, the DLL build and the rest GitHub runs on every
  pull request.
- A pull request says what it fixes or does better and how it was checked, and says what it changes for a player in a small
  file of its own, `changes/<name>.md` ([how](changes/README.md)). Leave CHANGELOG.md and the version alone: a release
  writes them, and a pull request that touches either is refused. AI-written code is accepted if it is stated and has been run.
- **Releases** are made now and then by the maintainer, on GitHub, not with each change. A build between them is numbered
  from git (0.4.0.3). How: [TECHNICAL.md](TECHNICAL.md#releases).

## Licence

Code you contribute is MIT, as the project.
