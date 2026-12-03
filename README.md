# Laby Client PNG decoder crash

**Status.** Fixed in Laby Client, according to the original report.

Opening a PNG attachment in Laby Chat could crash the Java client during native image decoding.

## Generate the PNG

From the repository root, compile and run the [C generator](poc/generate_png.c) with zlib:

```sh
cc poc/generate_png.c -lz -o poc/generate_png
./poc/generate_png poc/generated.png
```

The generated image is saved as `poc/generated.png`.

**Decoder hardening.** Check the decoded size for integer overflow and reject images that exceed pixel or memory limits before native conversion. A rejected image should fail to load without closing the client.
