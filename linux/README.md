# bloodimg on Linux

bloodimg is the image viewer vkimg written in Blood, with the looks and the menus of bloodpix. It's made and tested on PikaOS
(Debian) with the Zoolander desktop on Wayland, last on 1 January 2027 with Blood 0.0.30.

## Building

You need:

- Blood in the version that `workspace.blood` names, on the `PATH` or in `../tools/blood-<version>`.
- Clang 19 or newer, and the development packages:

  ```sh
  sudo apt install clang pkg-config libwayland-dev libxkbcommon-dev libxcb1-dev libdbus-1-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev
  ```

- [wgpu-native 29](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1): unpack `wgpu-linux-x86_64-release.zip` into
  `../tools/wgpu-native-29`, or set `WGPU` to where it is.

```sh
linux/build.sh             # makes build/bloodimg
linux/build.sh --install   # also puts it into ~/.local, with a menu entry
BLOOD_CC=../tools/wgpu-native-29/bin/wgpu-clang blood test
```

wgpu-native goes into the program, so `build/bloodimg` runs without it. It needs a Vulkan driver.

## Files

- The settings are in `~/.config/bloodimg/settings.toml`. They're written when they change, and lines of your own stay there.
- Small pictures for the folder view are kept in `~/.cache/bloodimg/thumbnails`. They can be deleted at any time.
- "Edit in bloodpix" opens a PNG file without edits itself. Others are handed over as a copy in `/tmp/bloodimg`.

`BLOODIMG_TIMINGS=1` prints when images are loaded and on the screen.

## What's different from vkimg

- GIF (its first frame) and WebP open too. Saving them makes another file, as PNG, JPEG or BMP.
- An image can have at most 67 million pixels, which is the limit of the `image` package.
- `ui` in Blood 0.0.30 has no way to drop files on the window on Linux.
- PNG files have no setting for how tightly they're packed.

## How it stays fast

- The first image is read while the window opens, and the ones next to the shown one are read ahead.
- Each image has copies at half the size again and again, and the part that's in view is drawn from the nearest larger one on all
  cores. So only as many pixels as the window has go to the graphics card, however large the image is.
- Nothing runs while nothing changes. The workers wake the window through an eventfd.

`native/linux/ext-data-control-v1.*` come from `wayland-scanner` and wayland-protocols 1.50.
