# Sanitized local crash observations

These excerpts omit the full JVM command line because it contained account/session material. Original logs remain outside this repository. Hashes are provided so the original files can be matched without distributing them.

| Observation | Local log name | SHA-256 | Time in log |
| --- | --- | --- | --- |
| A | `hs_err_pid21784.log` | `0e9ad9365fc0503ff59034be3d2871da9ecc0eae138f1221aff644ca3225d6de` | 20 Nov 2026 02:20:14, Europe/Berlin |
| B | `hs_err_pid24396.log` | `6338d97a83a3327e939dcaaa1ac5c5b8d65ea5c111e3e5ed93c6d3a01a7e1dac` | 20 Nov 2026 02:23:02, Europe/Berlin |

Both logs report the following relevant frames (format abbreviated, repeated addresses omitted):

```text
EXCEPTION_ACCESS_VIOLATION (0xc0000005)
Problematic frame: C [lwjgl_stb.dll+0x5d77]
J org.lwjgl.stb.STBImage.nstbi_load_from_memory(...)
J com.mojang.blaze3d.platform.NativeImage.read(...)
J net.labymod.core.client.resources.texture.AbstractGameImageProvider.getImage(InputStream)
j net.labymod.core.client.resources.texture.loader.HttpTextureLoader.loadTexture(...)
j net.labymod.core.client.resources.texture.loader.TextureLoaderRepository.executeTextureLoader(...)
```

Both fatal-error logs' version arguments identify Minecraft 1.21.10. They were created minutes after the local PNG fixture was generated. They do not record the downloaded image URL or SHA-256. Thus they show a repeatable native decoder crash on the Laby image-loading path, while the exact input-to-log association remains unverified.
