# `third_party/README.md`: one sentence — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-09 by the session that orchestrated L6 (claude-fable-5-2), against `main` at `ceb7c07`.

## Why

`third_party/README.md` says of the two vendored test headers: "the library links nothing, and the
WASM artifact at T4 will link nothing." It means neither header. Since `ceb7c07` the repository
has `THIRD-PARTY-NOTICES.md`, which says the WebAssembly build does contain Emscripten's
libraries, and beside it the sentence reads as wrong. The owner ruled the new words on 2026-12-09.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. If anything else is modified
   or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git rev-parse HEAD`
   is `ceb7c07529c8be83a23cde112179a46571d8990e`. If it is anything else, stop and report.

## The edit

In `third_party/README.md`, one exact replacement. If the Replace block is not found exactly once,
stop and report. Change nothing else.

Replace:

```
Two single headers, used by the test executable only. Neither is reachable from
`include/touchstone/`: the library links nothing, and the WASM artifact at T4
will link nothing.
```

With:

```
Two single headers, used by the test executable only. Neither is reachable from
`include/touchstone/`: neither the library nor the WebAssembly build links either
header.
```

`git hash-object third_party/README.md` then prints `ff5cd0249a20a0bc0bba0b0d1b6197bd95801327`. If it
differs, stop and report: do not commit.

## One commit, on `main`

`third_party/README.md` and this brief, unedited, as `docs/briefs/third-party-readme-line.md`:

```
third_party/README: neither build links the test headers

The sentence said the library and the WASM artifact "link nothing",
meaning neither vendored header. Beside THIRD-PARTY-NOTICES.md, which
lists what the WebAssembly build does contain, it read as wrong. The
owner's words of 2026-12-09.
```

Add your own attribution lines after it, as your instructions give them, and nothing else. Then
`git push origin main`. No branch, no pull request, no tag: a one-line correction to a document, as
the tick's commits were.

## Report

- `git log --oneline -2` after the push, and `git status -sb`.
- The blob, beside the brief's.
