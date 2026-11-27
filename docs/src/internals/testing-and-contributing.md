# Testing, Interop & Contributing

## Running the Test Suite

`gitport` ships with 19 zero-dependency C unit & Git-CLI interoperability test suites plus standalone C99 and C++11 single-header verification:

```sh
# Build static lib, shared lib, and dist/gitport.h
make all

# Run all 19 test suites + C99 & C++11 single-header tests under ASan + UBSan
make test

# Build the mdBook documentation website
make docs

# Clean build artifacts
make clean
```

All code is compiled with:
- `-std=c99 -Wall -Wextra -Werror -pedantic`
- `-fsanitize=address,undefined -fno-omit-frame-pointer` (during `make test`)
- Standalone `dist/gitport.h` is additionally compiled as `-std=c++11 -Wall -Wextra -Werror -pedantic` to guarantee clean C++ compatibility.

---

## Single-Header Amalgamation

`dist/gitport.h` is **never edited by hand**. It is generated from `include/gitport/*.h`, `src/internal/*.h`, and `src/*.c` in topological dependency order by:

```sh
python3 tools/amalgamate.py dist/gitport.h
```

When adding a new module:
1. Add its header/source to `Makefile` (`LIB_SRCS`, `TEST_SRCS`).
2. Add its header/source to `tools/amalgamate.py` in dependency order.
3. Run `make all && make test` to verify both modular and single-header builds.

---

## Git Commit Conventions

This repository maintains a clean, atomic, rollback-safe Git history:
- Use Conventional Commit prefixes: `feat(<scope>):`, `fix(<scope>):`, `refactor(<scope>):`, `test(<scope>):`, `build:`, `docs:`, `chore:`.
- Every commit must compile cleanly and pass `make test`.
- Regenerate `dist/gitport.h` in dedicated `build(dist):` commits at phase/release boundaries so source diffs remain concise and reviewable.
