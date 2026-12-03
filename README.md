# Laby Client PNG decoder crash

**Status.** Fixed in Laby Client, according to the original report.

Opening a PNG attachment in Laby Chat could crash the Java client during native image decoding.

**Decoder hardening.** Check the decoded size for integer overflow and reject images that exceed pixel or memory limits before native conversion. A rejected image should fail to load without closing the client.
