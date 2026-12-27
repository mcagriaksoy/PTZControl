# Changelog

All notable changes to this project will be documented in this file.

## [1.2.0] - 2026-12-27

### Added
- **Pelco-D Preset Control**: Directly in `mainwindow.ui` with user-configurable Camera Address (`1–255`), Preset ID (`1–255`), and **Set / Call / Clear** buttons with automatic Pelco-D checksum calculation.
- **Save / Save Config As**: Persists serial port, baudrate, keyboard control, and preset settings to `.ini` files using `QSettings`.
- **Rich-Text Help Dialog**: Added usage instructions for connection, movement, presets, config saving, and Linux serial port permissions (`dialout`).
- **GitHub Actions Release Workflow**: Automatically builds Linux and Windows Qt 6 release binaries on `v*` tag pushes.
- **Linux Screenshot**: Added Linux UI screenshot to `README.md`.

### Fixed
- **Thread Safety**: Moved `SerialPortWorker::writeDataToCom` to `public slots:` and invoked it via `Qt::QueuedConnection` instead of calling across threads directly.
- **Double-Connect Bug**: Removed duplicate manual `connect()` calls for `connectButton` and `stopButton`.
- **Pointer Safety**: Initialized `worker` to `nullptr` and cleared it on disconnect; added empty port validation.
- **Keyboard Control**: Only handles arrow keys when `Keyboard Control` is checked instead of intercepting every keypress.
- **Qt Runtime Warnings**: Moved manually connected `on_*` handlers out of `private slots:` to eliminate `QMetaObject::connectSlotsByName` warnings.
- **Linux Icons & Layout**: Switched Qt 6.7+ `QIcon::ThemeIcon::*` names to standard freedesktop theme names (`go-up`, `go-down`, `go-previous`, `go-next`, `document-send`, `application-exit`) and adjusted `groupBox` inner margins for `Connection Status`, `PT Movements`, and `Focus/Zoom`.
- **Build Fix**: Removed missing `resources/icon.rc` reference from `CMakeLists.txt`.
- **Python CLI Scripts**: Fixed misaligned `print` statement, `if`/`elif` bug, unnecessary empty serial write, and added cross-platform port input support.
- **Legal Notices**: Corrected About dialog license label from LGPL v3.0 to **GNU GPL v3.0** to match `LICENSE`, added warranty disclaimer, and updated `README.md`.

### Removed
- Removed `.vscode/settings.json` from version control and added `.vscode/` to `.gitignore`.

## [1.1.0] - 2024
- Added version tracker, updated About dialog, and keyboard shortcuts.
