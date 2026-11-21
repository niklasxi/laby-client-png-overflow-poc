# Native PNG decoding crash in Laby Client

## Executive summary

Opening a crafted 23,171 × 23,171, 16-bit grayscale PNG through the Laby Client image path was associated with two JVM fatal-error logs whose problematic native frame is in `lwjgl_stb.dll`. The PNG has the same dimensions, bit depth, and requested RGBA conversion as the heap buffer overflow documented in [stb issue #1860](https://github.com/nothings/stb/issues/1860). The upstream issue identifies the faulty allocation in `stbi__convert_format16`; local logs establish an access violation during native image decoding, but they do not themselves prove that the same out-of-bounds write caused these crashes.

Observed impact is loss of the client process. Memory corruption is a plausible mechanism supported by the upstream issue and matching decoder input. Remote code execution, reliable exploitation, and impact on Laby Client 26.3 are **not established** by this repository.

## Background and affected path

Static inspection of the local LabyMod production JAR found a LabyChat remote-image attachment path: `RemoteImageAttachment` passes its URL to an icon/image loader; `HttpTextureLoader` handles the downloaded PNG; `NativeGameImageProvider.readPng` reaches Minecraft's `NativeImage.read`; that method calls LWJGL's `STBImage.stbi_load_from_memory`. The fatal-error logs independently show these Java and native frames, including `AbstractGameImageProvider.getImage`, `HttpTextureLoader.loadTexture`, `NativeImage.read`, `STBImage.nstbi_load_from_memory`, and `lwjgl_stb.dll`.

The two recorded fatal-error logs are from a Minecraft **1.21.10** instance on 20 November 2026. A later environment contained Laby Client **26.3**, but no matching 26.3 crash log was preserved. The application JAR inspected locally had SHA-256 `431e2e9c2e5e7ef7f91841408064a14043670f3d1b754e51404bd3890be9a4bf`. This hash identifies the inspected file, not a publicly verified release build.

The likely entry point is an image supplied by another LabyChat participant and opened by the recipient. The logs do not contain the fetched URL, its response bytes, or the fixture hash. The source-to-sink path is supported; exact attribution of each crash to `poc/fixture.png` remains an inference from the timing of the tests and matching image path.

## Vulnerability details

The fixture is a valid PNG with one `IHDR`, one `IDAT`, and one `IEND` chunk. It declares 23,171 × 23,171 pixels, 16-bit grayscale, and contains zero-valued unfiltered scanlines. The file is 1,043,772 bytes, including a 1,043,715-byte compressed `IDAT` payload. The decompressed scanline stream is 1,073,813,653 bytes, including one filter byte per row. The decoded single-channel 16-bit pixels need 1,073,790,482 bytes. Conversion to four 16-bit channels needs **4,295,161,928 bytes**, which wraps to **194,632 bytes** under unsigned 32-bit arithmetic.

[Upstream stb issue #1860](https://github.com/nothings/stb/issues/1860) reports that a 32-bit size calculation in `stbi__convert_format16` wraps for this conversion, producing a buffer of about 190 KiB before the conversion writes far beyond it. The issue includes an AddressSanitizer trace and identifies the faulty allocation. [Upstream PR #1862](https://github.com/nothings/stb/pull/1862) discusses checked multiplication for this path. This upstream analysis is strong evidence for the fixture's behavior on the affected `stb_image` source revision. No AddressSanitizer trace from Laby Client's bundled DLL is available here; a native access violation alone cannot identify the exact corrupting instruction.

The source of untrusted data is the PNG downloaded for a chat image. The relevant trust boundary is the transition from an attacker-supplied compressed image to native allocation and pixel conversion in the recipient's process. The user action in the recorded scenario was clicking/opening the image. Automatic rendering of every thumbnail or other client image surface was not tested.

## Proof of concept and observations

1. `poc/fixture.png` is the input. SHA-256: `2438c07a3461838ef892ffa341269e7d24a9e6a7f93de49101335fcda5aadf81`.
2. `poc/generate_png.c` recreates the input using zlib. `poc/verify_png.c` checks the PNG structure, CRCs, and decompressed byte count.
3. `poc/decode_stb.c` exercises an explicitly selected upstream `stb_image.h` in a standalone process, with 16-bit or 8-bit RGBA output. Its results must be attributed to the header revision used.
4. The observed Laby Client crashes are summarized in [sanitized crash observations](../evidence/crash-observations.md). Both report `EXCEPTION_ACCESS_VIOLATION (0xc0000005)` and `lwjgl_stb.dll+0x5d77` as the problematic frame. Those logs were kept out of the repository because they contain local runtime details and command-line secrets.

No successful standalone AddressSanitizer run, debugger instruction mapping, or code execution is claimed unless separately recorded with its output. A current client build may include a fix or an independent limit that rejects the input.

## Exploitability and severity

The demonstrated outcome is a native client crash after image decoding. The upstream bug is a heap buffer overflow and may be security relevant because memory corruption can, in some circumstances, be turned into code execution. That possibility is **not a demonstrated result** for Laby Client. The report does not establish control over the overwritten bytes, heap layout, or instruction pointer; the all-zero fixture demonstrates the boundary condition, not an RCE chain.

The attacker-controlled surface appears to be a remotely supplied image in chat, but the exact delivery conditions and any automatic display behavior require separate testing. No CVE number has been verified for this issue. Do not reuse identifiers from unrelated `stb_image` vulnerabilities.

## Remediation and verification

- Update the image decoder to an upstream revision that includes a checked size calculation for `stbi__convert_format16`, then rebuild the native library used by the client. Verify the exact source revision included in the shipped LWJGL binary.
- Apply checked multiplication and strict pixel/decoded-byte limits before native decoding, including PNGs. An image that implies more memory than the client intends to allocate should be rejected before conversion.
- Re-run this fixture and nearby dimension/bit-depth cases against the patched native decoder under AddressSanitizer or another memory checker. Also verify that the application treats decoder rejection as an image-load failure without terminating the client.

## Evidence and source links

- [Sanitized local crash observations](../evidence/crash-observations.md)
- [Upstream stb issue #1860](https://github.com/nothings/stb/issues/1860)
- [Upstream stb PR #1862](https://github.com/nothings/stb/pull/1862)
- [Pinned pre-fix upstream header](https://github.com/nothings/stb/blob/f58f558c120e9b32c217290b80bad1a0729fbb2c/stb_image.h)

## Summary

This repository preserves a deterministic input and two sanitized client-crash observations for a suspected Laby Client exposure to the known `stb_image` 16-bit conversion overflow. A fixed-build comparison and native sanitizer trace are the next evidence needed to make a conclusive product-specific heap-overflow claim.
