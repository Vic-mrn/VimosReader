# Vimo's Reader (Nintendo Switch)

Lector homebrew de **EPUB, PDF, CBZ, CBR** (y también CB7, CBT, XPS y FB2) para Nintendo Switch con interfaz de alta visibilidad, temas personalizables (incluyendo **Frutiger Aero**, **Oscuro**, **Minimalista** y **Liquid Glass**), iconos vectoriales suavizados y soporte para portátil y dock.

## Novedades en v1.3.0

- **3 nuevos temas de interfaz:**
  - **Oscuro:** modo oscuro en tonos grafito/pizarra con texto claro, glifos de botón adaptados y bajo deslumbramiento.
  - **Minimalista:** estética moderna y limpia con superficies claras, bordes suaves y brillo sutil.
  - **Liquid Glass:** inspirado en el vidrio líquido de Apple, con paneles translúcidos luminosos sobre una malla iridiscente suave y mayor desenfoque esmerilado.
- **Menú superior y submenú rediseñados:**
  - Pestañas de la barra superior (`Todos`, `Recientes`, `Favoritos`, `Cómics`, `Libros`, `Ajustes`) ahora con **solo icono**, centradas horizontalmente y con **centrado vertical exacto** en todos los textos, botones, reloj y batería.
  - El título de la sección activa ahora se muestra en el **submenú** junto al icono, el contador de archivos, el orden y el selector de vista.
- **Corrección de rotación de páginas:**
  - Las páginas rotadas (`90° / 180° / 270°`) ahora se rotan en software directamente sobre el búfer RGBA y se renderizan con `SDL_RenderCopy` estándar (evitando fallos de recorte/distorsión de `SDL_RenderCopyEx` en Switch).
  - La caché invalida y re-renderiza automáticamente al cambiar rotación o modo de ajuste para mantener nitidez, y las zonas táctiles rotan junto con la página.
- **8 nuevos ajustes añadidos** (organizados en **5 categorías** con barra de desplazamiento en Ajustes: *Apariencia*, *Biblioteca*, *Lectura*, *EPUB*, *Info*):
  - **Fondo personalizado** desde microSD (`sdmc:/switch/VimosReader/wallpaper.jpg` / `.png` / `.jpeg` / `.webp`) con recorte automático 16:9 y desenfoque esmerilado.
  - **Fuente personalizada para EPUB** desde `sdmc:/switch/VimosReader/fonts/` (`.ttf` / `.otf`, integrada con MuPDF).
  - **Márgenes e interlineado EPUB por defecto** en la nueva sección *EPUB*.
  - **Mantener pantalla encendida** mientras lees (`appletSetAutoSleepDisabled`).
  - **Velocidad de desplazamiento vertical** (`400–1200 px/s`) y **separación entre páginas** (`0, 6, 12, 20, 32 px`).
  - **Invertir `L / R`** e **invertir controles verticales** (sin alterar el arrastre táctil directo).
  - **Filtro de luz cálida** (`0–70%`) independiente del atenuador nocturno (también accesible desde el cajón del lector).
  - **Recordar última pestaña** y **abrir último libro al iniciar**.

## Historial de versiones

- **[v1.3.0](../../releases/tag/v1.3.0):** temas Oscuro, Minimalista y Liquid Glass; pestañas solo icono con título en submenú; centrado vertical exacto; corrección de rotación; 8 nuevos ajustes (wallpaper, fuentes EPUB, luz cálida, velocidad/gap vertical, keep-awake, invertir controles, recordar pestaña y último libro).
- **[v1.1.0](../../releases/tag/v1.1.0):** modo de lectura vertical continuo, pestaña de Ajustes agrupada, 5 estilos de fondo, iconos vectoriales suavizados y glifos de botones de Switch.
- **[v1.0.0](../../releases/tag/v1.0.0):** lanzamiento inicial con estética Frutiger Aero, soporte EPUB/PDF/CBZ/CBR/CB7/CBT/XPS/FB2, biblioteca con caché de portadas y lector completo.

## Instalación en Nintendo Switch

1. Descarga `VimosReader.nro` desde **[Releases](../../releases)** y cópialo a:
   `sdmc:/switch/VimosReader/VimosReader.nro`
2. Coloca tus libros y cómics en:
   `sdmc:/Books/` (o `sdmc:/switch/VimosReader/books/`)
3. *(Opcional)* Personalización desde microSD:
   - **Fondo:** `sdmc:/switch/VimosReader/wallpaper.jpg` (o `.png`)
   - **Fuentes EPUB:** `sdmc:/switch/VimosReader/fonts/*.ttf` (o `.otf`)
4. Abre el Homebrew Menu (**recomendado:** mantén pulsado `R` al abrir un juego/título para tener RAM completa, especialmente para PDFs o CBRs pesados).

## Cómo compilar el `.nro`

### Opción 1: GitHub Actions (en la nube)
El flujo `.github/workflows/build.yml` compila automáticamente `VimosReader.nro` en cada push a `main` y lo deja listo para descargar en **Actions → Artifacts**.

### Opción 2: Docker (sin instalar devkitPro)
En Windows, ejecuta doble clic en `build-docker.bat` o desde PowerShell:
```powershell
.\build-docker.ps1
```

### Opción 3: devkitPro local (MSYS2 / WSL / Linux)
```bash
dkp-pacman -Syu switch-dev switch-pkg-config switch-sdl2 switch-sdl2_image switch-sdl2_ttf switch-libarchive switch-mupdf
python3 scripts/make_icon.py
make -j$(nproc)
```
