# Laby Client PNG decoder crash: local reproduction

This repository records a native image-decoder crash observed while opening a PNG through Laby Client. It includes the exact PNG fixture, a deterministic generator, a PNG integrity checker, a standalone `stb_image` decoder harness, and a [technical report](docs/technical-report.md).

**Status:** A native crash in `lwjgl_stb.dll` was observed twice on the Minecraft 1.21.10 Laby Client path. The crafted PNG matches the input shape in [upstream stb issue #1860](https://github.com/nothings/stb/issues/1860), which reports a heap buffer overflow in `stbi__convert_format16`. The available Laby Client crash logs do not identify the precise native write or cryptographically bind the logged crashes to this fixture. No code execution is demonstrated. The available crashes do not establish reproduction on Laby Client 26.3.

## Contents

| Path | Purpose |
| --- | --- |
| `poc/fixture.png` | 23,171 × 23,171, 16-bit grayscale PNG; SHA-256 `2438c07a3461838ef892ffa341269e7d24a9e6a7f93de49101335fcda5aadf81` |
| `poc/generate_png.c` | Recreates the fixture without holding the decoded pixels in memory |
| `poc/verify_png.c` | Checks PNG chunks, CRCs, dimensions, and decompressed row bytes |
| `poc/decode_stb.c` | Standalone native decoder harness for a pinned vulnerable `stb_image.h` |
| `evidence/crash-observations.md` | Sanitized observations from two local JVM fatal-error logs |
| `docs/technical-report.md` | Affected path, mechanism, impact, and evidence limits |

## Reproduce the input

Requires a C compiler and the C zlib development library. Tested with GCC 14.2.0 on Windows. In PowerShell, from this repository:

```powershell
gcc -std=c11 -O2 -Wall -Wextra .\poc\verify_png.c -lz -o .\poc\verify_png.exe
gcc -std=c11 -O2 -Wall -Wextra .\poc\generate_png.c -lz -o .\poc\generate_png.exe
.\poc\verify_png.exe .\poc\fixture.png
.\poc\generate_png.exe .\poc\generated.png
Get-FileHash -Algorithm SHA256 .\poc\fixture.png, .\poc\generated.png
```

Both hashes should be `2438C07A3461838EF892FFA341269E7D24A9E6A7F93DE49101335FCDA5AADF81`. `poc/generated.png` is ignored by Git. The compressed fixture is about 1 MB, but its image data expands to more than 1 GB and an RGBA16 conversion would require 4,295,161,928 bytes. Run decoder tests in a disposable process with adequate memory.

## Reproduce in a standalone decoder

The harness needs an upstream `stb_image.h` placed at `vendor/stb_image.h`. For a pre-fix baseline, use [upstream commit `f58f558c120e9b32c217290b80bad1a0729fbb2c`](https://github.com/nothings/stb/blob/f58f558c120e9b32c217290b80bad1a0729fbb2c/stb_image.h). The header is not redistributed here. For example, with network access and GCC:

```powershell
Invoke-WebRequest -Uri 'https://raw.githubusercontent.com/nothings/stb/f58f558c120e9b32c217290b80bad1a0729fbb2c/stb_image.h' -OutFile .\vendor\stb_image.h
Get-FileHash -Algorithm SHA256 .\vendor\stb_image.h
gcc -O0 -g -fsanitize=address -I .\vendor .\poc\decode_stb.c -o .\poc\decode_stb.exe
.\poc\decode_stb.exe .\poc\fixture.png 16
```

The `16` mode requests 16-bit RGBA, matching the upstream issue's conversion. Mode `8` requests 8-bit RGBA, closer to Minecraft's `NativeImage.read` call. Record the exact header revision and sanitizer output for any new result; results can differ with a fixed header or allocation limits. The repository does not claim that this standalone harness was run against Laby Client's bundled native DLL.

## Laby Client observation

Static inspection identified this application path: `LabyChat image attachment → HttpTextureLoader → NativeImage.read → STBImage.nstbi_load_from_memory → lwjgl_stb.dll`. Two fatal-error logs from the Minecraft 1.21.10 instance show the downstream image-loader and native-decoder frames. They support a client crash on the image decode path, but the exact image URL and input hash were not logged. To check a particular Laby Client build, use only a controlled sender and recipient account, open the attachment on your own test client, and save the crash log and build information. A successful crash in a new build must be recorded as a separate observation.

## Disclosure notes

Treat the fixture as crash-capable test data. Share it with maintainers through their preferred private reporting channel until they decide how to handle disclosure. The report uses no CVE identifier; none was verified for this specific PNG issue.
