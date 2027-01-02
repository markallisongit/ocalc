# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.1] - 2027-01-02

### Changed
- Tightened mode, category, and unit picker hover highlights to hug their content with balanced horizontal padding and snug height.
- Removed the washed-out Material modal dim overlay on unit, history, and shortcuts popups so all popups share a consistent backdrop.
- Refactored core internals into focused `UnitConverter`, `CalculatorEngine`, `PreferencesStore`, and `AppSession` modules, moved WCAG contrast derivation into `Theme`, and isolated `shell.toml` in tests.

## [1.0.0] - 2026-12-28

### Added
- Standard, Scientific, and Convert views (`Ctrl+1`, `Ctrl+2`, `Ctrl+3`) with a responsive keypad layout that adapts as the window resizes.
- Standard and Scientific calculation features, including memory storage, degree/radian toggle, session history (`Ctrl+H`) with recall, clipboard copy/paste, and a shortcuts overlay (`F1`).
- Bidirectional unit converter with unit swap (`Ctrl+R`) and live conversion output.
- Persistence of the last active view across launches, plus converter category, selected units, and active input side.
- Live Omarchy theme following (palette, light/dark mode, and Hyprland window rounding).
- Localization support following the Omarchy desktop language, with English, Danish, and Arabic translation catalogs.
- Arch Linux packaging script (`bin/package`), Qt Test suite (`bin/test`), and CI workflow targeting `archlinux:latest`.

[1.0.1]: https://github.com/markallisongit/ocalc/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/markallisongit/ocalc/releases/tag/v1.0.0
