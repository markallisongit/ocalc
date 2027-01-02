# Ocalc

A lightweight C++ and Qt Quick calculator and unit converter for Omarchy. It follows your desktop theme and language live and rearranges the keypad as you resize the window.

https://github.com/user-attachments/assets/cfbeb958-9fdb-4a46-ac5a-f0a958d56eb7

## Install or update on Omarchy

Paste this single command in a terminal on any up-to-date x86_64 Omarchy machine (installs or updates cleanly from [GitHub Releases](https://github.com/markallisongit/ocalc/releases/latest)):

```sh
curl -fLo /tmp/ocalc.pkg.tar.zst https://github.com/markallisongit/ocalc/releases/latest/download/ocalc-x86_64.pkg.tar.zst && sudo pacman -U /tmp/ocalc.pkg.tar.zst && rm /tmp/ocalc.pkg.tar.zst
```

Open **Ocalc** from the app launcher with **Super + Space**.

- **Update:** re-run the same command above whenever a new release is published.
- **Uninstall:** `sudo pacman -R ocalc`

## Use

Switch between Standard, Scientific and Convert with `Ctrl+1`, `Ctrl+2` and `Ctrl+3`. In Convert, select either value to edit it (`Ctrl+I`) or press `Ctrl+R` to swap units. `Ctrl+H` opens session history. `F1` shows all shortcuts.

[Wide tile preview](docs/ocalc.png) · [Convert preview](docs/convert.png) · [Theme gallery](docs/themes.png)

## Build from source

Install the build dependencies on Omarchy / Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg
```

Clone the repository and build + install the Arch package:

```sh
git clone https://github.com/markallisongit/ocalc.git
cd ocalc
bin/package
sudo pacman -U ./build/ocalc-x86_64.pkg.tar.zst
```

For local development, run `bin/test` and launch `./build/ocalc`.
