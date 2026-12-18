# Vimo's Reader (Nintendo Switch)

Lector homebrew de **EPUB, PDF, CBZ, CBR** (y también CB7, CBT, XPS y FB2) para Nintendo Switch con interfaz **Frutiger Aero** de alta visibilidad: cristal esmerilado, reflejos especulares, burbujas flotantes, foco luminoso aqua y alto contraste para portátil y dock.

## Características (v1.0.0)

- **Formatos compatibles:**
  - `EPUB`, `PDF`, `XPS`, `FB2` (motor **MuPDF**).
  - `CBZ`, `CBR` (RAR / RAR5), `CB7`, `CBT` (**libarchive** + **SDL2_image** con ordenamiento natural de páginas).
- **Estética Frutiger Aero con 3 temas integrados:**
  - **Aqua Cielo** (azul cielo, cian, destello esmeralda y vidrio luminoso).
  - **Aurora Vista** (zafiro profundo, turquesa aurora y cristal brillante).
  - **Esmeralda** (jade, verde fresco y brillo turquesa).
- **Biblioteca completa:**
  - Escaneo recursivo en `sdmc:/Books`, `sdmc:/switch/VimosReader/books`, `sdmc:/ebooks`, `sdmc:/comics` y `sdmc:/manga`.
  - Miniaturas de portada generadas y cacheadas automáticamente en `sdmc:/switch/VimosReader/covers/`.
  - Pestañas: **Todos**, **Recientes**, **Favoritos**, **Cómics**, **Libros**.
  - Vista en **cuadrícula** o **lista**, ordenamiento (Título A-Z, Z-A, Recientes, Formato) y barra de progreso en cada libro.
- **Lector universal:**
  - **Página simple** y **doble página**.
  - **Modo Manga** (lectura derecha → izquierda).
  - **Rotación** `0° / 90° / 180° / 270°` (ideal para leer en vertical/*tate*).
  - **Zoom y paneo** (`ZL`/`ZR`, pellizco táctil, stick derecho o arrastre).
  - **Ajuste:** página completa, ancho, alto o tamaño real.
  - **Temas de lectura:** Claro, Sepia, Noche, OLED Negro y Alto contraste.
  - **Reflow EPUB:** tamaño de letra, márgenes e interlineado.
  - **Atenuador nocturno** ajustable (0%–75%).
  - **Índice de capítulos (TOC)**, **marcadores**, barra deslizante de progreso, reloj y batería, y guardado automático por libro en `sdmc:/switch/VimosReader/state.json`.
  - Usa la fuente del sistema de la Switch (`plGetSharedFontByType`) para mostrar acentos y UTF-8 nítidamente sin fuentes externas pesadas.

## Instalación en Nintendo Switch

1. Copia `VimosReader.nro` a:
   `sdmc:/switch/VimosReader/VimosReader.nro`
2. Coloca tus libros y cómics en:
   `sdmc:/Books/` (o `sdmc:/switch/VimosReader/books/`)
3. Abre el Homebrew Menu (**recomendado:** mantén pulsado `R` al abrir un juego/título para tener RAM completa, especialmente para PDFs o CBRs pesados).

## Cómo compilar el `.nro`

### Opción 1: Docker (más rápida y sin instalar devkitPro)
En Windows, ejecuta doble clic o desde terminal:
```bat
build-docker.bat
```
O en PowerShell:
```powershell
.\build-docker.ps1
```
El archivo `VimosReader.nro` aparecerá en la raíz del proyecto.

### Opción 2: GitHub Actions (en la nube)
Sube esta carpeta a un repositorio de GitHub. El flujo `.github/workflows/build.yml` compila automáticamente `VimosReader.nro` y lo deja listo para descargar en **Actions → Artifacts**.

### Opción 3: devkitPro local (MSYS2 / WSL / Linux)
Instala las librerías necesarias:
```bash
dkp-pacman -Syu switch-dev switch-pkg-config switch-sdl2 switch-sdl2_image switch-sdl2_ttf switch-libarchive switch-mupdf
```
Y compila:
```bash
python3 scripts/make_icon.py
make -j$(nproc)
```
