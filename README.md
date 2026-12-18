# Vimo's Reader (Nintendo Switch)

Lector homebrew de **EPUB, PDF, CBZ, CBR** (y también CB7, CBT, XPS y FB2) para Nintendo Switch con interfaz **Frutiger Aero** de alta visibilidad: cristal esmerilado, reflejos especulares, burbujas flotantes, iconos vectoriales suavizados y alto contraste para portátil y dock.

## Novedades en v1.1.0

- **Lectura en vertical:**
  - Nuevo modo **Vertical** de desplazamiento continuo entre páginas (ideal para webtoons, PDFs y lectura fluida con cruceta, sticks, `L`/`R`, arrastre o toques arriba/abajo).
  - Compatible con rotación `0° / 90° / 180° / 270°` y configurable como **vista inicial** y **orientación inicial** (`Horizontal`, `Vertical 90°`, `Vertical 270°`) en Ajustes.
  - Botón rápido en la barra inferior del lector para alternar `Simple / Doble / Vertical` e indicador visual en la cabecera.
- **Nueva pestaña de Ajustes agrupada:**
  - Integrada directamente en la barra superior (accesible con `L`/`R`, toque o `X`) con 4 secciones navegables con `ZL`/`ZR`:
    - **Apariencia:** Tema Aero (con muestra de color en vivo), **5 estilos de fondo** (`Clásico`, `Aurora`, `Olas`, `Minimal` y `Noche`) y control de burbujas.
    - **Biblioteca:** Vista (`Cuadrícula` / `Lista`), orden, **escanear librería** y **limpiar caché de portadas**.
    - **Lectura:** Vista inicial, orientación inicial, tema de lectura, ajuste de página, tamaño de letra EPUB, atenuador nocturno, modo Manga, zonas táctiles y barra mini.
    - **Info:** Guía visual compacta de controles, versión y carpetas escaneadas.
- **Interfaz más limpia con iconos:**
  - Iconos vectoriales suavizados en pestañas, barra de herramientas, ajustes y controles del lector.
  - Glifos de botones de Switch en el pie de pantalla y paneles en lugar de frases largas.
  - Barra secundaria simplificada (contador, aviso compacto de Modo Álbum, orden y alternador de vista con icono) y etiquetas más concisas en tarjetas, estado vacío y cajón de lectura.

## Características (v1.1.0)

- **Formatos compatibles:**
  - `EPUB`, `PDF`, `XPS`, `FB2` (motor **MuPDF**).
  - `CBZ`, `CBR` (RAR / RAR5), `CB7`, `CBT` (**libarchive** + **SDL2_image** con ordenamiento natural de páginas).
- **Estética Frutiger Aero personalizable:**
  - **3 temas integrados:** **Aqua Cielo**, **Aurora Vista** y **Esmeralda**.
  - **5 estilos de fondo:** **Clásico**, **Aurora**, **Olas**, **Minimal** y **Noche**.
- **Biblioteca completa:**
  - Escaneo recursivo en `sdmc:/Books`, `sdmc:/switch/VimosReader/books`, `sdmc:/ebooks`, `sdmc:/comics` y `sdmc:/manga`.
  - Miniaturas de portada cacheadas automáticamente en `sdmc:/switch/VimosReader/covers/` (con opción para limpiar caché desde Ajustes).
  - Pestañas: **Todos**, **Recientes**, **Favoritos**, **Cómics**, **Libros** y **Ajustes**.
  - Vista en **cuadrícula** o **lista**, ordenamiento (Título A-Z, Z-A, Recientes, Formato) y barra de progreso en cada libro.
- **Lector universal:**
  - Modos **Simple**, **Doble** y **Vertical** (desplazamiento continuo).
  - **Modo Manga** (lectura derecha → izquierda).
  - **Rotación** `0° / 90° / 180° / 270°` (*tate* / vertical).
  - **Zoom y paneo** (`ZL`/`ZR`, pellizco táctil, stick derecho o arrastre).
  - **Ajuste:** página, ancho, alto o tamaño real.
  - **Temas de lectura:** Claro, Sepia, Noche, OLED y Contraste.
  - **Reflow EPUB:** tamaño de letra, márgenes e interlineado.
  - **Atenuador nocturno** ajustable (0%–75%).
  - **Índice de capítulos (TOC)**, **marcadores**, barra deslizante de progreso, reloj y batería, y guardado automático por libro en `sdmc:/switch/VimosReader/state.json`.
  - Usa la fuente del sistema de la Switch (`plGetSharedFontByType`) para mostrar acentos y UTF-8 nítidamente sin fuentes externas pesadas.

## Instalación en Nintendo Switch

1. Descarga `VimosReader.nro` desde **Releases** (o **Actions → Artifacts**) y cópialo a:
   `sdmc:/switch/VimosReader/VimosReader.nro`
2. Coloca tus libros y cómics en:
   `sdmc:/Books/` (o `sdmc:/switch/VimosReader/books/`)
3. Abre el Homebrew Menu (**recomendado:** mantén pulsado `R` al abrir un juego/título para tener RAM completa, especialmente para PDFs o CBRs pesados).

## Cómo compilar el `.nro`

### Opción 1: GitHub Actions (en la nube)
El flujo `.github/workflows/build.yml` compila automáticamente `VimosReader.nro` en cada push a `main` y lo deja listo para descargar en **Actions → Artifacts**.

### Opción 2: Docker (sin instalar devkitPro)
En Windows, ejecuta doble clic o desde terminal:
```bat
build-docker.bat
```
O en PowerShell:
```powershell
.\build-docker.ps1
```
El archivo `VimosReader.nro` aparecerá en la raíz del proyecto.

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
