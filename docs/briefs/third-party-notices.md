# The WebAssembly build's third-party notices — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort medium, ultracode off, one session. Written
2026-12-08 by the session that orchestrated L6 (claude-fable-5-2), against `main` at `1f31d03`.

## Why

This repository is public, and each release attaches `touchstone.mjs` and `touchstone.wasm`. Those
two files contain code from the Emscripten toolchain that links them: Emscripten's runtime and
embind, musl, four of LLVM's libraries, and dlmalloc. Neither the repository nor a release says so.
The tutorial's own notices do; its batch found the list by relinking the build with Emscripten
6.0.13 and getting the shipped `touchstone.wasm` byte for byte.

The owner ruled `release-notice: A` on the page "v1 tidy", 2026-12-08: the library gets a
`THIRD-PARTY-NOTICES.md` in the words he was shown, the README points at it, every release from now
on attaches it, and CI holds its Emscripten version to the build's. He attaches it to the existing
`v1.1.0` himself, afterwards.

No code, test, fixture or build output changes. No tag and no release are made.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. If anything else is modified
   or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git rev-parse HEAD`
   is `1f31d03b92aa1266b76e344d11e9642527d69649`. If it is anything else, stop and report.
3. `git switch -c fix/third-party-notices`.

## A. The file

A new file at the repository's root, `THIRD-PARTY-NOTICES.md`, with exactly the text between the
two lines of tildes: line feeds only, one line feed at the end, straight apostrophes. It is 1,566
bytes; its SHA-256 is `9ab1a5f68805b5090a02c76c866220775e86a3eed696965e3dda7f62ee089efd` and
`git hash-object THIRD-PARTY-NOTICES.md` prints `52987acce141aa55252abb308abf5682133a578c`. If
either differs, stop and report. Every word is the owner's ruled text: change none.

~~~~
# Third-party notices

Touchstone's own source is under the MIT licence: see `LICENSE`. Its WebAssembly build,
the `touchstone.mjs` and `touchstone.wasm` attached to each release, also contains code
from the toolchain that links it. This file says what that is, whose it is, and where its
licence text is.

## Emscripten 6.0.13: its runtime and the system libraries the build links

- Licence and holder: Emscripten's runtime and embind: MIT or University of Illinois/NCSA. musl: MIT. LLVM's libc++, libc++abi, libunwind and compiler-rt: Apache 2.0 with LLVM exceptions. dlmalloc: public domain, CC0 1.0.
- Where it is: inside `touchstone.wasm` and `touchstone.mjs`
- Licence text:
  - Emscripten: https://github.com/emscripten-core/emscripten/blob/6.0.13/LICENSE
  - musl: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/libc/musl/COPYRIGHT
  - libc++: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/libcxx/LICENSE.TXT
  - libc++abi: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/libcxxabi/LICENSE.TXT
  - libunwind: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/libunwind/LICENSE.TXT
  - compiler-rt: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/compiler-rt/LICENSE.TXT
  - dlmalloc: https://github.com/emscripten-core/emscripten/blob/6.0.13/system/lib/dlmalloc.c

The two headers under `third_party/`, doctest and nlohmann/json, are linked by the tests
alone and are in no build that ships. `third_party/README.md` gives their versions and
licences.
~~~~

Check the last paragraph against `third_party/README.md` and `third_party/CMakeLists.txt` before
committing: if either header is linked into anything but a test target, stop and report.

## B. The README

In `README.md`, the "Licence" section. Replace:

```
MIT — see [`LICENSE`](LICENSE). This repository has been public since T0 (I12).
```

With:

```
MIT — see [`LICENSE`](LICENSE). This repository has been public since T0 (I12). The WebAssembly
build also contains code from the Emscripten toolchain that links it: see
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).
```

## C. The workflows

What must hold; the YAML is yours to write, in the files' own style.

1. **`wasm.yml`, "Assemble the release's files".** `dist/` also gets `THIRD-PARTY-NOTICES.md`,
   copied from the repository's root. `SHA256SUMS` still lists `touchstone.mjs` and
   `touchstone.wasm` and nothing else. `notes.md` gains one paragraph, after the paragraph that
   ends "`wasm/binding.cpp`." and before the size report, with a blank line each side:

   ```
   The build contains code from Emscripten's runtime and system libraries.
   `THIRD-PARTY-NOTICES.md`, attached, lists it.
   ```

2. **`wasm.yml`, the `downloaded` job.** Its list of the files a release attaches includes
   `THIRD-PARTY-NOTICES.md`.
3. **`release.yml`.** `gh release create` attaches `dist/THIRD-PARTY-NOTICES.md` beside the four it
   attaches today.
4. **A hold, in `wasm.yml`'s first job, before the build.** It fails, with a message that says
   what to do, unless `THIRD-PARTY-NOTICES.md` has the heading `## Emscripten $EMSDK_VERSION:` and
   each of its seven licence addresses contains `/blob/$EMSDK_VERSION/`. So a later change of
   `EMSDK_VERSION` cannot leave the file naming the old toolchain. A new version also needs the
   list of what is linked worked out again; say so in the step's comment.
5. The comments in both workflows that say what a release attaches are brought into line.

Prove the hold on your machine before pushing: run its commands with `EMSDK_VERSION=6.0.13` (they
pass) and with `EMSDK_VERSION=6.0.14` (they fail). Put both outputs in the report.

## Two commits

1. The file, the README and this brief, unedited, as `docs/briefs/third-party-notices.md`:

```
Third-party notices for the WebAssembly build

Each release attaches touchstone.mjs and touchstone.wasm, which contain
Emscripten's runtime and embind, musl, LLVM's libc++, libc++abi,
libunwind and compiler-rt, and dlmalloc. Nothing here said so.
THIRD-PARTY-NOTICES.md lists them with their licences and where each
licence text is, in the words the owner ruled (release-notice: A,
"v1 tidy", 2026-12-08); the list is the one the tutorial's batch found
by relinking the build with Emscripten 6.0.13 and getting the shipped
touchstone.wasm byte for byte. README's Licence section points at it.

docs/briefs/third-party-notices.md is the brief this commit and the
next follow.
```

2. The two workflows:

```
CI: a release attaches THIRD-PARTY-NOTICES.md, and its Emscripten version is held to the build's

wasm.yml puts the notices among the release's files and names them in
the release's notes; its downloaded job looks for them; release.yml
attaches them. A step before the build fails unless the notices'
heading and their seven licence addresses name EMSDK_VERSION, so a
change of toolchain cannot leave the file stale.

SHA256SUMS is unchanged: it lists the two built files.
```

Add your own attribution lines after each message, as your instructions give them, and nothing
else.

## The pull request

1. `git push -u origin fix/third-party-notices`.
2. Open a pull request into `main`, titled `Third-party notices for the WebAssembly build`. Do not
   merge it. Do not push `main`. No tag, no release.
3. Wait for CI on the pull request: six jobs. If `wasm / build and smoke test` or
   `wasm / the release's files, downloaded` fails, fix the workflow, push, and say what was wrong.
   If any other job fails, stop and report: nothing here should touch it.

## What not to change

- Any file of code, test, fixture or build; `CMakeLists.txt`'s version; `LICENSE`.
- `ARCHITECTURE.md`, `CONSTITUTION.md`, `ROADMAP.md`, `docs/rng.md`, `docs/tech-decisions-v1.md`.
- `EMSDK_VERSION`.

## Report

- The pull request's address, and `git log --oneline -3`.
- The file's SHA-256 and blob as you found them.
- What you read in `third_party/` for the last paragraph.
- The hold's two outputs.
- Each of the six jobs and its result. From the `wasm` job's log: the listing of `dist/`, and the
  `notes.md` it wrote if the log shows it.
- Anything found and not changed.
