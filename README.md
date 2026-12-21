<div align="center">

<img src="https://readme-typing-svg.demolab.com?font=JetBrains+Mono&weight=500&size=28&duration=3500&pause=1200&color=F97316&center=true&vCenter=true&width=700&lines=cloakstr.;Compile-Time+String+Obfuscation.;Single-Header+C%2B%2B17%2F20%2F23." />

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-17%20%7C%2020%20%7C%2023-F97316?style=flat-square&logo=cplusplus&logoColor=white" />
  <img src="https://img.shields.io/badge/Header--Only-Single%20File-181818?style=flat-square" />
  <img src="https://img.shields.io/badge/License-MIT-5865F2?style=flat-square" />
  <a href="https://github.com/hatingnights">
    <img src="https://img.shields.io/badge/Author-hatingnights-181818?style=flat-square&logo=github" />
  </a>
</p>

</div>

<br />

## Overview

**cloakstr** is a lightweight, single-header C++17/20/23 library for **compile-time string obfuscation**.

It prevents plaintext string literals from appearing in compiled binaries by obfuscating them at compile time with an **FNV-1a + SplitMix64** keystream and deobfuscating them on demand at runtime, with automatic `volatile` memory wiping on scope exit.

> **Security Notice**: `cloakstr` is a **string obfuscation** tool designed to deter casual static analysis (e.g. `strings` or hex-editor inspection). It is **not** a cryptographic library and must **not** be used to protect passwords, API keys, or sensitive credentials.

<br />

## Features

<table>
<tr>
<td width="50%" valign="top">

**01 / Compile-Time Obfuscation**

Plaintext literals are never stored in `.rdata` or `.rodata`.

- FNV-1a + SplitMix64 keystream
- `O(N)` compile-time evaluation
- Unique per-call-site seeds (`__FILE__`, `__LINE__`, `__COUNTER__`, `__TIME__`, `__DATE__`)

</td>
<td width="50%" valign="top">

**02 / Safe State & Memory**

Explicit state machine and automatic memory wiping.

- `Encrypted`, `Decrypted`, and `Cleared` states
- `volatile` zero-fill on destruction, move, and `clear()`
- Idempotent `encrypt()` and `decrypt()`

</td>
</tr>
<tr>
<td width="50%" valign="top">

**03 / Modern C++ & Unicode**

Zero external dependencies, drop-in single header.

- C++17, C++20, and C++23 compatible
- `char`, `wchar_t`, `char16_t`, `char32_t`, `char8_t`
- `std::basic_string_view` via `.view()`

</td>
<td width="50%" valign="top">

**04 / Cross-Platform & Tested**

Verified across compilers and optimization levels.

- MSVC, Clang, and GCC
- Debug (`-O0`) and Release (`-O2` / `-O3`)
- CMake + CTest & GitHub Actions CI

</td>
</tr>
</table>

<br />

## Quick Start

Copy [include/cloakstr.hpp](include/cloakstr.hpp) into your project and include it:

```cpp
#include "cloakstr.hpp"
#include <cstdio>

int main() {
    auto secret = CLOAKSTR("Hello from cloakstr!");
    std::printf("%s\n", secret.c_str()); // deobfuscates on first use
    // automatically wiped when leaving scope
}
```

<br />

## API Reference

| Method | Description |
| :--- | :--- |
| `decrypt()` / `get()` / `c_str()` | Deobfuscates in-place if `Encrypted` and returns `CharT*` (or `const CharT*`). Idempotent; returns zeroed buffer if `Cleared`. |
| `encrypt()` | Re-obfuscates in-place if `Decrypted`. Idempotent; no-op if `Encrypted` or `Cleared`. |
| `clear()` | Securely zeroes the internal buffer via `volatile` writes and sets state to `Cleared`. |
| `view()` | Returns `std::basic_string_view<CharT>` (deobfuscates if `Encrypted`, returns empty view if `Cleared`). |
| `is_encrypted()` / `is_decrypted()` / `is_cleared()` | Queries the current `cloakstr::State`. |
| `size()` / `length()` | Returns buffer size (including null terminator) or string length (excluding null terminator). |
| `operator CharT*()` | Implicit conversion that calls `decrypt()`. |

<br />

## Building & Testing

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

<br />

---

<div align="center">

### Built for clean, modern C++.

<a href="https://github.com/hatingnights">GitHub</a> ·
<a href="https://discord.com/users/459272143528525834">Discord</a> ·
<a href="https://ragestudios.it/">Rage Studios</a>

<br /><br />

<sub>Designed & developed by hatingnights · Rage Studios · MIT License</sub>

</div>
