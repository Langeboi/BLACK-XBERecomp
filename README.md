# Black - XBE Recomp
An unofficial native PC port of the original Xbox version of Black, with extended graphics options, keyboard and mouse support, and other enhancements.

This is [Langeboi](https://github.com/Langeboi)'s version of [TGP482/BLACK-XBERecomp](https://github.com/TGP482/BLACK-XBERecomp). It adds modern aiming on a controller, builds from the Europe release and from a disc image, and [Couchbox](https://github.com/Langeboi/couchbox) support.

The port was created using the [Xbox XBE Recomp](https://github.com/TGP482/XboxXBE-Recomp) tool.

> [!NOTE]
> This project does not include any game assets. You must provide the files from your own legally acquired copy of the game to install or build.

## Installation
- Put your game files in the `assets` folder. This can be an ISO, or the extracted data files, of the USA or Europe release.
- Run `BLACK.exe`. The first start compiles the game's code for your PC, this only happens once.
- Recomp settings can be adjusted in the in-game options menu while the game is running, or through the Settings overlay, which is opened with F10 by default, or Back and Start together on a controller.
<img width="1920" height="1080" alt="{5852D359-24A0-48C8-9319-07C3A619E355}" src="https://github.com/user-attachments/assets/e0156eb8-c1b5-49d9-ab93-3abb46bf5f47" />


## Features
### Display
- **Monitor** - Picks the monitor the game shows on, for Fullscreen and Borderless (and where Windowed opens). Lists every connected monitor by its Windows number and desktop resolution.
- **Display Mode** - Switch between Fullscreen, Borderless and Windowed.
- **Resolution** - Lists every mode your monitor reports and defaults to your desktop resolution, replacing the original 640x480 resolution.
- **Render Resolution** - Renders the game at 20% to 200% of the output resolution, allowing supersampling or downscaling independent of the window size.
- **Field of View** - Sets the horizontal field of view during gameplay from 45 to 140 degrees, with 70 being the game's default.
- **Viewmodel Field of View** - Adjusts the first-person weapon and arms field of view.
- **Max Frame Rate** - Caps the frame rate to your monitor's refresh rate or a custom value, or removes the cap entirely, replacing the Xbox's 30 FPS limiter.
- **V-Sync** - Reduces screen tearing.
- **HDR Output** - Enables HDR10 output on displays with Windows HDR turned on, detected automatically. Highlights extend up to the display's peak brightness.
- **FPS Counter** - Displays the frame rate on screen.
- **FMV Scale** - Choose between Fill, which zooms the 4:3 FMVs to fill widescreen displays, and 4:3, which keeps them at their original aspect ratio.
- **Colour Blind Mode** - Adjusts the colours for Protanopia, Deuteranopia or Tritanopia.

### Graphics
- **Renderer** - Choose between DirectX 12, DirectX 11 and Vulkan, which can be switched while the game is running.
- **Anti Aliasing** - Enables 2x, 4x or 8x MSAA to smooth jagged edges while preserving a sharp image, TAA, or AMD FSR 3.
- **Subpixel Morphological Antialiasing (SMAA)** - Enables SMAA to smooth jagged edges across the whole frame with a softer image. SMAA also smooths alpha-tested edges such as fences and foliage, and can be combined with MSAA.
- **Anisotropic Filtering** - Forces the selected anisotropic filtering level on all textures.
- **Draw Distance** - Increases the level of detail and draw distances past the game's values: 2x, 4x, 8x, 12x or 16x.
- **Ambient Occlusion** - Adds screen space ambient occlusion, creating soft contact shadows where surfaces meet. Choose between SSAO and GTAO.
- **Reload Blur** - Toggles the blur effect while reloading.

### Textures
- **Texture Replacement** - Replaces the game's textures with the `.dds` or `.png` images in the `textures\replacement` folder beside the exe.
- **Texture Dumping** - Saves every texture the game uses into the `textures\dumps` folder beside the exe.
- **Dump Format** - Choose between PNG or DDS, which keeps the original compression and mipmaps.

### Input
- **Mouse and Keyboard** - Full keyboard and mouse support with raw input, adjustable horizontal and vertical sensitivity, inverted look and rebindable controls.
- **Controller** - Controller with SDL3 support and additional features.
- **Modern Aiming** - Plays like a current shooter on a controller, on by default: hold LT to aim, LB throws a grenade, and the right stick turns the view directly, with a round deadzone and an even curve. Clicking the right stick skips to the next music track, as LB did. Turn it off on the Controller page for the console's controls. The menus are not changed, and neither is a custom layout made in the game's own controller setup.
- **Gyro Aiming** - Adds gyro aiming for controllers with motion sensors, such as the DualSense, DualShock 4 and Switch Pro Controller, with adjustable sensitivity. Works together with the right stick.

### Gameplay
- **Sprint** - Adds a sprinting mechanic to the game, off by default.
- **Leaning** - Adds leaning left and right with the keyboard and mouse, off by default.
- **Aim Down Sights** - Raises the gun to the eye when aiming, off by default.
- **Silver Weapons** - Lets you turn off the silver weapons and unlimited ammo unlocked by finishing the game.

### General
- **Skip Intro** - Skips the intro logos.
- **Pause On Focus Loss** - Pauses the game and its sound while the window is in the background or minimized.
- **Checkpoint Saving** - Keeps your last checkpoint after closing the game, and lets you load it from the main menu or pause menu.
- **Voice Volume** - Adjusts the volume of dialogue and radio communications.

### Miscellaneous
- **Custom Menu Cursor** - Place a `cursor.png` (or `cursor.dds`) beside the exe to replace the Windows arrow in the game's menus.

## System Requirements
### Minimum
- **OS**
  - Windows 10 64-bit
- **CPU** with 2 cores and support for SSE4.2 and POPCNT
  - Intel Nehalem (Intel Core 1st Generation)
  - AMD Bulldozer (AMD FX series)
- **GPU** with support for Direct3D 11 or Direct3D 12
  - NVIDIA GeForce GT 630 (Kepler)
  - AMD Radeon HD 7750
  - Intel HD Graphics 510 (Skylake)
- **Memory**
  - 4 GB
- **Storage**
  - 3 GB for the game files, the compiled game code and saves

## Building
### 1. Clone the Repository
Clone this repository using [Git](https://git-scm.com/).
```
git clone https://github.com/Langeboi/BLACK-XBERecomp.git
```

### 2. Add the Required Game Files
Put the disc image (`.iso`) of your own original Xbox copy in the `assets` folder, or its extracted files: `default.xbe` with the rest beside it. Both the USA and the Europe release work.

`build.bat` extracts an image into `assets` (about as much space again) and turns the Europe `default.xbe` into the USA one the build is made from, keeping the original as `default.europe.xbe`. Git ignores `assets` and every file built from it: never commit or share them.


### 3. Install Dependencies
Install [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) and select the following **Workloads** and **Individual components**:
- Desktop development with C++
- C++ Clang tools for Windows
- C++ CMake tools for Windows

> [!TIP]
> `build.bat` offers to install the Clang and CMake components for you if they're missing.

### 4. Build the Project
- Run `build.bat`. The first build recompiles the entire game and can take 30 to 90 minutes on weaker systems.
- When it finishes, run `out\build\release\BLACK.exe`.

On a Ryzen 3000 or newer, `build-ryzen.bat` does the same with code tuned for it, and starts with 4K settings meant for an RTX 3080 (`profiles\rtx3080-4k.toml`) when there is no `black.toml` yet.

### Couchbox
The build puts `couchbox.json` and two pictures beside `BLACK.exe`, so Couchbox can list the game and keep its saves for each profile. Put the project folder in Couchbox's **PC ports folder**.

## Credits

- AMD FSR 3, built from the open source [AMD FSR SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK) under the MIT license. AMD, FSR and FidelityFX are trademarks of Advanced Micro Devices, Inc.
