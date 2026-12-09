# Contributing to xiwide

Bug reports, screenshots of something drawn the wrong shape, fixes and ideas are accepted.

## How things work here

- **The code is written with AI (Claude) and tested in game.** How it works and where its numbers come from: [TECHNICAL.md](TECHNICAL.md).
- **Nothing of Square Enix's is added**, and no file of the game's is changed.
- One of seven: xihdui, ximap, xirange, xiperf, xiwide, imguiscale, xikeys. A change that another one sees (a shared file, what they say
  to each other) is made in both.

## Bugs and ideas

On Ashita, `/xw report` copies what a bug report needs; paste it into a [new issue](https://github.com/xirefined/xiwide/issues/new/choose).
On Windower, `//xw report` writes it to `addons\xiwide\report.txt`: attach that file. Ideas have a form there too.

## Code

**Using an AI assistant?** It reads [AGENTS.md](AGENTS.md) (Claude Code through CLAUDE.md; most others by themselves;
else point it there).

Open an issue before anything bigger than a fix, so no one's work is wasted. The maintainer reads every issue and pull
request; a reply within a week is normal. How the code works, and where each part lives: [TECHNICAL.md](TECHNICAL.md).

### Your first pull request

1. Fork the repository on GitHub, clone your fork, and make a branch for your change. Only the maintainer can push
   to the repository itself, so changes come from a fork. For a small fix you can skip the clone: edit the file on
   GitHub's website, and GitHub makes the fork for you and offers to open the pull request.
2. Install the tools, in Linux or WSL (Ubuntu): `sudo apt install gcc-mingw-w64-i686 luajit python3`.
3. Run the tests: `bash tests/run.sh`. They need no game. `bash tools/ci.sh` runs every check GitHub runs.
4. Make your change. `bash build.sh` builds the DLLs and runs the device test on the game's own code, which needs the
   game: set `XIWIDE_GAME` (its folder, a WSL path) in `local.env` beside the README (not committed). Without it the
   build fails; `bash build.sh --no-test` only builds.
5. Try it in game: `.\install.ps1 -Ashita <your Ashita folder>` builds, tests and copies xiwide into `addons\xiwide`
   (add `-Windower <folder>` for Windower too, from the same run). Then `/addon reload xiwide`, and check that `/xw`
   says the build you installed. `XIWIDE_ASHITA=<folder>` in `local.env` saves typing the folder; with
   `XIWIDE_WINDOWER=<folder>` there as well, every run installs both (`-AshitaOnly`: Ashita's alone) ([TECHNICAL.md](TECHNICAL.md#build-and-test)). It numbers the build from git (0.4.0.3), so it
   needs Python 3 on Windows too.
6. Say what changes for players in a small file of its own, `changes/<name>.md` ([how](changes/README.md)): the
   changelog's lines as they will read. Lines only contributors care about start `- For contributors:`. Leave
   CHANGELOG.md and the version as they are: a release writes them, and a pull request that touches either is refused.
7. Open a pull request saying what it fixes or does better, and how you checked it. GitHub runs the tests on it.

For a change to the Lua alone, there's a quicker loop: edit the files in your game's `addons\xiwide` folder, type
`/addon reload xiwide` (`//lua reload xiwide` on Windower), then copy the files back to your clone.

AI-written code is accepted if it is stated and has been run.

Releases are made by the maintainer now and then, on GitHub, not with each change ([how](TECHNICAL.md#releases)).

## Licence

Code you contribute is MIT, as the project.
