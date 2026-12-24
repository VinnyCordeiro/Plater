# Changelog

Modified from [Rhoban/Plater](https://github.com/Rhoban/Plater) (CC BY-NC 3.0).

## 1.1.1 - 2026-12-23

- Fixed: the program looped forever when a part fitted the bounding square of a circular plate but not the circle. It now reports the part as too big.
- Fixed: in circular mode, the command line tool checked part sizes against the width and height instead of the diameter.
- Fixed: the command line tool now exits with an error code when a part cannot be processed.
- Added: GitHub Actions builds for Linux, Windows and macOS.
