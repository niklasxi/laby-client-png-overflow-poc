# Native PNG decoding crash in Laby Client

## Observed impact

Two JVM fatal-error logs from a Minecraft Java 1.21.10 instance on 20 November 2026 recorded a crash in `lwjgl_stb.dll` during PNG decoding. The crash terminated the client. A later environment contained Laby Client 26.3, for which the investigation recorded no matching crash log. [Sanitized crash observations](../evidence/crash-observations.md).

The repository records this issue as fixed in Laby Client. The available evidence does not identify the first fixed build, the shipped decoder revision, or the exact client-side change.

## Decoder analysis

Inspection of the application JAR showed that Laby Chat images reach Minecraft's `NativeImage.read`, which delegates decoding to LWJGL's native `stb_image` library. The fatal-error logs include frames from the image loader, `NativeImage.read`, and the decoder. The logs omit the attachment URL, response bytes, and image hash, so they cannot tie either crash to a specific input.

The upstream report describes a heap buffer overflow in `stbi__convert_format16`. Its output-size calculation can overflow before allocation, leaving the conversion with a buffer too small for the decoded pixels. That mechanism could explain the observed crashes. A native trace identifying the failing write would be needed to confirm it in Laby Client. The local evidence establishes process termination and provides no evidence of code execution or automatic triggering. [Upstream decoder issue](https://github.com/nothings/stb/issues/1860).

## Remediation and verification

Use checked arithmetic when computing the size of the converted image. Enforce pixel and decoded-byte limits before entering the native decoder. If the decoder rejects an image, the client should report an image-load failure and keep running. [Upstream patch proposal](https://github.com/nothings/stb/pull/1862).

Confirm the decoder revision bundled with the fixed LWJGL binary. In regression tests, verify that valid PNGs still render, out-of-bounds sizes are rejected, and an image-load failure leaves chat and the client responsive. Run the decoder tests with a memory checker to catch out-of-bounds accesses.
