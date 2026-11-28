# 🛸 UFO TESTER & DEAD PIXEL PS3

![PS3](https://img.shields.io/badge/Platform-PlayStation%203-003791?style=for-the-badge)
![Version](https://img.shields.io/badge/Version-v0.1-2ea44f?style=for-the-badge)
![License](https://img.shields.io/badge/License-Homebrew-blueviolet?style=for-the-badge)
![App ID](https://img.shields.io/badge/AppID-TESTFIX01-orange?style=for-the-badge)

> **Test & Fixers para PS3 (HEN/CFW)** con dos herramientas clásicas de mantenimiento de monitor:
> un **UFO TEST** fluido y un **fixer de píxeles muertos** con dos cajas de ruido independientes.

---

## ✨ ¿Qué puede hacer?

| Página | Qué hace |
| --- | --- |
| 🛸 **UFO TEST** | Campo estelar con un ovni que cruza la pantalla en **1 segundo**. Mide fluidez real a `1, 5, 15, 30, 60, 120 y 144 FPS`. |
| 🔲 **FIX DEAD PIXELS** | Dos cajas de ruido RGB que se mueven con los sticks para localizar y intentar **revivir píxeles muertos**. |

### Detalles del UFO TEST
- Arranca siempre a **60 FPS**.
- El ovni viaja a **1280 px/s**, por lo que cruza los 1280 px de ancho justo en **1 s**.
- Fondo con **180 estrellas** parpadeantes y títulos superiores compactos.
- `ARRIBA` / `ABAJO` cambian la frecuencia objetivo en ciclo.
- La frecuencia real se mide y se escribe en el log cada segundo.

### Detalles del FIX DEAD PIXELS
- **Caja izquierda** → la mueve el **stick izquierdo**.
- **Caja derecha** → la mueve el **stick derecho**.
- Movimiento **acumulativo tipo cursor**: al soltar el stick, la caja **se queda donde estaba**.
- Velocidad máxima: **600 px/s**, con zona muerta de **8** para evitar deriva.
- Ambas empiezan centradas verticalmente y separadas horizontalmente.
- Cada caja es de **128×128 px**, con ruido RGB aleatorio por frame.
- Se dibujan **al final de cada frame**, por encima de títulos y del pie: pueden cubrir **cualquier píxel** de la pantalla.

---

## 🎮 Controles

| Acción | Botón |
| --- | --- |
| Cambiar de página | `L1` / `R1` |
| Subir frecuencia (UFO) | `ARRIBA` |
| Bajar frecuencia (UFO) | `ABAJO` |
| Mover caja izquierda | Stick **izquierdo** |
| Mover caja derecha | Stick **derecho** |
| Salir al XMB | `SELECT + START` |

> 💡 Al entrar al fixer, deja los sticks sueltos un instante: se calibran los neutros con el primer dato válido.

---

## 🛠️ Cómo se hizo

1. **Base gráfica:** PSL1GHT + RSX/GCM a `1280×720` en formato **XRGB**, doble buffer y `GCM_FLIP_VSYNC`.
2. **Bucle principal:** usa `sysGetSystemTime()` para calcular `dt` y mover las cajas de forma independiente de los FPS reales.
3. **Lectura del mando:** `ioPadGetData(0, &d)` solo rellena el struct **cuando hay cambios**. Si `d.len == 0`, no hay dato nuevo y hay que conservar el último estado válido; si se aceptaran esos ceros, las cajas saltarían a `(0,0)` y los botones dejarían de responder.
4. **Calibración:** con la primera lectura válida se guardan los neutros de ambos sticks (funciona tanto con neutro `128` como con `0` según el mando).
5. **Big-endian:** los colores se empaquetan como `0xAARRGGBB` directamente en el framebuffer; se evita mezclar lecturas little-endian de archivos externos.
6. **Diagnóstico:** `tf::logLine()` escribe en `/dev_hdd0/test_fixers_ps3.log` con timestamps exactos, el nombre del PKG al inicio, un **heartbeat cada 500 ms** y telemetría de sticks/cajas.
7. **Empaquetado:** `make pkg` genera el `.self`, crea el `PARAM.SFO` con el título versionado, hace el PKG, lo respalda en `backups/` y lo sube por FTP a la PS3.

---

## 🧰 Compilación

### Requisitos
- Toolchain **PSL1GHT** instalado (por defecto en `/usr/local/ps3dev`).
- `make`, `python3`.
- Opcional: PS3 encendida con HEN y FTP activo en `192.168.100.82:21`.

Si tu toolchain está en otra ruta:

```bash
export PS3DEV=/ruta/a/ps3dev
export PSL1GHT=$PS3DEV
```

### Comandos

```bash
git clone https://github.com/animekai/UFOTESTER-DEADPIXELPS3.git
cd UFOTESTER-DEADPIXELPS3

make          # compila y genera el ELF en out/
make pkg      # genera PKG, respaldo y subida FTP
make clean    # limpia objetos y artefactos
```

### Resultado

- ELF: `out/Test-Fixers_PS3_v0.1_MMDD-HHMM.elf`
- PKG: `out/Test-Fixers_PS3_v0.1_MMDD-HHMM.pkg`
- Respaldo: `backups/`
- Título interno: **`UFO TESTER & DEAD PIXEL PS3 v0.1 (MMDD-HHMM)`**

> El script **lista los PKG anteriores de este proyecto**, sube el nuevo y **borra solo
> las versiones viejas con el mismo prefijo** (`Test-Fixers_PS3_`) para que no se acumulen,
> sin tocar otros homebrew. Borra después del upload para no dejar la consola sin paquete
> si falla la transferencia.
>
> Si el FTP falla, el PKG queda en `out/` y el script solo avisa:
> se puede subir manualmente a `/dev_hdd0/packages/`.

---

## 📁 Estructura

```
.
├── AGENTS.md              # reglas del proyecto (versión, PKG, logs)
├── Makefile               # build, versión, título y subida FTP
├── README.md              # esta guía
├── ps3/
│   ├── main.cpp           # bucle, mando, movimiento y telemetría
│   ├── render.cpp/.h      # UFO, ruido, textos y framebuffer
│   └── log.cpp/.h         # log con timestamps y heartbeat
├── pkg/                   # ICON0.PNG y PIC1.PNG del PKG
└── tools/
    ├── ftp_upload.py      # borra log viejo y sube el PKG
    └── make_assets.py     # genera los assets del paquete
```

---

## 📄 Log en consola

Ruta: `/dev_hdd0/test_fixers_ps3.log`

Ejemplo de líneas:

```text
[2026-11-28 01:47:12.583] === INICIO: UFO TESTER & DEAD PIXEL PS3 v0.1 (1127-2225) ===
[2026-11-28 01:48:01.485] FIX raw L=(128,128) R=(128,128) cajaL=(416,296) cajaR=(736,296) valid=1 len=8
```

Sirve para confirmar qué PKG se está ejecutando y detectar en qué función se congela la consola gracias al heartbeat.

---

## 🚀 Instalación en PS3

1. Copiar el PKG a `/dev_hdd0/packages/`.
2. Instalar desde *Install Packages* en el XMB.
3. Abrir **UFO TESTER & DEAD PIXEL PS3** desde el menú de juegos.
4. `L1`/`R1` para cambiar de página, `SELECT + START` para salir.

---

Hecho con c++, PSL1GHT y muchas ganas de cuidar la pantalla. 🛸💚
