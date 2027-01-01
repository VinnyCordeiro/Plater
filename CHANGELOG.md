# Changelog

Modified from [Rhoban/Plater](https://github.com/Rhoban/Plater) (CC BY-NC 3.0).

## 1.1.3 - 2026-12-30

- Fixed: the 3D preview filled only part of its area on Retina and scaled screens.
- Fixed: "Save config.json" could fail without any message. Settings are now saved in the user's settings folder.
- Fixed: a long error message widened the window, and an old error stayed after the parts or settings changed.
- Fixed: "Random iterations" was enabled again after a run; "Previous" was misspelled.
- Fixed: links were hard to read on dark themes.
- Fixed: the degree symbol was garbled in the Windows command line help.
- Changed: a part that doesn't fit is skipped, with a "Skip" button, when the warning option is on.
- Changed: the progress bar is green while arranging and blue while saving.
- Fixed: missing program icon on macOS and in the Linux .tar.gz. On Wayland, Plater now runs through XWayland.
- Changed: About window title line and Rhoban link; the fork link is on its own line.
- Changed: About window and command line links; release file names; "spdx:" removed from Windows license names.

## 1.1.2 - 2026-12-27

- Fixed: the program hung when the number of threads was zero or not a number. It now uses one thread.
- Fixed: the program logo was missing unless started from the source folder, and the About window cut off text.
- Added: a "Third-party licenses" button in the About window, where the notices are shipped.
- Fixed: on Windows, the program crashed on file paths with accented or other non-English characters.
- Fixed: a part file that can't be opened now shows an error instead of closing the program.
- Fixed: the 3D preview could use plate values before they were set.
- Added: optional warning, when opening a part, that it doesn't fit on the plate (off by default).
- Added: progress of saving the plates, in blue, on the progress bar.
- Added: macOS build for Apple Silicon (not yet tested on a Mac).
- Added: third-party license notices in the Windows package, the AppImage and the release notes.
- Added: AppImage package for Linux.

## 1.1.1 - 2026-12-23

- Fixed: the program looped forever when a part fitted the bounding square of a circular plate but not the circle. It now reports the part as too big.
- Fixed: in circular mode, the command line tool checked part sizes against the width and height instead of the diameter.
- Fixed: the command line tool now exits with an error code when a part cannot be processed.
- Added: GitHub Actions builds for Linux and Windows.
