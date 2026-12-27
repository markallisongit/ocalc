# Sumly

A lightweight C++ and Qt Quick calculator for Omarchy. It follows your desktop theme and rearranges the keypad as you resize the window.

![Sumly in a wide tile](docs/sumly.png)

## Install or update on Omarchy

On an up-to-date x86_64 machine, sign in to GitHub and download [sumly-x86_64.pkg.tar.zst](https://github.com/markallisongit/sumly/releases/latest/download/sumly-x86_64.pkg.tar.zst). From the download folder, run

```sh
sudo pacman -U ./sumly-x86_64.pkg.tar.zst
```

Open **Sumly** with Super + Space. For updates, download the new package and repeat the command with the new file. Remove it with `sudo pacman -R sumly`.

## Use

Switch between Standard, Scientific and Convert with Ctrl+1, Ctrl+2 and Ctrl+3. In Convert, select either value to edit it or press Ctrl+R to swap units. Ctrl+H opens session history. F1 shows shortcuts.

[Convert preview](docs/convert.png) · [Theme gallery](docs/themes.png)

## Build from source

With base-devel, cmake, qt6-base, qt6-declarative and qt6-svg installed, run `bin/package` to build and test the package in `build/`. For development, run `bin/test` and launch `./build/sumly`.
