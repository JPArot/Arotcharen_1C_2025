# Guía de Git — Electrónica Programable

> Para verla con formato en VS Code: abrí este archivo y apretá **Ctrl + Shift + V**.

## Índice

1. [Conceptos básicos](#1-conceptos-básicos)
2. [Git Bash](#2-git-bash)
3. [Configuración inicial (una sola vez por PC)](#3-configuración-inicial-una-sola-vez-por-pc)
4. [Flujo de trabajo de todos los días](#4-flujo-de-trabajo-de-todos-los-días)
5. [Traer actualizaciones de la cátedra](#5-traer-actualizaciones-de-la-cátedra)
6. [Durante el examen](#6-durante-el-examen)
7. [Método de la cátedra: proyecto nuevo, drivers y commits](#7-método-de-la-cátedra-proyecto-nuevo-drivers-y-commits)
8. [Los comandos, uno por uno](#8-los-comandos-uno-por-uno)
9. [Errores comunes](#9-errores-comunes)
10. [Machete](#10-machete)

---

## 1. Conceptos básicos

Tu código vive en tres lugares a la vez, y Git sirve para mover los cambios entre ellos.

| Lugar | Qué es | Nombre en Git | En tu caso |
| --- | --- | --- | --- |
| Repo de la cátedra | El original, lo mantienen los docentes. Solo lo leés. | `upstream` | github.com/prototipado/EProgramable_FIUNER |
| Tu fork en GitHub | Tu copia en la nube. Ahí subís tu trabajo. | `origin` | github.com/JPArot/Arotcharen_1C_2025 |
| Tu copia local | La carpeta en tu PC donde editás y compilás. | (tu carpeta) | D:\JP\programable\Arotcharen_1C_2025 |

```
cátedra (upstream) --fetch + merge--> tu PC --push--> tu GitHub (origin)
                                      tu PC <--pull-- tu GitHub (origin)
```

- **Repositorio (repo):** carpeta de proyecto que Git controla. Guarda el historial en una carpeta oculta `.git`.
- **Commit:** una "foto" de tus archivos en un momento dado, con un mensaje. Podés volver a cualquier commit.
- **Rama (branch):** una línea de commits. Vos trabajás siempre en `main`.
- **Remoto:** un repo en internet conectado a tu copia local (`origin` y `upstream`).
- **Fork:** copia de un repo ajeno en tu cuenta de GitHub. Se hace una sola vez.

---

## 2. Git Bash

Es la consola donde escribís los comandos. Ejecutalos siempre **adentro de la carpeta del repo**.

**Abrirlo:** en el Explorador, entrá a `D:\JP\programable\Arotcharen_1C_2025` → clic derecho en un lugar vacío → *Open Git Bash here* (si no aparece: *Mostrar más opciones*). También sirve la Terminal de VS Code.

**Saber dónde estás:** antes del `$` se ve la carpeta y la rama, por ejemplo
`/d/JP/programable/Arotcharen_1C_2025 (main)`. Si no aparece `(main)`, no estás dentro del repo.

| Acción | Cómo |
| --- | --- |
| Pegar | Shift + Insert, o clic derecho → Paste (Ctrl + V no anda) |
| Copiar | Seleccionar con el mouse (se copia solo) |
| Repetir un comando anterior | Flecha ↑ |
| Autocompletar nombres | Tab |
| Cortar algo colgado | Ctrl + C |

- `pwd` → muestra en qué carpeta estás.
- `ls` → lista los archivos.
- `cd nombre_carpeta` → entra a una carpeta. `cd ..` sube un nivel.

Si un comando pegado da `command not found` con símbolos raros, escribilo a mano.

---

## 3. Configuración inicial (una sola vez por PC)

En esta PC ya está hecho. Solo se repite en una computadora nueva.

```
git config --global user.name "JPArot"
git config --global user.email "jeanpierrearotcharen@gmail.com"
```

- `user.email` tiene que ser el mail de tu cuenta de GitHub.
- Para revisar: `git config --global --list`.
- El primer `git push` puede abrir el navegador para iniciar sesión en GitHub.

---

## 4. Flujo de trabajo de todos los días

**Este es el orden a seguir:** traer → editar → status → add → commit → push.

1. **Antes de empezar**, traer lo que haya en GitHub:
   ```
   git pull
   ```
2. **Trabajar** en VS Code: editar, compilar, grabar la placa.
3. **Ver qué cambiaste:**
   ```
   git status
   ```
4. **Agregar** lo que querés guardar (las carpetas `build` se ignoran solas):
   ```
   git add firmware/projects/mi_proyecto
   ```
5. **Commit** con un mensaje claro:
   ```
   git commit -m "Termino actividad 3 del proyecto 2"
   ```
6. **Subir** a GitHub:
   ```
   git push
   ```
7. **Comprobar** en github.com/JPArot/Arotcharen_1C_2025 que aparezca el commit.

Conviene hacer commits chicos y seguidos (cada vez que algo funciona): si algo se rompe, volvés al último punto que andaba.

**Proyecto nuevo:** copiá `firmware/projects/x_template`, renombrala sin espacios, tildes ni ñ (ej. `guia2_ej1`) y elegíla en VS Code como *Current Project*.

---

## 5. Traer actualizaciones de la cátedra

Solo cuando en tu fork de GitHub aparece "X commits behind".

1. Traer las novedades (el remoto `upstream` ya está configurado):
   ```
   git fetch upstream
   ```
2. Combinarlas con tu trabajo:
   ```
   git merge upstream/main
   ```
3. Si no hay conflictos, subir:
   ```
   git push
   ```

En GitHub, el botón **Sync fork** hace lo mismo cuando no hay conflictos. **Nunca** toques "Discard X commits": borra tu trabajo.

### Si aparece un conflicto

El merge avisa `CONFLICT (content): Merge conflict in <archivo>` y la consola muestra `(main|MERGING)`.

1. Abrí el archivo en VS Code. Se ve así:
   ```
   <<<<<<< HEAD
   tu versión
   =======
   versión de la cátedra
   >>>>>>> upstream/main
   ```
2. Dejá el texto como tiene que quedar y borrá las líneas `<<<<<<<`, `=======` y `>>>>>>>`. VS Code ofrece botones: *Accept Current* (la tuya), *Accept Incoming* (la de la cátedra) o *Accept Both*.
3. Guardá y terminá:
   ```
   git add <archivo>
   git commit -m "Merge con repo de la catedra"
   git push
   ```

Para cancelar a mitad de camino: `git merge --abort`.

---

## 6. Durante el examen

Primero fijate **de dónde viene el material** y seguí el caso que corresponda. Todos terminan en el mismo ciclo de trabajo.

### Caso A: la cátedra sube el material a su repo (el que forkeaste)

Es el caso más probable: tu repo ya está conectado al de la cátedra como `upstream`.

1. Abrir Git Bash en `D:\JP\programable\Arotcharen_1C_2025`.
2. Traer el material:
   ```
   git fetch upstream
   git merge upstream/main
   ```
   Si aparece un conflicto, ver la sección 5.
3. Subir el merge a tu GitHub:
   ```
   git push
   ```
4. Seguir con **"Preparar el proyecto en VS Code"** (más abajo).

### Caso B: te dan otro repo distinto (otra URL de GitHub)

No lo mezcles con el tuyo: clonalo aparte y copiá lo que necesites.

1. Abrir Git Bash en `D:\JP\programable` (la carpeta de **afuera**, no la de tu repo):
   ```
   git clone <url_que_te_den>
   ```
2. Copiar la carpeta del proyecto que piden a `D:\JP\programable\Arotcharen_1C_2025\firmware\projects\`.
3. Si trae una carpeta `build` adentro, borrarla.
4. Seguir con **"Preparar el proyecto en VS Code"**.

### Caso C: te dan un .zip

No hace falta Git para bajarlo.

1. Descomprimir el zip.
2. Copiar la carpeta del proyecto a `D:\JP\programable\Arotcharen_1C_2025\firmware\projects\`.
3. Si el nombre tiene espacios, tildes o ñ, renombrarla (ej. `Examen_EP`).
4. Si trae una carpeta `build` adentro, borrarla.
5. Seguir con **"Preparar el proyecto en VS Code"**.

### Preparar el proyecto en VS Code

> Si la consigna pide **crear una carpeta nueva** (ej. `examen`) o **agregar drivers**, seguí la **sección 7**.

1. Abrir el workspace: *File → Open Workspace from File...* → `firmware\EProgramable_C6.code-workspace`.
2. Barra de abajo, primer ícono (carpetita, *Current Project*) → elegir el proyecto del examen.
3. Revisar que el target diga `esp32c6`. Si no, clic ahí → `esp32c6` (opción USB-JTAG).
4. Compilar con la **llave 🔧** (*Build Project*). **No** usar el botón que dice "Build" con letras.
5. Si falla, mirar la pestaña **Problems**.

### Ciclo de trabajo (igual en los tres casos)

Cada vez que algo funciona:

```
git status
git add firmware/projects/nombre_del_proyecto
git commit -m "lo que hiciste"
git push
```

- Hacer **push después de cada commit**, no solo al final: si la PC se cuelga, lo que no subiste se pierde, y los docentes solo ven lo que está en GitHub.
- Al terminar el examen, `git status` tiene que decir **"nothing to commit, working tree clean"**. Eso confirma que está todo subido.
- Comprobar en github.com/JPArot/Arotcharen_1C_2025 que se vean los commits.

---

## 7. Método de la cátedra: proyecto nuevo, drivers y commits

Así lo explican las guías oficiales del repo (`documentación/proyecto_nuevo.md` y `documentación/repositorio2.md`). Sirve para cualquier consigna del tipo *"genere una carpeta X dentro de projects"*, *"agregue los drivers Y.c e Y.h"* y *"realice los commits necesarios"*.

En los ejemplos, reemplazá:
- `NOMBRE` → el nombre del proyecto que pide la consigna (ej. `examen`). Sin espacios, tildes ni ñ.
- `DRIVER` → el nombre del driver que te dan (ej. `dht11`).

### 7.1 Crear el proyecto nuevo

1. En el Explorador de Windows, copiar la carpeta `firmware/projects/x_template` y renombrar la copia a **`NOMBRE`**.
   - **Siempre partir de `x_template`**, no de un proyecto viejo: tiene el formato de `CMakeLists` compatible con ESP-IDF 6.
2. En VS Code: **File → Add Folder to Workspace** → elegir la carpeta `NOMBRE` → *Yes, I trust the authors*.
3. Abrir **`NOMBRE/CMakeLists.txt`** (el de la raíz del proyecto) y cambiar la última línea:
   ```cmake
   project(x_template)   →   project(NOMBRE)
   ```
   No repetir nombres entre proyectos: trae problemas al depurar.
4. *(Opcional, pero prolijo)* Renombrar `main/x_template.c` a `main/NOMBRE.c` (clic derecho → *Rename*) y revisar que **`NOMBRE/main/CMakeLists.txt`** diga:
   ```cmake
   idf_component_register(SRCS "NOMBRE.c"
                       INCLUDE_DIRS ""
                       REQUIRES drivers middleware)
   ```
5. Barra de abajo → **Current Project** (carpetita) → elegir `NOMBRE`.
6. Revisar que el target diga **`esp32c6`**.
7. Compilar vacío con la **llave 🔧** para confirmar que todo anda antes de programar.

> Cada proyecto tiene **dos** `CMakeLists.txt`: el de la raíz lleva el **nombre del proyecto**; el de `main` lleva el **nombre del archivo .c**.

### 7.2 Agregar un driver que te dan (archivos `DRIVER.c` y `DRIVER.h`)

1. Copiar los archivos a la carpeta común de drivers:
   - `DRIVER.h` → `firmware/drivers/devices/inc/`
   - `DRIVER.c` → `firmware/drivers/devices/src/`
2. Registrarlo en **`firmware/drivers/CMakeLists.txt`**, dentro de `set(srcs ...)`, junto a los otros `devices/src/...`:
   ```cmake
       "devices/src/hc_sr04.c"
       "devices/src/DRIVER.c"
   ```
3. Incluirlo arriba de tu `NOMBRE.c`, junto a los otros includes:
   ```c
   #include "DRIVER.h"
   ```
4. Abrir `DRIVER.h` para ver cómo se llaman las funciones y qué parámetros piden.
5. Compilar con la llave 🔧.

**Si te salteás el paso 2**, VS Code no marca error en el `#include`, pero al compilar aparece `undefined reference to ...`.

### 7.3 Activar un driver que ya está en el repo

Los drivers de la cátedra (UART, ADC, PWM, I2C, timer, etc.) ya están en `firmware/drivers`, pero algunos están **comentados** con `#` en `firmware/drivers/CMakeLists.txt`. Para usarlos:

1. Sacarle el `#` a la línea del driver en `set(srcs ...)`. Ejemplo para PWM:
   ```cmake
       #"microcontroller/src/pwm_mcu.c"   →   "microcontroller/src/pwm_mcu.c"
   ```
2. Si en la parte de abajo (`PRIV_REQUIRES`) hay una línea con el comentario de ese driver, descomentarla también. Ejemplo:
   ```cmake
   #    esp_driver_ledc # uncomment for PWM support   →   esp_driver_ledc # uncomment for PWM support
   ```
3. `#include "pwm_mcu.h"` (o el `.h` que corresponda) en tu `.c`.

| Driver | Línea en `srcs` | Línea en `PRIV_REQUIRES` |
| --- | --- | --- |
| PWM | `microcontroller/src/pwm_mcu.c` | `esp_driver_ledc` |
| I2C | `microcontroller/src/i2c_mcu.c` | `esp_driver_i2c` |
| SPI | `microcontroller/src/spi_mcu.c` | `esp_driver_spi` |
| ADC / DAC | `microcontroller/src/analog_io_mcu.c` | `esp_adc` / `esp_driver_sdm` |
| Bluetooth (BLE) | `microcontroller/src/ble_mcu.c` | `nvs_flash bt` (y BT habilitado en el menuconfig del proyecto) |

### 7.4 Hacer los commits (como pide la cátedra)

**Regla de la cátedra:** commits **separados** para los drivers y para el proyecto, con mensajes que describan qué se hizo.

**Desde VS Code (método de la guía oficial):**

1. Abrir **Source Control** (ícono de ramitas, tercero en la barra izquierda). Se ven los archivos modificados (`M`) y nuevos (`U`).
2. **Commit de drivers:**
   - Tocar **`+`** al lado de `DRIVER.c`, `DRIVER.h` y `drivers/CMakeLists.txt` → pasan a *Staged Changes*.
   - Escribir el mensaje (ej. *"Se agrega driver DRIVER"*) → **Commit**.
3. **Commit del proyecto:**
   - Tocar **`+`** en los archivos de `projects/NOMBRE`.
   - Escribir el mensaje (ej. *"Se sube resolución de NOMBRE"*) → **Commit**.
4. **Subir:** **Sync Changes** (o el ícono de flechas circulares abajo) → **OK**.
5. **Comprobar:** en GitHub → tu repo → **Commits**.

Si agregaste un archivo por error, el **`−`** lo saca de *Staged Changes*.

**Lo mismo desde Git Bash:**
```
git add firmware/drivers
git commit -m "Se agrega driver DRIVER"
git add firmware/projects/NOMBRE
git commit -m "Se sube resolución de NOMBRE"
git push
```

Durante el trabajo podés hacer varios commits del proyecto (cada vez que algo funcione), siempre separados de los de drivers.

### 7.5 Documentación Doxygen

Las consignas suelen pedir el código **comentado en formato Doxygen** con el **detalle de conexión del hardware**. `x_template.c` ya trae la estructura arriba de todo (`@mainpage`, `@section genDesc`, tabla de conexiones, `@author`): completarla, y comentar cada función así:

```c
/**
 * @brief Qué hace la función.
 * @param nombre_param Qué es el parámetro.
 * @return Qué devuelve.
 */
```

---

## 8. Los comandos, uno por uno

> Esta sección es de **consulta**, no es un orden a seguir. El orden está en las secciones 4, 5, 6 y 7.

### `git clone` — descargar un repo por primera vez
Copia un repo de GitHub a tu PC y lo deja conectado como `origin`. **Una sola vez por PC.** Se ejecuta en la carpeta contenedora (`D:\JP\programable`).
```
git clone https://github.com/JPArot/Arotcharen_1C_2025.git
cd Arotcharen_1C_2025
```

### `git status` — ver qué cambió
Muestra archivos modificados y nuevos. No cambia nada.
- En **rojo**: cambios sin `git add`.
- En **verde**: listos para el commit.

### `git add` — elegir qué va en el commit
```
git add firmware/projects/mi_proyecto/main/mi_proyecto.c   # un archivo
git add firmware/projects/mi_proyecto                     # una carpeta
git add .                                                 # todo lo que cambió
```

### `git commit` — guardar la foto
Guarda en tu PC lo que agregaste. **Todavía no sube nada.**
```
git commit -m "Agrego lectura del sensor HC-SR04"
```

### `git push` — subir a GitHub
Manda tus commits a tu fork (`origin`).
```
git push
```

### `git pull` — bajar cambios de tu GitHub
Trae commits que están en tu fork y no en tu PC.
```
git pull
```

### `git log` — ver el historial
Se sale con **q**.
```
git log --oneline     # un commit por línea
git log -1            # solo el último
```

### `git diff` — ver las líneas cambiadas
Muestra lo agregado (+) y borrado (−) desde el último commit. Se sale con **q**.

### `git remote` — ver y agregar remotos
```
git remote -v
git remote add upstream https://github.com/prototipado/EProgramable_FIUNER.git
```

### `git fetch` — traer novedades sin aplicarlas
Descarga commits nuevos pero no toca tus archivos.
```
git fetch upstream
```

### `git merge` — combinar cambios
```
git merge upstream/main
```

---

## 9. Errores comunes

| Mensaje o síntoma | Qué significa | Solución |
| --- | --- | --- |
| `not a git repository` | Estás fuera del repo | `cd` a la carpeta del repo |
| `command not found` con símbolos raros | Caracteres invisibles al pegar | Escribir el comando a mano |
| `Please tell me who you are` | Falta la configuración inicial | Sección 3 |
| `CONFLICT ... Merge conflict in` | Vos y la cátedra cambiaron las mismas líneas | Sección 5, conflictos |
| `rejected ... fetch first` al hacer push | GitHub tiene commits que vos no | `git pull` y después `git push` |
| `nothing to commit` | No hay cambios, o no guardaste el archivo | Ctrl + S en VS Code y repetir |
| "No available destinations to fork" | Ya tenés un fork de ese repo | Usar el fork existente |
| `warning: LF will be replaced by CRLF` | Aviso de Windows | Ignorarlo |
| Pantalla con `:` o `(END)` | Estás dentro de `git log` o `git diff` | Apretar **q** |

**Rutas:** el repo y ESP-IDF tienen que estar en carpetas sin espacios, tildes ni ñ, y fuera de OneDrive.

---

## 10. Machete

| Comando | Para qué | Cuándo |
| --- | --- | --- |
| `git clone <url>` | Descargar el repo | Una vez por PC |
| `git pull` | Bajar cambios de tu GitHub | Al empezar a trabajar |
| `git status` | Ver qué cambió | Siempre que dudes |
| `git diff` | Ver las líneas cambiadas | Antes de hacer add |
| `git add <archivo o carpeta>` | Elegir qué va en el commit | Antes de cada commit |
| `git commit -m "mensaje"` | Guardar los cambios en la PC | Cada vez que algo funciona |
| `git push` | Subir los commits a GitHub | Después de cada commit |
| `git log --oneline` | Ver el historial | Para revisar qué hiciste |
| `git fetch upstream` | Traer novedades de la cátedra | Cuando GitHub diga "behind" |
| `git merge upstream/main` | Combinar esas novedades | Después del fetch |
| `git merge --abort` | Cancelar un merge | Si se complicó |
| `git remote -v` | Ver los remotos | Para chequear origin y upstream |
