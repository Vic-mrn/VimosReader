<div align="center">

# 📖 Vimo's Reader

### Homebrew EPUB, PDF, CBZ & CBR reader for Nintendo Switch

*Modern, high-visibility interface with **Frutiger Aero**, **Dark**, **Minimal**, and **Liquid Glass** themes, continuous vertical reading, crisp vector icons, and full handheld & dock support.*

<p>
  <a href="../../releases/tag/v1.3.1">
    <img src="https://img.shields.io/badge/version-v1.3.1-0099FF?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Version v1.3.1" />
  </a>
  <img src="https://img.shields.io/badge/platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch" />
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/SDL2-MuPDF%20%7C%20libarchive-10B981?style=for-the-badge" alt="SDL2 MuPDF libarchive" />
</p>

<p>
  <b>🌐 English</b> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a>
</p>

<p>
  <a href="#-screenshots">Screenshots</a> •
  <a href="#-features">Features</a> •
  <a href="#-themes--customization">Themes</a> •
  <a href="#-whats-new-in-v131">What's New</a> •
  <a href="#-installation">Installation</a> •
  <a href="#-controls">Controls</a> •
  <a href="#-building">Building</a>
</p>

<br />

<img src="Screenshots/2026121723554900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Vimo's Reader — Library in Dark theme" width="92%" />

<sub><b>Vimo's Reader</b> — <i>Dark</i> theme with centered icon-only tabs, sub-toolbar title & count, and cached book covers.</sub>

</div>

---

## 📸 Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723554900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Dark theme" />
      <br />
      <sub><b>Library · Dark Theme</b><br />Centered icon-only tabs and clean header bar</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723291600-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Aqua Sky theme" />
      <br />
      <sub><b>Library · Aqua Sky Theme (Frutiger Aero)</b><br />Grid view with format badges and reading progress</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723291000-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Favorites" />
      <br />
      <sub><b>Favorites</b><br />Quick access to your starred books</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723302700-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Rotated 90 degrees reader" />
      <br />
      <sub><b>Vertical Reader (90°)</b><br />Full-screen <i>tate</i> mode with corner mini status pill</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723303100-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Reader HUD" />
      <br />
      <sub><b>Reader Controls HUD</b><br />Index, bookmarks, layout, rotation, settings, and scrubber</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723303900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Bookmarks drawer" />
      <br />
      <sub><b>Bookmarks</b><br />Save and jump to any page with one button</sub>
    </td>
  </tr>
</table>

---

## ✨ Features

| Category | Details |
| :--- | :--- |
| **🌐 Languages** | **English** *(default)*, **Español**, and **Português** — switchable live in *Settings → Appearance*. |
| **📚 Formats** | **Books:** `EPUB`, `PDF`, `XPS`, `FB2` *(MuPDF)*<br />**Comics & manga:** `CBZ`, `CBR` *(RAR/RAR5)*, `CB7`, `CBT` *(libarchive + SDL2_image with natural sorting)* |
| **🗂️ Library** | Recursive scan in `sdmc:/Books`, `/switch/VimosReader/books`, `/ebooks`, `/comics`, and `/manga`.<br />Icon-only tabs (**All**, **Recent**, **Favorites**, **Comics**, **Books**, **Settings**). **Grid** or **list** view, sorting, cover cache, and cache clearing. |
| **📱 Universal Reader** | **Single**, **Double**, and **Vertical** *(continuous scroll)* modes.<br />**Manga mode** *(right → left)*, **0° / 90° / 180° / 270°** rotation *(software RGBA rotation for crisp rendering)*, zoom & pan, fit modes *(page, width, height, original)*, and rotation-aware touch zones. |
| **🌙 Visual Comfort** | 5 reading themes *(Light, Sepia, Dark, OLED, Contrast)*, **night dimmer** *(0–75%)*, **warm light filter** *(0–70%)*, and **keep screen awake**. |
| **🔤 EPUB Reflow** | Font size, margins, line height, and **custom `.ttf` / `.otf` fonts** from microSD. |
| **🔖 Navigation** | Table of contents *(TOC)*, bookmarks, page scrubber, clock, battery indicator, and auto-save to `state.json`. |

---

## 🎨 Themes & Customization

### 6 built-in UI themes
- **Aqua Sky** — Classic Frutiger Aero in sky blue, cyan, and emerald glow.
- **Aurora Vista** — Deep sapphire with turquoise aurora ribbons.
- **Emerald** — Fresh jade and green glossy glass.
- **Dark** — Clean flat/solid graphite dark mode with **no glossy reflections** and **customizable accent color**.
- **Minimal** — Clean flat/solid light mode with **no glossy reflections** and **customizable accent color**.
- **Liquid Glass** — Inspired by Apple's Liquid Glass with translucent panels over a soft iridescent mesh and stronger frosted blur.

### 9 customizable accent colors *(Dark & Minimal themes)*
`Blue` · `Cyan` · `Purple` · `Pink` · `Red` · `Orange` · `Green` · `Teal` · `Amber`

### 6 background styles
`Classic` · `Aurora` · `Waves` · `Minimal` · `Night` · **`Custom`** *(load your own `wallpaper.jpg` / `.png` / `.jpeg` / `.webp` with automatic 16:9 crop and frosted blur)*.

---

## 🚀 What's New in v1.3.1

- **Multi-language UI (English default):** full support for **English** *(default)*, **Español**, and **Português** in the app and READMEs, switchable instantly in *Settings → Appearance → Language*.
- **Flat solid Dark & Minimal themes:** removed glossy Aero reflections, frosted panel blur, and white inner-rim highlights on **Dark** and **Minimal** themes for a crisp, solid modern finish (with a solid background in *Classic* style).
- **Custom accent colors:** pick from **9 accent colors** (*Blue, Cyan, Purple, Pink, Red, Orange, Green, Teal, Amber*) for **Dark** and **Minimal** themes with a live color swatch preview in Settings.
- **Reader scrubber polish:** slightly widened right-side margin so 4-digit page counts (e.g. `1013 · 2%`) never clip at the edge of the screen.

<details>
<summary><b>📜 Previous releases</b></summary>

- **[v1.3.0](../../releases/tag/v1.3.0):** Dark, Minimal, and Liquid Glass themes; centered icon-only top tabs with active title in sub-toolbar; exact vertical text centering; software RGBA rotation fix; 8 new settings *(custom wallpaper, custom EPUB fonts, warm light filter, vertical speed & page gap, keep screen awake, invert L/R & vertical controls, remember last tab & auto-open last book)*.
- **[v1.1.0](../../releases/tag/v1.1.0):** continuous vertical scroll mode, grouped Settings tab, 5 background styles, anti-aliased vector icons, and Switch button glyphs.
- **[v1.0.0](../../releases/tag/v1.0.0):** initial release with Frutiger Aero UI, EPUB/PDF/CBZ/CBR/CB7/CBT/XPS/FB2 support, cover cache, and full reader.

</details>

---

## 📥 Installation

1. Download `VimosReader.nro` from **[Releases](../../releases)**.
2. Place the files on your microSD card:

```text
sdmc:/
├── Books/                         # Your EPUB, PDF, CBZ, CBR files
└── switch/
    └── VimosReader/
        ├── VimosReader.nro        # Main application
        ├── wallpaper.jpg          # (Optional) Custom wallpaper (.jpg/.png/.webp)
        └── fonts/                 # (Optional) Custom EPUB fonts (.ttf/.otf)
            └── MyFont.ttf
```

> [!TIP]
> Hold <kbd>R</kbd> while launching a game/title to open the **Homebrew Menu with full RAM** (recommended for large PDF and CBR files).

---

## 🎮 Controls

<table>
  <tr>
    <th align="left">Library</th>
    <th align="left">Reader</th>
  </tr>
  <tr>
    <td valign="top">
      <kbd>D-Pad</kbd> / <kbd>Left Stick</kbd> Navigate<br />
      <kbd>A</kbd> Open book<br />
      <kbd>Y</kbd> Toggle favorite<br />
      <kbd>L</kbd> / <kbd>R</kbd> Switch tabs<br />
      <kbd>ZL</kbd> Grid / List <i>(Category in Settings)</i><br />
      <kbd>ZR</kbd> Sort <i>(Category in Settings)</i><br />
      <kbd>X</kbd> Open / close Settings<br />
      <kbd>−</kbd> Quick switch theme<br />
      <kbd>+</kbd> Exit
    </td>
    <td valign="top">
      <kbd>◀</kbd> / <kbd>▶</kbd> or swipe — Turn page<br />
      <kbd>▲</kbd> / <kbd>▼</kbd> — Scroll <i>(vertical mode)</i><br />
      <kbd>L</kbd> / <kbd>R</kbd> — Page <i>(Index / Bookmarks with HUD)</i><br />
      <kbd>A</kbd> / <kbd>X</kbd> or tap center — Toggle HUD<br />
      <kbd>Y</kbd> — Quick reading settings<br />
      <kbd>ZL</kbd> / <kbd>ZR</kbd> or pinch — Zoom<br />
      <kbd>Right Stick</kbd> — Pan / scroll page<br />
      <kbd>L3</kbd> Rotate 90° · <kbd>R3</kbd> Reset zoom<br />
      <kbd>−</kbd> Quick bookmark · <kbd>B</kbd> Back
    </td>
  </tr>
</table>

---

## 🛠️ Building

### GitHub Actions *(automatic)*
[`.github/workflows/build.yml`](.github/workflows/build.yml) automatically builds `VimosReader.nro` on every push to `main` using `devkitpro/devkita64:latest` and uploads the binary under **Actions → Artifacts**.

### Docker *(no devkitPro install)*
```powershell
.\build-docker.ps1
```
*(Or double-click `build-docker.bat` on Windows.)*

### Local devkitPro *(MSYS2 / WSL / Linux)*
```bash
dkp-pacman -Syu switch-dev switch-pkg-config switch-sdl2 switch-sdl2_image switch-sdl2_ttf switch-libarchive switch-mupdf
python3 scripts/make_icon.py
make -j$(nproc)
```

---

<div align="center">

<sub>Built with <b>libnx</b>, <b>SDL2</b>, <b>MuPDF</b>, and <b>libarchive</b> for Nintendo Switch · <a href="../../releases">Download latest release</a></sub>

</div>
