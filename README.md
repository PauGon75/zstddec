# zstddec

GStreamer plugin that decompresses Zstandard (zstd) streams.

## Requirements

- GStreamer 1.x development files (`libgstreamer1.0-dev`)
- libzstd development files (`libzstd-dev`)
- Meson and Ninja

## Build

```bash
meson setup build
ninja -C build
```

## Test

Compress a file, decompress it with the plugin and compare:

```bash
zstd -q file.txt -o file.txt.zst
GST_PLUGIN_PATH=build gst-launch-1.0 filesrc location=file.txt.zst ! zstddec ! filesink location=out.txt
cmp file.txt out.txt && echo OK
```
