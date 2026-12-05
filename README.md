# Cobolt Edge Frontend

A Qt 6 Widgets starter application for a future Xbox 360 game library and launcher. Xenia Edge remains a separate application and is not modified or started by this scaffold.

## Current scope

This repository currently provides the desktop application shell, CMake project, and a small reusable dark-theme token set. It does not discover games, launch Xenia Edge, or implement a library workflow. `.iso` and `.xex` are the intended initial game-image formats; neither is supported by this starter yet. `.xiso` is out of scope.

The `assets` directories are placeholders for future app-owned branding, fonts, and icons. Do not add copyrighted game artwork or game files.

## Windows prerequisites

- Windows 10 or 11, 64-bit.
- Visual Studio 2026 with **Desktop development with C++**, the **MSVC v143 (VS 2022) x64/x86 build tools** component, and a Windows 10/11 SDK. Add v143 from Visual Studio Installer's **Modify → Individual components** if it is not already installed.
- CMake 4.2 or newer (required for the Visual Studio 2026 CMake generator).
- Qt 6.12 or newer for the **MSVC 2022 64-bit** kit, including Qt Widgets. Install Qt using the Qt Online Installer. The Qt 6.12 installer may list this kit even when it does not offer an MSVC 2026 kit.

## Configure, build, and run

Open a **Developer PowerShell for VS 2026** in the repository root. Update `$qtRoot` to the exact Qt MSVC 2022 kit folder and version installed on your machine:

```powershell
$qtRoot = "C:\Qt\6.12.x\msvc2022_64"
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -T v143 -DCMAKE_PREFIX_PATH="$qtRoot"
cmake --build build --config Release
& "$qtRoot\bin\windeployqt.exe" ".\build\Release\cobolt-edge.exe"
& ".\build\Release\cobolt-edge.exe"
```

`windeployqt` copies the Qt runtime dependencies beside the executable so the app can run without adding the Qt `bin` directory to `PATH`. If Visual Studio's CMake integration is not installed, install CMake separately and ensure it is available on `PATH`.
