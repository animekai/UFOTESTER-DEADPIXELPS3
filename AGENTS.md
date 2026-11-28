# Reglas y Contexto: Test & Fixers PS3 (heredado de OpenLara-PS3 y PCFX4PS3)

## 1. Entorno y Rutas (WSL + Disco F:)
- **Proyecto:** `/mnt/f/Test-Fixers-PS3` (NO trabajar dentro de `OpenLara-PS3` ni `PCFX4PS3`).
- **Toolchain PS3:** `/usr/local/ps3dev` (instalado desde `/mnt/f/ps3toolchain`; PSL1GHT en `/usr/local/ps3dev`).
- **Variables de entorno antes de compilar:**
  ```bash
  export PS3DEV=/usr/local/ps3dev
  export PSL1GHT=/usr/local/ps3dev
  export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin:$PS3DEV/spu/bin
  ```
- **Salida de video:** RSX/GCM nativo, doble buffer, `1280x720` XRGB, `GCM_FLIP_VSYNC`.
- **Sin datos externos:** todo el homebrew cabe en el PKG base; no hay carpeta de datos en `/dev_hdd0/`.

## 2. Reglas de Compilación, Versionado y Respaldo
- **Versión base actual:** `v0.1` (PROHIBIDO subir a `v0.2`/`v0.3` sin autorización explícita).
- **Nomenclatura obligatoria de cada PKG generado:**
  - Formato: `Test-Fixers_PS3_v0.1_MMDD-HHMM.pkg` (fecha/hora exacta de compilación).
  - Título interno (`TITLE` en `PARAM.SFO`): `UFO TESTER & DEAD PIXEL PS3 v0.1 (MMDD-HHMM)`.
- **Respaldo automático:** guardar cada `.pkg` compilado en `backups/` local para rollback.

## 3. Reglas de Código y Diagnóstico (C++ / PS3)
- **Logs obligatorios:** todo PKG debe escribir en `/dev_hdd0/test_fixers_ps3.log`:
  - Timestamps exactos en cada línea.
  - Nombre exacto del PKG ejecutándose al inicio del log (para descartar logs viejos).
  - Pulso **heartbeat cada 500 ms** con fase, página y FPS objetivo/medido.
- **Arquitectura PS3:** Cell PPU es **Big-Endian**; cualquier lectura binaria futura debe hacer byte-swapping explícito y respetar los límites de RAM de la consola.
- **Refresco real:** la PS3 entrega 60 Hz por HDMI a 720p. Los modos `120/144 FPS` son simulación de cadencia; el HUD y el README deben decirlo siempre.

## 4. Despliegue a PS3 (FTP + webMAN MOD) — AUTOMÁTICO
- **Consola:** PS3 Super Slim con HEN en IP `192.168.100.82`, puerto FTP `21`.
- **Regla activa:** cada vez que se genera un PKG (`make pkg`) se borra el log anterior, se listan los `.pkg` ya presentes en `/dev_hdd0/packages/`, se sube el nuevo y se eliminan solo las versiones anteriores de este proyecto (mismo prefijo de PKG) para evitar acumulación sin borrar otros homebrew (todo vía `tools/ftp_upload.py`).
- Si el HEN está apagado o el FTP falla, **solo avisar** con el error; no reintentar en bucle: el usuario sube el PKG manualmente.
- Para instalar/reiniciar vía webMAN MOD hace falta petición explícita.
- Subida manual de respaldo: `curl -T out/Test-Fixers_PS3_v0.1_MMDD-HHMM.pkg "ftp://192.168.100.82:21/dev_hdd0/packages/"`

## 5. Modo de Trabajo Autónomo
- Tras editar cualquier `.cpp`/`.h`, compilar inmediatamente con `make` y corregir errores de sintaxis o enlazado sin pedir permiso.
- Mostrar bloques de código cortos (máximo 20 líneas) cuando se expliquen cambios.
