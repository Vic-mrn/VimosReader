<div align="center">

# 📖 Vimo's Reader

### Lector homebrew de EPUB, PDF, CBZ y CBR para Nintendo Switch

*Interfaz moderna y de alta visibilidad con temas **Frutiger Aero**, **Oscuro**, **Minimalista** y **Liquid Glass**, lectura vertical continua, iconos vectoriales y soporte para portátil y dock.*

<p>
  <a href="../../releases/tag/v1.3.0">
    <img src="https://img.shields.io/badge/version-v1.3.0-0099FF?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Version v1.3.0" />
  </a>
  <img src="https://img.shields.io/badge/platform-Nintendo%20Switch-E60012?style=for-the-badge&logo=nintendoswitch&logoColor=white" alt="Nintendo Switch" />
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/SDL2-MuPDF%20%7C%20libarchive-10B981?style=for-the-badge" alt="SDL2 MuPDF libarchive" />
</p>

<p>
  <a href="#-capturas">Capturas</a> •
  <a href="#-características">Características</a> •
  <a href="#-temas-y-personalización">Temas</a> •
  <a href="#-novedades-v130">Novedades</a> •
  <a href="#-instalación">Instalación</a> •
  <a href="#-controles">Controles</a> •
  <a href="#-compilar">Compilar</a>
</p>

<br />

<img src="Screenshots/2026121723554900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Vimo's Reader v1.3.0 — Biblioteca en tema Oscuro" width="92%" />

<sub><b>Vimo's Reader v1.3.0</b> — Tema <i>Oscuro</i> con pestañas solo icono, submenú con título y contador, y portadas cacheadas.</sub>

</div>

---

## 📸 Capturas

<table>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723554900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Tema Oscuro v1.3.0" />
      <br />
      <sub><b>Biblioteca · Tema Oscuro (v1.3.0)</b><br />Pestañas solo icono centradas y barra superior limpia</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723291600-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Tema Aqua Cielo" />
      <br />
      <sub><b>Biblioteca · Tema Aqua Cielo (Frutiger Aero)</b><br />Vista en cuadrícula con insignias de formato y progreso</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723291000-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Sección Favoritos" />
      <br />
      <sub><b>Favoritos</b><br />Acceso rápido a tus títulos destacados con estrella</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723302700-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Lector rotado 90 grados" />
      <br />
      <sub><b>Lector en vertical (90°)</b><br />Modo <i>tate</i> a pantalla completa con barra mini en esquina</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723303100-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Lector con HUD de controles" />
      <br />
      <sub><b>Barra de controles del lector</b><br />Índice, marcadores, vista, rotación, ajustes y deslizador</sub>
    </td>
    <td align="center" width="50%">
      <img src="Screenshots/2026121723303900-EE327B3F1EA16B12FE45F55BCABC4BD6.jpg" alt="Panel de Marcadores" />
      <br />
      <sub><b>Marcadores</b><br />Guarda y salta a cualquier página con un botón</sub>
    </td>
  </tr>
</table>

---

## ✨ Características

| Categoría | Detalles |
| :--- | :--- |
| **📚 Formatos** | **Libros:** `EPUB`, `PDF`, `XPS`, `FB2` *(MuPDF)*<br />**Cómics y manga:** `CBZ`, `CBR` *(RAR/RAR5)*, `CB7`, `CBT` *(libarchive + SDL2_image con orden natural)* |
| **🗂️ Biblioteca** | Escaneo recursivo en `sdmc:/Books`, `/switch/VimosReader/books`, `/ebooks`, `/comics` y `/manga`.<br />Pestañas **Todos**, **Recientes**, **Favoritos**, **Cómics**, **Libros** y **Ajustes**. Vista en **cuadrícula** o **lista**, ordenamiento, caché de portadas y limpieza de caché. |
| **📱 Lector universal** | Modos **Simple**, **Doble** y **Vertical** *(desplazamiento continuo)*.<br />**Modo Manga** *(derecha → izquierda)*, rotación **0° / 90° / 180° / 270°**, zoom y paneo *(botones, stick y pellizco táctil)*, ajuste *(página, ancho, alto, real)* y zonas táctiles rotables. |
| **🌙 Confort visual** | 5 temas de lectura *(Claro, Sepia, Noche, OLED, Contraste)*, **atenuador nocturno** *(0–75%)*, **filtro de luz cálida** *(0–70%)* y opción para **mantener pantalla encendida**. |
| **🔤 Reflow EPUB** | Tamaño de letra, márgenes, interlineado y **fuentes personalizadas** `.ttf` / `.otf` desde la microSD. |
| **🔖 Navegación** | Índice de capítulos *(TOC)*, marcadores, barra deslizante de progreso, reloj, batería y guardado automático en `state.json`. |

---

## 🎨 Temas y personalización

### 6 temas de interfaz integrados
- **Aqua Cielo** — Frutiger Aero clásico en azul cielo, cian y brillo esmeralda.
- **Aurora Vista** — Zafiro profundo con reflejos turquesa aurora.
- **Esmeralda** — Jade y verde fresco con cristal luminoso.
- **Oscuro** — Grafito y pizarra de bajo deslumbramiento con texto claro y glifos adaptados.
- **Minimalista** — Diseño moderno y limpio con superficies claras, bordes suaves y brillo sutil.
- **Liquid Glass** — Inspirado en el vidrio líquido de Apple, con paneles muy translúcidos sobre una malla iridiscente suave y mayor desenfoque esmerilado.

### 6 estilos de fondo
`Clásico` · `Aurora` · `Olas` · `Minimal` · `Noche` · **`Personalizado`** *(carga tu propia imagen `wallpaper.jpg` / `.png` / `.jpeg` / `.webp` con recorte automático 16:9 y desenfoque esmerilado)*.

---

## 🚀 Novedades (v1.3.0)

- **3 nuevos temas:** **Oscuro**, **Minimalista** y **Liquid Glass**.
- **Menú superior y submenú rediseñados:** pestañas solo icono centradas horizontalmente, **centrado vertical exacto** en todos los textos/botones/reloj/batería, y título de la sección movido al submenú junto al contador de archivos.
- **Corrección de rotación:** rotación RGBA exacta en software (`90° / 180° / 270°`) + `SDL_RenderCopy` estándar para evitar recortes o distorsiones en la Switch, con invalidación de caché al rotar/cambiar ajuste y zonas táctiles rotadas.
- **8 nuevos ajustes** organizados en **5 categorías** con barra de desplazamiento (*Apariencia*, *Biblioteca*, *Lectura*, *EPUB*, *Info*):
  - Fondo personalizado desde microSD (`wallpaper.jpg` / `.png`).
  - Fuente personalizada para EPUB desde `fonts/` (`.ttf` / `.otf`).
  - Márgenes e interlineado EPUB por defecto.
  - Mantener pantalla encendida durante la lectura (`appletSetAutoSleepDisabled`).
  - Velocidad de desplazamiento vertical (`400–1200 px/s`) y separación entre páginas (`0–32 px`).
  - Invertir `L / R` e invertir controles verticales *(el arrastre táctil sigue siempre el dedo)*.
  - Filtro de luz cálida (`0–70%`) independiente del atenuador nocturno.
  - Recordar última pestaña y abrir último libro al iniciar.

<details>
<summary><b>📜 Ver historial de versiones anteriores</b></summary>

- **[v1.1.0](../../releases/tag/v1.1.0):** modo de lectura vertical continuo, pestaña de Ajustes agrupada (Apariencia, Biblioteca, Lectura, Info), 5 estilos de fondo, iconos vectoriales suavizados y glifos de botones de Switch.
- **[v1.0.0](../../releases/tag/v1.0.0):** lanzamiento inicial con estética Frutiger Aero, soporte EPUB/PDF/CBZ/CBR/CB7/CBT/XPS/FB2, biblioteca con caché de portadas y lector completo.

</details>

---

## 📥 Instalación

1. Descarga `VimosReader.nro` desde **[Releases](../../releases)**.
2. Organiza los archivos en tu tarjeta microSD así:

```text
sdmc:/
├── Books/                         # Tus EPUB, PDF, CBZ, CBR, etc.
└── switch/
    └── VimosReader/
        ├── VimosReader.nro        # Aplicación principal
        ├── wallpaper.jpg          # (Opcional) Fondo personalizado (.jpg/.png/.webp)
        └── fonts/                 # (Opcional) Fuentes EPUB (.ttf/.otf)
            └── MiFuente.ttf
```

> [!TIP]
> Mantén pulsado <kbd>R</kbd> al abrir un juego/título para entrar al **Homebrew Menu con RAM completa** (recomendado para PDFs y CBRs pesados).

---

## 🎮 Controles

<table>
  <tr>
    <th align="left">Biblioteca</th>
    <th align="left">Lector</th>
  </tr>
  <tr>
    <td valign="top">
      <kbd>D-Pad</kbd> / <kbd>Stick izq.</kbd> Navegar<br />
      <kbd>A</kbd> Abrir libro<br />
      <kbd>Y</kbd> Marcar favorito<br />
      <kbd>L</kbd> / <kbd>R</kbd> Cambiar pestaña<br />
      <kbd>ZL</kbd> Cuadrícula / Lista <i>(Sección en Ajustes)</i><br />
      <kbd>ZR</kbd> Ordenar <i>(Sección en Ajustes)</i><br />
      <kbd>X</kbd> Abrir / cerrar Ajustes<br />
      <kbd>−</kbd> Cambiar tema rápido<br />
      <kbd>+</kbd> Salir
    </td>
    <td valign="top">
      <kbd>◀</kbd> / <kbd>▶</kbd> o deslizar — Pasar página<br />
      <kbd>▲</kbd> / <kbd>▼</kbd> — Desplazar <i>(modo vertical)</i><br />
      <kbd>L</kbd> / <kbd>R</kbd> — Página <i>(Índice / Marcadores con HUD)</i><br />
      <kbd>A</kbd> / <kbd>X</kbd> o tocar centro — Mostrar / ocultar barra<br />
      <kbd>Y</kbd> — Ajustes rápidos de lectura<br />
      <kbd>ZL</kbd> / <kbd>ZR</kbd> o pellizcar — Zoom<br />
      <kbd>Stick der.</kbd> — Mover / desplazar página<br />
      <kbd>L3</kbd> Rotar 90° · <kbd>R3</kbd> Restablecer zoom<br />
      <kbd>−</kbd> Marcador rápido · <kbd>B</kbd> Volver
    </td>
  </tr>
</table>

---

## 🛠️ Compilar

### GitHub Actions *(automático)*
El flujo [`.github/workflows/build.yml`](.github/workflows/build.yml) compila `VimosReader.nro` en cada push a `main` usando la imagen oficial `devkitpro/devkita64:latest` y sube el binario en **Actions → Artifacts**.

### Docker *(sin instalar devkitPro)*
```powershell
.\build-docker.ps1
```
*(O doble clic en `build-docker.bat` en Windows.)*

### devkitPro local *(MSYS2 / WSL / Linux)*
```bash
dkp-pacman -Syu switch-dev switch-pkg-config switch-sdl2 switch-sdl2_image switch-sdl2_ttf switch-libarchive switch-mupdf
python3 scripts/make_icon.py
make -j$(nproc)
```

---

<div align="center">

<sub>Hecho con <b>libnx</b>, <b>SDL2</b>, <b>MuPDF</b> y <b>libarchive</b> para Nintendo Switch · <a href="../../releases">Descargar última versión</a></sub>

</div>
