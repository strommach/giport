# Installation & Integration

`gitport` has **zero external dependencies** and requires only a standard **C99** (or **C++11+**) compiler.

---

## Option 1: Single-Header Drop-In (Recommended for Most Projects)

Copy [`dist/gitport.h`](https://github.com) into your project.

In **exactly one** `.c` or `.cpp` file, define `GITPORT_IMPLEMENTATION` before including `gitport.h`:

```c
#define GITPORT_IMPLEMENTATION
#include "gitport.h"
```

In all other translation units, include it as a normal header:

```c
#include "gitport.h"
```

### Static Linkage Mode

If you want all `gitport` symbols to have internal (`static`) linkage inside a single translation unit:

```c
#define GITPORT_STATIC
#define GITPORT_IMPLEMENTATION
#include "gitport.h"
```

### Compiling with a Single Command

```sh
# C99
cc -std=c99 -O2 -Idist main.c -o myapp

# C++11+
c++ -std=c++11 -O2 -Idist main.cpp -o myapp
```

No `-lz`, `-lcrypto`, `-lcurl`, or `-lgit2` flags are required.

---

## Option 2: Modular Static or Shared Library (Makefile)

Build the static archive (`build/libgitport.a`), shared library (`build/libgitport.dylib` on macOS / `build/libgitport.so` on Linux), and regenerate `dist/gitport.h`:

```sh
make all
```

### Linking Against the Static Library

```sh
cc -std=c99 -Iinclude main.c build/libgitport.a -o myapp
```

### Linking Against the Shared Library

```sh
# macOS
cc -std=c99 -Iinclude main.c -Lbuild -lgitport -Wl,-rpath,build -o myapp

# Linux
cc -std=c99 -Iinclude main.c -Lbuild -lgitport -Wl,-rpath,'$ORIGIN/build' -o myapp
```

---

## Option 3: Using `gitport` from Other Languages (C FFI)

Because every public function uses strict C99 ABI types (`extern "C"` guards, fixed-width integers from `<stdint.h>`, explicit heap ownership), `gitport` binds cleanly to any FFI-capable language.

### Python (`ctypes`) Example

```python
import ctypes

lib = ctypes.CDLL("./build/libgitport.dylib")  # or libgitport.so
lib.gp_version_string.restype = ctypes.c_char_p
print("gitport version:", lib.gp_version_string().decode())
```

### Zig (`@cImport`) Example

```zig
const gp = @cImport({
    @cDefine("GITPORT_IMPLEMENTATION", "1");
    @cInclude("gitport.h");
});
```

---

## Building This Documentation Book

With `mdBook` installed:

```sh
make docs
# Or serve live with hot reload:
mdbook serve docs --open
```
