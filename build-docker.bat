@echo off
setlocal
echo === Construyendo imagen Docker para Vimo's Reader ===
docker build -t vimos-reader-builder .
if errorlevel 1 (
    echo Error al construir la imagen Docker.
    exit /b 1
)

echo === Compilando VimosReader.nro ===
docker run --rm -v "%cd%:/src" vimos-reader-builder
if errorlevel 1 (
    echo Error durante la compilacion.
    exit /b 1
)

echo === Listo! Revisa VimosReader.nro en esta carpeta ===
endlocal
