# ![icon](img/icon.ico) Pan Tilt Zoom Control Software

## Overview
The Pan Tilt Zoom (PTZ) Control Software allows you to control Pelco-D compatible PTZ cameras through a single, user-friendly Qt interface. It supports pan, tilt, zoom, focus, user-defined presets, keyboard control, and configuration saving on both Windows and Linux.

## Screenshots

| Windows | Linux |
| :---: | :---: |
| ![Windows Screenshot](img/ui_screenshot.jpg) | ![Linux Screenshot](img/ui_screenshot_linux.png) |

## Features
- **Pan & Tilt Control**: Directional movement buttons and optional keyboard arrow control.
- **Zoom & Focus Control**: Zoom in/out and Focus near/far buttons.
- **Pelco-D Presets**: User-configurable Camera Address (`1–255`) and Preset ID (`1–255`) with **Set**, **Call**, and **Clear** actions (automatic checksum calculation).
- **Configuration Saving**: Save settings (serial port, baudrate, keyboard & preset options) to `.ini` files via **File → Save / Save Config As**.
- **Built-in Help & Real-Time Command Log**: Displays generated Pelco-D hex commands and includes usage instructions.
- **Cross-Platform Icons**: Standard freedesktop icon theme names for clean display on Linux and Windows.
- **Python CLI Scripts**: Included under `cli/` for terminal-based and automated Pelco-D testing.

## Installation
### Prerequisites
[![Qt - >= 6.0](https://img.shields.io/badge/Qt->_6.0-2ea44f)](https://www.qt.io/product/qt6)

### Build from Source (Linux / Ubuntu / Mint)
```bash
sudo apt install cmake build-essential qt6-base-dev qt6-serialport-dev
cmake -B build
cmake --build build -j$(nproc)
./build/PTZControl
```

Pre-built binaries for **Windows** and **Linux** are available on the [Releases](https://github.com/mcagriaksoy/PTZControl/releases) page.

## Changelog
See [CHANGELOG.md](CHANGELOG.md) for version history.

## Contributing
We welcome contributions! Please follow these steps:
1. Fork the repository.
2. Create a new branch (`git checkout -b feature-branch`).
3. Commit your changes (`git commit -m 'Add some feature'`).
4. Push to the branch (`git push origin feature-branch`).
5. Open a pull request.

## License
This project is licensed under the **GNU General Public License v3.0 (GPL-3.0)**. See the [LICENSE](LICENSE) file for details.

This program comes with ABSOLUTELY NO WARRANTY. Copyright (C) 2024 Mehmet Cagri Aksoy.

## Contact
For any questions or feedback, please contact me via my profile on [GitHub](https://github.com/mcagriaksoy).

---

Thank you for using my Pan Tilt Zoom Control Software!
