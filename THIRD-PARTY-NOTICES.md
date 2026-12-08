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
