# AGENTS.md — MMBasic for Linux (MMB4L)

## Project Overview

MMB4L is a port of Geoff Graham's [MMBasic](https://mmbasic.com/) interpreter to Linux, written
in C. It supports audio, graphics (SDL2), gamepads, and a full BASIC runtime. The project targets
x86_64, arm64, and armv6l.

## Repository Layout

```
src/
  main.c              # Entry point
  Version.h           # Version constants
  Configuration.h     # Build-time feature flags
  commands/           # BASIC command implementations (cmd_*.c)
    gtest/            # GoogleTest unit tests (*_test.cxx)
  functions/          # BASIC function implementations (fun_*.c)
    gtest/            # GoogleTest unit tests (*_test.cxx)
  operators/          # Operator implementations (op_*.c)
    gtest/            # GoogleTest unit tests (*_test.cxx)
  common/             # Shared utilities (cmdline, console, parse, path, …)
    gtest/            # GoogleTest unit tests (*_test.cxx)
  core/               # MMBasic interpreter core
    gtest/            # GoogleTest unit tests (*_test.cxx)
  fonts/              # Bitmap fonts
  third_party/        # Vendored libraries
tests/                # Integration tests
  tst_*.bas           # Individual test suites (one per feature area)
  run_tests.bas       # Master test runner
  audio/              # Audio-specific tests
  gamepad/            # Gamepad-specific tests
  graphics/           # Graphics-specific tests
  keyboard/           # Keyboard-specific tests
  manual-tests/       # Tests requiring manual interaction
  resources/          # Test resource files
sptools/              # sptest framework used for integration tests
examples/             # Example MMBasic programs
resources/            # Project resources (syntax files, codepage data, …)
tools/                # Developer scripts (copyright templates, utilities)
build/                # Generated; do not commit
dist/                 # Generated tarballs; do not commit
docker/               # Dockerfiles for cross-compilation
```

## Building

See [BUILDING.md](BUILDING.md) for full instructions. Quick reference:

**Linux** — install deps then run the wrapper script:
```bash
sudo apt-get install build-essential cmake libsdl2-dev git
./build.sh              # release build
./build.sh --type debug # debug build
./build.sh --clean      # clean then build
```
The executable lands at `build/build-<type>-<arch>-<os>-<compiler>-<ver>/mmbasic`.

**Windows** — requires Visual Studio 2022 and SDL2 dev libs; see `BUILDING.md` for setup details:
```powershell
cmake -B build -S . -G "Visual Studio 17 2022"
cmake --build build --config Release
```
Executables land in `build\Release\` or `build\Debug\`.

## Running Tests

See [BUILDING.md](BUILDING.md) for full details. Quick reference:

Unit tests run automatically via CTest as part of `./build.sh`. To run separately:
```bash
cd build/build-release-*/
ctest
```

Integration tests (requires a completed build):
```bash
( cd tests; ../build/build-release-$(uname -m)*/mmbasic ../sptools/sptest )
( cd sptools; ../build/build-release-$(uname -m)*/mmbasic sptest )
```

## Code Style

- C99/C11, 4-space indentation, no tabs.
- Source files begin with the standard MMB4L copyright header block.
- Functions and variables use `snake_case`; macros use `UPPER_SNAKE_CASE`.
- Keep lines reasonably short (≤ 100 chars where practical).
- New source files must follow the naming conventions already established: `cmd_*.c` (commands),
  `fun_*.c` (functions), `op_*.c` (operators), and descriptive names for `src/common/` utilities.
- Unit tests live in a `gtest/` subdirectory under the relevant module and are named `*_test.cxx`.

## Commit Message Convention

Follow [Conventional Commits](https://www.conventionalcommits.org/):
```
<type>(<scope>): <description>
```

Common types: `feat`, `fix`, `refactor`, `test`, `docs`, `chore`, `style`.  
Common scopes: `core`, `cli`, `options`, `memory`, `runtime`, `logging`, `graphics`.

Example:
```
fix(core): tighten typed result propagation in expression evaluation
```

Do **not** prefix commits with `*WIP*` unless the change is genuinely work-in-progress on a
development branch.

## Workflow Notes

- The active development branch follows the pattern `develop-vX.Y-N`.
- Run `./sanitise.sh` to strip trailing whitespace and normalise tabs to spaces across the source
  tree before committing.
- All tests must pass (`./build.sh` exits non-zero on failure) before committing.
- Build and `dist/` directories are `.gitignore`d — never commit generated artefacts.
- Cross-compilation via Docker is available for arm64 and armv6l; see `BUILDING.md`.
- When adding a new BASIC command or function, add a corresponding unit test under the module's
  `gtest/` subdirectory (GoogleTest, `*_test.cxx`) and, where practical, an integration test
  `.bas` file under `tests/` following the `tst_*.bas` naming convention.

## Applying MMB4M Synchronisation Patches

The patches are stored outside this repository in
`/home/thwill/github/TomSchimana/mmb4m/`, numbered from `0001` through `0282` (and later when
added). MMB4M and MMB4L do not share a Git root. Treat every patch as source material to adapt,
not as a patch that can necessarily be applied directly.

### Before Applying a Patch

1. Use the exact numbered patch requested. Filename fragments such as `0009-...` are resolved by
   listing `/home/thwill/github/TomSchimana/mmb4m/0009-*.patch`; do not guess among similarly
   named files.
2. Read the patch subject and the complete diff before editing. Check whether it is a feature,
   bug fix, build change, documentation change, or MMB4M release milestone.
3. Inspect `git status --short --branch` and the staged diff. Preserve all pre-existing
   modifications and untracked files. In particular, `sptools` may be a modified submodule and
   must not be reset or regenerated.
4. Check for an existing implementation, or a renamed/nearby equivalent, in the MMB4L `src/`
   tree before copying code. Search first; do not duplicate an existing command, function,
   option, test helper, or implementation.
5. Record the patch number, filename, patch subject, files changed, and intended outcome in a
   session todo or concise `checkpoint.md`. For a patch set, keep dependencies and ordering
   explicit. Resume from this record instead of repeating completed discovery.

### Applying and Resolving the Patch

1. Start with a dry run:

   ```bash
   git apply --check --3way "/home/thwill/github/TomSchimana/mmb4m/<filename>"
   ```

2. If `--3way` is compatible, apply it with reject output:

   ```bash
   git apply --3way --reject --whitespace=nowarn \
       "/home/thwill/github/TomSchimana/mmb4m/<filename>"
   ```

3. Otherwise use:

   ```bash
   git apply --reject --whitespace=nowarn \
       "/home/thwill/github/TomSchimana/mmb4m/<filename>"
   ```

   Do not use `git am`, `git cherry-pick`, or a blind reverse/reapply unless the patch has first
   been proven to originate from a Git history that is already shared with MMB4L.

4. If a patch leaves a `.rej` file or merge conflict markers, inspect the surrounding MMB4L code
   and the complete incoming hunk. Resolve semantically; do not accept either side wholesale
   when both implement required behavior. Common cases include preserving MMB4L-specific memory,
   console, SDL, profiling, or test infrastructure while integrating MMB4M fixes.

5. Search the resolved files for all conflict markers:

   ```bash
   rg '^(<<<<<<<|=======|>>>>>>>)' .
   find . -name '*.rej' -print
   ```

   No conflict markers or `.rej` files may remain before validation.

6. Before editing by hand, identify the MMB4M intent, MMB4L equivalent, and platform
   differences. Adapt Mac assumptions, framebuffers, paths, hardware names, and build options
   to Linux/SDL. Do not copy a patch literally if it references unavailable APIs or constants.

### Feature and Test Requirements

- A missing or unimplemented feature must be implemented when the patch says it is new, unless
  it is genuinely hardware-only or otherwise impossible on Linux.
- "Unsupported features" is not an instruction to ignore new language functionality. If MMB4M
  introduces a keyword, command, function, option, or normal BASIC behavior that MMB4L can
  support, add it and a test.
- Where MMB4M deliberately supports hardware not present on Linux, use MMB4L's existing
  platform/feature pattern: configuration guards, a clear unsupported result, or a documented
  Linux equivalent. Do not invent silent success.
- Add or update GoogleTest coverage in the relevant `gtest/` directory for new behavior or fixed
  edge cases. Add integration coverage under `tests/tst_*.bas` when practical.
- Fix test expectations only when the incoming behavior is intentional and the test's old
  assumption is no longer correct. Do not merely weaken or remove a failing test.
- Reuse existing test stubs and helper declarations; do not add duplicate C/C++ definitions that
  can cause linker or symbol conflicts.

### Validation

For a code or build patch:

```bash
./build.sh --clean
ctest --test-dir build/build-*  # run the smallest exact build directory available
```

The project uses CTest, and the full build is the required baseline. Verify the patch's
specific behavior as well as the complete test suite. Run integration tests after a
meaningful language, runtime, command, function, or test-suite change:

```bash
( cd tests; ../build/build-release-$(uname -m)*/mmbasic ../sptools/sptest )
( cd sptools; ../build/build-release-$(uname -m)*/mmbasic sptest )
```

Do not report success unless the relevant commands actually pass. For test failures caused by
pre-existing, unrelated environment assumptions, state that plainly and leave unrelated files
unchanged.

### Completion and Handoff

- Inspect `git diff --stat`, `git diff --check`, and `git status --short --branch`.
- Once a patch is fully resolved and validated, stage the resolved patch files and commit it.
  Preserve any unrelated pre-existing modifications and do not stage or commit `build/`,
  `dist/`, `sptools`, or other unrelated changes.
- Use the original patch subject and body as the commit message, excluding the email
  `From`, `Subject: [PATCH ...]`, and patch metadata lines. Preserve the original subject and
  body exactly, including line breaks and paragraph breaks; do not paraphrase or add a summary.
  Add the following trailers directly after the original body, with the original commit SHA and
  author shown in the patch. Use adjacent lines for `Source:` and `Original-Author:`, with no
  blank line or extra attribution between them:

  ```
  <original commit message>

  Source: https://github.com/TomSchimana/mmb4m/commit/<original SHA>
  Original-Author: <original author name> <<original author email>>
  ```

  For example:

  ```
  fix: mmbasic dies with SIGSEGV on exit when SDL is a shared library

  Source: https://github.com/TomSchimana/mmb4m/commit/350e8dd13c63dfba48dc09d8612e2f752bda50c7
  Original-Author: Tom Schimana <148782371+TomSchimana@users.noreply.github.com>
  ```

  Do not add a `Co-authored-by:` trailer or any other attribution to MMB4M patch commits.

- Never alter generated `build/` or `dist/` files, or commit them.
- If the patch is left for the user or another session, leave a concise record of:
  patch number/filename, semantic changes, resolved files, remaining rejects/conflicts,
  tests/build results, and the next patch or stopping criterion.
- Keep the commit convention from this file when asked for a commit message or to commit.
