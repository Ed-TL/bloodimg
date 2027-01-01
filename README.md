# <img src="linux/bloodimg.png" width="32" alt=""> bloodimg

A fast and simple image viewer for Linux and Windows, written in [Blood](https://github.com/anomalyco/blood). It's a port of
an earlier viewer, vkimg.

![bloodimg showing an image, with its menus in Finnish](docs/screenshot.png)

- Opens PNG, JPEG, GIF (the first frame), BMP and WebP, and saves PNG, JPEG and BMP.
- Goes through the images of a folder, with the next and previous ones read ahead, or shows them all in a folder view.
- Rotates, flips and resizes images, and changes their brightness and gamma or makes them grey. Edits can be undone, and the
  file only changes when you save.
- Copies images to the clipboard and moves files to the trash.
- Speaks English and Finnish.

An image can have at most 67 million pixels.

## Building

There are no ready-made programs to download yet. You need Blood 0.0.30, the version that `workspace.blood` names.

**Linux:** some packages and wgpu-native are needed too. [linux/README.md](linux/README.md) lists them.

```sh
linux/build.sh             # makes build/bloodimg
linux/build.sh --install   # also puts it into ~/.local, with a menu entry
```

**Windows:** Blood's own support for Windows is still experimental. See its
[Windows guide](https://github.com/anomalyco/blood/blob/v0.0.30/docs/windows-bootstrap.md) for setting it up.

```powershell
mkdir build
blood build app -o build/bloodimg.exe
```

## Using it

Give it an image or a folder, or start it without either and press Ctrl+O:

```sh
bloodimg photo.jpg
bloodimg ~/Pictures
```

| Keys | |
| --- | --- |
| ← → or the wheel | Previous and next image |
| Home, End | First and last image |
| + − or Ctrl and the wheel | Zoom in and out |
| 0, 1 | Fit to window, actual size |
| G or Esc | Folder view |
| F | Full screen |
| Ctrl+R, Ctrl+Shift+R | Rotate right, rotate left |
| Ctrl+Z, Ctrl+Y | Undo, redo |
| Ctrl+S, Ctrl+Shift+S | Save, save as |
| Ctrl+C | Copy image |
| Del | Move to the trash |

F1 shows all of them. Once you've zoomed in, the wheel keeps zooming and dragging moves the image.

## Settings

The settings are in `~/.config/bloodimg/settings.toml` on Linux and `%LOCALAPPDATA%\bloodimg\settings.toml` on Windows. Most of
them follow what you do in the program, but these two can only be changed in the file:

- `jpeg_quality` under `[save]`, from 1 to 100. It's 92 at first.
- `bloodpix` under `[tools]`: the program that "Edit in bloodpix" in the File menu starts.
  [bloodpix](https://github.com/Ed-TL/bloodpix) is a pixel editor, but any program that takes an image on its command line will do.

## The code

- `core` is the engine: reading and writing images, edits, scaling and sorting. It knows nothing of windows or files.
- `native` is what's needed from Linux and Windows, such as the file dialogs, the clipboard and the trash, partly in C.
- `app` is the window, the menus and the workers.

`blood test` runs the tests. On Linux it needs `BLOOD_CC`, as [linux/README.md](linux/README.md) shows.

## License

[MIT](LICENSE). The files `native/linux/ext-data-control-v1.*` are made from a Wayland protocol and have their own license in
them.
