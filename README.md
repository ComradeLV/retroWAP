# retroWAP — WAP/WML Browser and Debugging Toolkit

## Project Overview
retroWAP is a cross-platform (Linux/macOS/Windows) WAP/WML microbrowser built with Qt Widgets and a custom renderer (no QtWebEngine). It fetches WML decks over HTTP(S), parses WML 1.1–1.3 content, and renders cards with interactive form inputs and actions. The app includes dockable panels for actions and debugging so you can inspect decks, responses, and parser warnings from the first run.

## Feature List (Supported WML Tags)
**Structure**
- `<wml>`, `<head>` (ignored), `<template>`, `<card>`

**Text & Formatting**
- `<p>`, `<br/>`, `<pre>`
- `<b>`, `<i>`, `<u>`, `<em>`, `<strong>`, `<big>`, `<small>`

**Navigation**
- `<a>`, `<anchor>`, `<go>`, `<prev/>`, `<noop/>`
- `<onevent type="onenterforward">` (partial)

**Actions**
- `<do type="accept|prev|help|options|reset|unknown">` (template + card inheritance)

**Forms (Critical)**
- `<input>` (`text`, `password`, `numeric`)
- `<select>` / `<option>` (single + `multiple`)
- `<textarea>`
- `<fieldset>`, `<label>` (best-effort)

**Lists**
- `<ul>`, `<ol>`, `<li>`

**Images**
- `<img src alt>` (placeholder rendering)

**Tables**
- `<table>`, `<tr>`, `<td>` (tolerant rendering)

**Variables**
- `$(var)` substitution
- `<setvar>`

## Known Limitations
- Rendering is a pragmatic Qt Widgets layout (not a pixel-perfect WML engine).
- `<img>` uses a placeholder label (no image decoding yet).
- WML event handling is limited to `onenterforward`.
- Parsing is XML-based and may be strict with malformed WML.

## Build & Run Instructions
The project uses CMake and Qt (Widgets + Network). These steps assume a clean machine with no Qt installed.

### 1) Ubuntu / Debian-based
**Install required packages**
```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build
```

**Install Qt (Option A: Qt installer)**
1. Download the Qt Online Installer from https://www.qt.io/download.
2. Install Qt 6.x and the Qt Tools component (CMake integration).

**Install Qt (Option B: apt packages)**
```bash
sudo apt install -y qt6-base-dev
```

**Configure & build**
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

**Run**
```bash
./build/app/retroWAP
```

### 2) macOS
**Install Xcode Command Line Tools**
```bash
xcode-select --install
```

**Install Qt (Option A: Qt installer)**
1. Download the Qt Online Installer from https://www.qt.io/download.
2. Install Qt 6.x and the Qt Tools component.

**Install Qt (Option B: Homebrew)**
```bash
brew install qt
```

**Configure & build**
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

**Run**
```bash
./build/app/retroWAP
```

### 3) Windows
**Required toolchain**
- Visual Studio 2022 or newer with the “Desktop development with C++” workload.

**Install Qt**
1. Download the Qt Online Installer from https://www.qt.io/download.
2. Install Qt 6.x and the MSVC kit that matches your compiler.

**Configure & build (Developer Command Prompt)**
```powershell
cmake -S . -B build -G "Ninja"
cmake --build build
```

**Run**
```powershell
.\build\app\retroWAP.exe
```

## Troubleshooting
- **Qt not found**: Make sure `Qt6_DIR` (or `Qt5_DIR`) is set to the Qt installation’s CMake directory. Example: `C:\Qt\6.6.0\msvc2019_64\lib\cmake\Qt6`.
- **CMake can’t locate Qt**: Verify Qt is installed and that your environment PATH includes the Qt `bin` directory. Re-run CMake after updating your PATH.
- **Network errors at runtime**: Check firewall/proxy settings and verify the WML URL is reachable via HTTP(S).
