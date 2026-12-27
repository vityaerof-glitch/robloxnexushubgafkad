# Native Windows release

Prebuilt binaries for the native engine, produced by `./build.sh release`.

| file | size | what it is |
|---|---|---|
| `ProjectCarl.exe` | 319,488 bytes | the game, x86-64 PE32+, GUI subsystem 2 |
| `ProjectCarl-Windows-x64.zip` | 169,788 bytes | the same exe plus `README.md` and `docs/` |

## Requirements

Windows 10 or later. The executable imports only `KERNEL32.dll`, `USER32.dll`,
`GDI32.dll` and the `api-ms-win-crt-*` API sets, which the operating system
resolves itself — there are no third-party DLLs to ship alongside it.

## Running it

Double click `ProjectCarl.exe`. Press `F12` to write a numbered 24-bit bitmap
of the current frame into the working directory.

Rebuild from source with:

```sh
cd ProjectCarlNative
python3 -m venv .venv && .venv/bin/pip install ziglang
ZIG="$PWD/.venv/bin/zig" ./build.sh release
```
