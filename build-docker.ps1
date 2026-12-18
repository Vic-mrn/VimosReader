$ErrorActionPreference = "Stop"

Write-Host "=== Construyendo imagen Docker para Vimo's Reader ===" -ForegroundColor Cyan
docker build -t vimos-reader-builder .

Write-Host "=== Compilando VimosReader.nro ===" -ForegroundColor Cyan
docker run --rm -v "${PWD}:/src" vimos-reader-builder

Write-Host "=== Listo! Archivo generado: VimosReader.nro ===" -ForegroundColor Green
