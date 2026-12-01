# Guía paso a paso — Ejercicio de diseño (Electrónica Programable)

> Estilo de la cátedra: **timers → notificación → tareas**, teclas con **interrupción**,
> mensajes por **UART** y código documentado con **Doxygen**.
> Todo funciona **sin internet**, salvo el `git push`.

---

## Índice

1. Checklist antes de empezar
2. Desarmar la consigna (en papel)
3. Traducir la consigna a código
4. Crear el proyecto
5. Agregar drivers extra (ej. DHT11)
6. Escribir el código (esqueleto de la cátedra)
7. Doxygen: cómo documentar
8. Compilar, grabar y probar
9. Commits
10. Errores típicos (vistos en exámenes de otros años)
11. Problemas al compilar y solución
12. Referencia rápida: pines de la ESP-EDU y funciones de los drivers
13. Funciones más usadas (FreeRTOS y drivers) — machete
14. Cálculos y límites típicos de los exámenes
15. Cómo asignar los GPIO

---

## 1. Checklist antes de empezar

- [ ] VS Code abierto con el workspace `EProgramable_C6`
- [ ] Placa conectada por USB (puerto COM visible)
- [ ] `git pull` hecho (terminal en la raíz del repo)
- [ ] `examen.c` (estación de monitoreo) abierto como **molde**

---

## 2. Desarmar la consigna (en papel, 5 min)

Completar ANTES de escribir código:

| Qué busco | Lo que dice la consigna |
|---|---|
| Entradas (sensores, teclas, UART) | |
| Salidas (LEDs, UART, buzzer, display…) | |
| Tiempos ("cada X segundos") | |
| Condiciones / umbrales | |
| Conversiones (V → unidad física) | |
| Mensajes UART (copiar texto EXACTO) | |
| Qué hace cada tecla | |
| ¿UART a la PC o a Bluetooth/celular? | |

---

## 3. Traducir la consigna a código

| La consigna dice… | En el código va… |
|---|---|
| "cada X segundos" | 1 timer (`TIMER_A`) + función `FuncTimerX` + 1 tarea |
| Dos tiempos distintos | `TIMER_A` y `TIMER_B`, cada uno con su tarea |
| Dos cosas con el **mismo** tiempo | Un solo timer que notifica a las dos tareas (dos `vTaskNotifyGiveFromISR`) |
| "tecla 1 enciende / tecla 2 apaga" | `Encendido()` → `On = true;` y `Apagado()` → `On = false;` |
| "la tecla prende y apaga" (misma tecla) | `On = !On;` |
| "mantener / hold" | variable `hold`, `hold = !hold;` y no actualizar si `hold` |
| "apagado: apagar notificaciones" | en la tarea: `else { LedsOffAll(); }` |
| Sensor analógico | `AnalogInputInit` + `AnalogInputReadSingle(CHx, &mv)` (mV, 0–3300) |
| Sensor con driver propio | Agregar `.c/.h` a drivers (paso 5) + `#include` |
| Mensaje a la PC | `UART_PC` |
| Mensaje a app del celular / Bluetooth | `UART_CONNECTOR` (módulo HC-05) |
| Comandos por teclado ('O', 'H', 'w', 'f'…) | `.func_p = LeerUart` en la config de la UART + `UartReadByte` |
| "replicar la tecla con un caracter por UART" | En `LeerUart` hacer **lo mismo** que la función de la tecla |
| Tres tiempos distintos (ej. 2 s, 5 s, 10 s) | `TIMER_A`, `TIMER_B`, `TIMER_C`, uno por tarea |
| "informar cada X s" (aparte de medir) | Tarea propia que solo arma el mensaje con las variables globales |
| "activar cuando baja de A, desactivar al llegar a B" | **Histéresis**: `if (< A) On; else if (>= B) Off;` (sin `else` final) |
| Umbral → LED | `bool riesgo_x` + función `ActualizarLeds()` |
| Buzzer / bomba / válvula / actuador | `GPIOInit(GPIO_x, GPIO_OUTPUT)` + `GPIOOn/GPIOOff` |

### Conversión lineal (regla de 3)

El ADC devuelve la tensión en **mV** (0 a 3300). Hay que pasarla a la unidad de la consigna.

**Caso 1 — la escala arranca en 0** (0 V = 0, 3,3 V = MÁXIMO)

Regla de 3 simple:
```
3300 mV  →  VALOR_MAX
  mv     →  valor          ⇒   valor = mv · VALOR_MAX / 3300
```

Ejemplo completo (radiación: 0 V = 0 mR/h, 3,3 V = 100 mR/h):
```c
#define RADIACION_MAX   100     // mR/h que corresponden a 3,3 V
#define TENSION_MAX_MV  3300    // tensión máxima del ADC en mV

uint16_t tension_mv = 0;        // lo que lee el ADC (0 a 3300 mV)
uint16_t radiacion = 0;         // resultado en mR/h

AnalogInputReadSingle(CH1, &tension_mv);                            // lee la tensión en mV
radiacion = (uint32_t)tension_mv * RADIACION_MAX / TENSION_MAX_MV;  // regla de 3
// si tension_mv = 1650  ->  1650 * 100 / 3300 = 50 mR/h
// si tension_mv = 3300  ->  3300 * 100 / 3300 = 100 mR/h
```

**Caso 2 — la escala NO arranca en 0** (0 V = MIN, 3,3 V = MAX)

Ecuación de la recta: `valor = MIN + mv · (MAX − MIN) / 3300`
- `MIN` = valor con 0 V (ordenada al origen)
- `(MAX − MIN) / 3300` = cuánto cambia el valor por cada mV (pendiente)

Ejemplo completo (temperatura: 0 V = −20 ºC, 3,3 V = 80 ºC):
```c
#define TEMP_MIN   -20      // ºC con 0 V
#define TEMP_MAX    80      // ºC con 3,3 V

uint16_t tension_mv = 0;    // lo que lee el ADC
int16_t temperatura = 0;    // CON SIGNO: puede ser negativa

AnalogInputReadSingle(CH1, &tension_mv);
temperatura = TEMP_MIN + (int32_t)tension_mv * (TEMP_MAX - TEMP_MIN) / 3300;
// si tension_mv = 0     ->  -20 + 0          = -20 ºC
// si tension_mv = 1650  ->  -20 + 1650*100/3300 = -20 + 50 = 30 ºC
// si tension_mv = 3300  ->  -20 + 100        = 80 ºC
```

**Caso 3 — offset en la tensión** (0,5 V = 0, 3,3 V = MAX; ej. balanza)

Se resta el offset y se divide por el rango útil (3300 − 500 = 2800 mV):
```c
#define OFFSET_MV   500     // tensión sin carga (0 g)
#define RANGO_MV    2800    // 3300 - 500: tensión útil
#define PESO_MAX_G  500     // gramos que corresponden a 3,3 V

if (tension_mv > OFFSET_MV)                                           // ¿hay carga?
    peso = (uint32_t)(tension_mv - OFFSET_MV) * PESO_MAX_G / RANGO_MV;
else
    peso = 0;                                                         // evita resta negativa
// si tension_mv = 500   ->  0 g
// si tension_mv = 1900  ->  (1900-500) * 500 / 2800 = 1400*500/2800 = 250 g
// si tension_mv = 3300  ->  2800 * 500 / 2800 = 500 g
```

**Reglas para las tres:**
- **Primero multiplicar, después dividir**: con enteros C descarta los decimales
  (1650 / 3300 = 0 → todo da 0).
- `(uint32_t)` o `(int32_t)` antes de multiplicar: el producto intermedio puede ser
  grande (2800 × 500 = 1.400.000 no entra en `uint16_t`, máx. 65.535).
- Si el resultado puede ser negativo: `(int32_t)` y variable `int16_t`/`int32_t`.
- Control: probar la fórmula con 0 mV y 3300 mV y ver que den los extremos de la consigna.

### Sensor con salida centrada (ej. acelerómetro 1,65 V = 0 g, 300 mV/g)

```c
aceleracion_g = ((float)mv - 1650) / 300;
```

---

## 4. Crear el proyecto

1. Explorador de Windows: copiar `firmware/projects/x_template` → `firmware/projects/examen`.
   ⚠️ Si ya existe una carpeta con ese nombre (aunque cambie mayúscula/minúscula,
   ej. `Recuperatorio`), Windows la pisa: renombrar la vieja antes.
2. Borrar la carpeta `build` si vino copiada.
3. **Borrar la carpeta `.vscode` del template y pegar la de un proyecto que ya compila**
   (ej. `examenpractica/.vscode`). La del template tiene rutas de otra PC → error
   "cmake was not found".
4. Renombrar `main/<template>.c` → `main/examen.c`.
5. `examen/CMakeLists.txt`: `project(examen)` y agregar `set(PROJECT_VER "1.0")` **antes** del `include`:
   ```cmake
   cmake_minimum_required(VERSION 3.16)
   set(PROJECT_VER "1.0")
   include($ENV{IDF_PATH}/tools/cmake/project.cmake)
   project(examen)
   ```
   (evita que se quede en bucle "Re-running CMake..." por los cambios de Git)
6. `examen/main/CMakeLists.txt` → `SRCS "examen.c"`.
7. VS Code → **File → Add Folder to Workspace…** → `examen` → **File → Save Workspace**.
8. `Ctrl+Shift+P` → **ESP-IDF: Pick a Workspace Folder** → `examen`.
   **Verificar en la barra azul de abajo que diga `examen`.**
9. **Compilar el template vacío** (`Ctrl+E` `B`). La primera vez tarda varios minutos
   (compila todo ESP-IDF): aprovechar para desarmar la consigna en papel.
10. Primer commit (ver sección 9).

---

## 5. Agregar drivers extra (ej. `dht11.c` / `dht11.h`)

1. Antes de copiar, fijarse si ya existen en `firmware/drivers/devices/inc` y `src`.
2. Copiar:
   - `dht11.h` → `firmware/drivers/devices/inc/`
   - `dht11.c` → `firmware/drivers/devices/src/`
3. Abrir `firmware/drivers/CMakeLists.txt` y agregar dentro de `set(srcs ...)`:
   ```cmake
   "devices/src/dht11.c"
   ```
4. En `examen.c`: `#include "dht11.h"`.
5. **Abrir `dht11.h` y anotar los nombres y parámetros exactos de las funciones.**
6. ⚠️ No copiarlos también en `examen/main/` → error "multiple definition".
7. ⚠️ Si al compilar da `error: '/*' within comment` en el driver: hay un `/*` suelto
   arriba de la descripción (ej. `/*! @file dht11.h`). Borrar esa línea en el `.h` y en el `.c`.

### Drivers que vienen comentados en el CMake de drivers

Si la consigna usa buzzer, servo, HX711, MPU6050, etc.: **sacarle el `#`** a su línea en
`firmware/drivers/CMakeLists.txt`. Si usa I2C o SPI, descomentar también
`i2c_mcu.c` / `spi_mcu.c` y en `PRIV_REQUIRES` `esp_driver_i2c` / `esp_driver_spi`.

---

## 6. Escribir el código — esqueleto de la cátedra

**Orden siempre igual:**
1. Doxygen del archivo (sección 7)
2. `#include`
3. `#define` (períodos en **µs**, umbrales, pines)
4. Variables globales (`On`, flags, `TaskHandle_t`) con `@brief`
5. Funciones de teclas (`Encendido`, `Apagado`)
6. Funciones de timers (`FuncTimerX`) → solo `vTaskNotifyGiveFromISR`
7. Funciones auxiliares (`ActualizarLeds`, conversiones)
8. Tareas (`while(true)` + `ulTaskNotifyTake` + `if (On)`)
9. `app_main`: configs → Inits → `SwitchActivInt` → `xTaskCreate` → `TimerStart`

```c
/*! @mainpage ... (ver sección 7) */

/*==================[inclusions]=============================================*/
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"
#include "switch.h"
#include "gpio_mcu.h"
#include "timer_mcu.h"
#include "uart_mcu.h"
#include "analog_io_mcu.h"

/*==================[macros and definitions]=================================*/
#define PERIODO_MEDICION   1000000   // 1 segundo en microsegundos
#define UMBRAL             40

/*==================[internal data definition]===============================*/
/**
 * @brief Indica si el dispositivo está encendido.
 */
bool On = false;

/**
 * @brief Handle de la tarea de medición.
 */
TaskHandle_t Medir_task_handle = NULL;

/*==================[internal functions declaration]=========================*/

/**
 * @fn void Encendido()
 * @brief Se llama al apretar la tecla 1. Enciende el dispositivo.
 */
void Encendido()
{
    On = true;
}

/**
 * @fn void Apagado()
 * @brief Se llama al apretar la tecla 2. Apaga el dispositivo.
 */
void Apagado()
{
    On = false;
}

/**
 * @fn void FuncTimerMedir(void *param)
 * @brief Función del timer A. Notifica a la tarea de medición.
 */
void FuncTimerMedir(void *param)
{
    vTaskNotifyGiveFromISR(Medir_task_handle, pdFALSE);
}

/**
 * @fn void Medir_task(void *pvParameter)
 * @brief Tarea que mide, evalúa el umbral y envía por UART.
 */
void Medir_task(void *pvParameter)
{
    uint16_t mv = 0;
    uint16_t valor = 0;
    char mensaje[60];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer

        if (On)
        {
            AnalogInputReadSingle(CH1, &mv);
            valor = (uint32_t)mv * 100 / 3300;

            if (valor > UMBRAL)
            {
                LedOn(LED_2);
                sprintf(mensaje, "Valor %d - ALARMA\r\n", valor);
            }
            else
            {
                LedOff(LED_2);
                sprintf(mensaje, "Valor %d\r\n", valor);
            }
            UartSendString(UART_PC, mensaje);
        }
        else
        {
            LedsOffAll();
        }
    }
}

/*==================[external functions definition]==========================*/

/**
 * @fn void app_main(void)
 * @brief Función principal: configura periféricos, crea tareas y arranca timers.
 */
void app_main(void)
{
    /* Definiciones de periféricos */
    serial_config_t ControlarUart = {
        .port = UART_PC,
        .baud_rate = 115200,
        .func_p = NULL,
        .param_p = NULL
    };

    analog_input_config_t EntradaAnalogica = {
        .input = CH1,
        .mode = ADC_SINGLE,
        .func_p = NULL,
        .param_p = NULL,
        .sample_frec = 0
    };

    timer_config_t timer_medir = {
        .timer = TIMER_A,
        .period = PERIODO_MEDICION,
        .func_p = FuncTimerMedir,
        .param_p = NULL
    };

    /* Inicialización */
    LedsInit();
    SwitchesInit();
    UartInit(&ControlarUart);
    AnalogInputInit(&EntradaAnalogica);
    TimerInit(&timer_medir);

    /* Teclas */
    SwitchActivInt(SWITCH_1, &Encendido, NULL);
    SwitchActivInt(SWITCH_2, &Apagado, NULL);

    /* Tareas (SIEMPRE antes de TimerStart) */
    xTaskCreate(&Medir_task, "Medir", 4096, NULL, 5, &Medir_task_handle);

    /* Arranque de timers */
    TimerStart(timer_medir.timer);
}
/*==================[end of file]============================================*/
```

### Variantes frecuentes

**Un timer que despierta dos tareas:**
```c
void FuncTimerA(void *param)
{
    vTaskNotifyGiveFromISR(Medir_task_handle, pdFALSE);
    vTaskNotifyGiveFromISR(Leds_task_handle, pdFALSE);
}
```

**Comandos por UART (replica las teclas; acepta mayúscula y minúscula):**
```c
/**
 * @fn void LeerUart(void *param)
 * @brief Se llama al recibir un caracter por UART. 'w' = tecla 1, 'f' = tecla 2.
 */
void LeerUart(void *param)
{
    uint8_t letra;
    UartReadByte(UART_PC, &letra);

    if (letra == 'w' || letra == 'W')
        agua_on = !agua_on;
    if (letra == 'f' || letra == 'F')
        alimento_on = !alimento_on;
}
// en la config de la UART:  .func_p = LeerUart,
```

**Tecla que alterna (inicia y detiene con la misma tecla):**
```c
void TeclaAgua()
{
    agua_on = !agua_on;
}
```

**Actuador con histéresis (activa abajo de MIN, desactiva al llegar a MAX):**
```c
if (agua_on)
{
    if (volumen < AGUA_MIN_ML)
        GPIOOn(GPIO_VALVULA);        // abre
    else if (volumen >= AGUA_MAX_ML)
        GPIOOff(GPIO_VALVULA);       // cierra
    // entre MIN y MAX queda como estaba
}
else
{
    GPIOOff(GPIO_VALVULA);           // suministro detenido
}
```

**Tarea que solo informa (usa los valores que guardaron las otras tareas):**
```c
void Informar_task(void *pvParameter)
{
    char mensaje[80];
    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        sprintf(mensaje, "%s tiene %d g de alimento y %d ml de agua.\r\n",
                NOMBRE_MASCOTA, peso_alimento, volumen_agua);
        UartSendString(UART_PC, mensaje);
    }
}
```

**Enviar un número sin sprintf:**
```c
UartSendString(UART_PC, "Distancia: ");
UartSendString(UART_PC, (char *)UartItoa(distancia, 10));
UartSendString(UART_PC, " cm\r\n");
```

**Buzzer intermitente (tarea con vTaskDelay):**
```c
void Buzzer_task(void *pvParameter)
{
    while (true)
    {
        if (On && alarma)
            GPIOToggle(GPIO_BUZZER);   // verificar nombre en gpio_mcu.h
        else
            GPIOOff(GPIO_BUZZER);
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}
```

**Salida digital (bomba, relé, buzzer):**
```c
GPIOInit(GPIO_18, GPIO_OUTPUT);   // en app_main
GPIOOn(GPIO_18);  /  GPIOOff(GPIO_18);
```

**Entrada digital (sensor de humedad on/off):**
```c
GPIOInit(GPIO_19, GPIO_INPUT);
bool seco = GPIORead(GPIO_19);
```

---

## 7. Doxygen: cómo documentar

### 7.1 Encabezado del archivo (arriba de todo)

```c
/*! @mainpage Nombre del ejercicio
 *
 * @section genDesc General Description
 *
 * Qué hace el programa, en 4–8 líneas:
 * - qué mide y cada cuánto
 * - qué condición o umbral evalúa
 * - qué muestra por UART (y el formato)
 * - qué indica cada LED
 * - qué hace cada tecla
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral         |   ESP32       |
 * |:-----------------------:|:--------------|
 * |  Sensor X VCC           |  3V3          |
 * |  Sensor X OUT           |  CH1 (GPIO_1) |
 * |  Sensor X GND           |  GND          |
 * |  Sensor Y DATA          |  GPIO_20      |
 * |  Buzzer                 |  GPIO_18      |
 *
 * @section changelog Changelog
 *
 * |   Date     | Description                                    |
 * |:----------:|:-----------------------------------------------|
 * | 01/12/2026 | Creación y documentación                       |
 *
 * @author Jean Pierre Arotcharen (jean.arotcharen@ingenieria.uner.edu.ar)
 *
 */
```

**Reglas del encabezado:**
- `@mainpage` con el **nombre real** del ejercicio (no "Template").
- La tabla `hardConn` es **obligatoria** (la consigna lo pide): cada sensor con VCC, señal y GND.
  Los LEDs y teclas de la placa no hace falta ponerlos.
- La fila `|:---:|:---|` va siempre debajo del título de la tabla.
- Fecha del día y tu nombre con mail institucional.
- Borrar la línea del link a Google Drive del template si no la usás.

### 7.2 Funciones

```c
/**
 * @fn void Medir_task(void *pvParameter)
 * @brief Qué hace la función en una o dos líneas.
 * @param pvParameter No se usa.
 * @return (solo si devuelve algo) Qué devuelve.
 */
```

- `@fn`: la firma de la función (opcional pero la cátedra la usa).
- `@brief`: obligatorio en **todas** las funciones (teclas, timers, tareas, auxiliares, `app_main`).
- `@param`: uno por parámetro.
- `@return`: solo si no es `void`.

### 7.3 Variables globales

```c
/**
 * @brief Indica si el dispositivo está encendido.
 */
bool On = false;
```

### 7.4 Defines (dos formas válidas)

```c
#define PERIODO_MEDICION 1000000   // 1 segundo en microsegundos
#define SENSOR_GPIO GPIO_6         /*!< GPIO del sensor óptico */
```
La forma `/*!< ... */` hace que Doxygen la muestre en la documentación.

### 7.5 Comentarios dentro del código

Comentarios cortos `//` en las líneas clave: la conversión, la condición, qué espera
`ulTaskNotifyTake`. Sirven para el oral: explicás leyendo tus propios comentarios.

---

## 8. Compilar, grabar y probar

| Acción | Atajo |
|---|---|
| Elegir proyecto | `Ctrl+Shift+P` → *ESP-IDF: Pick a Workspace Folder* |
| Target (1ra vez) | `Ctrl+Shift+P` → *ESP-IDF: Set Espressif Device Target* → `esp32c6` |
| Puerto | `Ctrl+Shift+P` → *ESP-IDF: Select Port to Use* |
| Compilar | `Ctrl+E` `B` |
| Grabar | `Ctrl+E` `F` |
| Monitor | `Ctrl+E` `M` (salir: `Ctrl+]`) |
| Todo junto | `Ctrl+E` `D` |
| Limpiar | `Ctrl+Shift+P` → *ESP-IDF: Full Clean Project* |

**Probar de a partes:**
1. Solo UART con un mensaje fijo cada 1 s (verifica timer + tarea + UART).
2. Agregar el primer sensor.
3. Agregar el segundo.
4. Agregar LEDs y condiciones.
5. Agregar teclas.

**Probar los umbrales sin el sensor real:** en el sensor analógico, tocar el pin CH1 con
3V3 (máximo) o GND (mínimo); o cambiar temporalmente el umbral en el `#define`.

---

## 9. Commits

Terminal en la raíz del repo (`Arotcharen_1C_2025`). Un commit por etapa:

```
git add .
git commit -m "Crea proyecto examen"
```
```
git add .
git commit -m "Agrega driver DHT11"
```
```
git add .
git commit -m "Implementa medición de temperatura y humedad"
```
```
git add .
git commit -m "Implementa medición de radiación y LEDs"
```
```
git add .
git commit -m "Agrega documentación Doxygen"
git push
```

- Antes de cada commit: `git status` → revisar que **no** aparezca `build/`.
- Si agregué algo de más: `git restore --staged <ruta>` (no borra nada).
- Ver los commits: `git log --oneline -5`.
- **Sin internet:** `add` y `commit` funcionan igual; el `push` se hace cuando vuelva.
- Las advertencias `LF will be replaced by CRLF` se ignoran.

---

## 10. Errores típicos (vistos en exámenes de otros años)

| Error | Correcto |
|---|---|
| `#define GPIO_BOMBA GPIO_9;` (con `;`) | `#define GPIO_BOMBA GPIO_9` |
| `#define PERIODO 1000 * 1000 * 0.5` | `#define PERIODO 500000` |
| `vTaskDelay` fuera del `while` | adentro del `while` |
| Leer el ADC en un `float` | `uint16_t mv; AnalogInputReadSingle(CH1, &mv);` |
| Stack de 512 en tareas con `sprintf` o `float` | 2048 o 4096 |
| `TimerStart` antes de `xTaskCreate` | crear tareas primero |
| Handles cruzados en `xTaskCreate` | cada tarea con **su** handle |
| `baud_rate = 115000` | `115200` |
| Usar `GPIOOn` sin `#include "gpio_mcu.h"` | incluirlo |
| Leer sensores o mandar UART dentro de la función del timer o tecla | eso va en la **tarea** |
| Mensaje sin `\r\n` | terminar siempre con `\r\n` |
| `%` en `sprintf` | `%%` |
| `%u` en `sprintf` (puede no compilar por `-Werror`) | `%d` |
| Variables que cambian teclas/UART sin `volatile` | `volatile bool On = false;` |
| Resta con offset que da negativo en `uint16_t` (da un número enorme) | Preguntar antes `if (mv > OFFSET)`, si no `= 0` |
| Encabezado Doxygen con "Template" y fecha de 2023 | nombre real, fecha del día, tu nombre |
| Falta la tabla `hardConn` | obligatoria |

---

## 11. Problemas al compilar y solución

| Síntoma | Solución |
|---|---|
| `xxx.h: No such file` | El `.h` no está en `drivers/devices/inc` |
| `undefined reference to 'funcion'` | El `.c` no está en `set(srcs ...)` del CMake de drivers (o está comentado con `#`) → agregar y *Full Clean* |
| `multiple definition of 'funcion'` | El driver está dos veces (drivers y `main`) → borrar el de `main` |
| Compila otro proyecto | *Pick a Workspace Folder* → `examen` |
| Se reinicia (Guru Meditation / stack overflow) | Subir stack a 4096; revisar orden `xTaskCreate` → `TimerStart` |
| No aparece nada en el monitor | Puerto COM equivocado; falta apretar tecla 1; mensajes sin `\r\n` |
| Caracteres raros en el monitor | Baud rate distinto (115200 en código y monitor) |
| El puerto está ocupado | Cerrar otro monitor abierto |
| Errores rojos de IntelliSense / `compilerPath` | No afectan la compilación |
| `cmake was not found` | `.vscode` copiada del template: reemplazarla por la de un proyecto que compila → *Developer: Reload Window* |
| Se repite `[0/39] Re-running CMake...`, `[0/40]`... sin fin | Cancelar; `set(PROJECT_VER "1.0")` en el CMakeLists de afuera; *Full Clean*; compilar |
| El log dice `App "otro_proyecto"` | Compila otra carpeta → *Pick a Workspace Folder* |
| `error: '/*' within comment` en un driver | Borrar el `/*` suelto arriba de la descripción del driver |
| `Build task failed` sin más datos | Pestaña **Problems**, o `Ctrl+F` en la terminal buscando `error:` |
| Primera compilación muy lenta | Normal (~750 archivos). Si el contador `[N/747]` sube, esperar |
| Aparece el *ESP-IDF Installation Manager* | Cerrarlo. No instalar ni actualizar nada antes del examen |

---

## 12. Referencia rápida

### Pines de la ESP-EDU

| En la placa | GPIO | Uso en código |
|---|---|---|
| LED verde (D1) | GPIO11 | `LED_1` |
| LED amarillo (D2) | GPIO10 | `LED_2` |
| LED rojo (D3) | GPIO5 | `LED_3` |
| Tecla 1 | GPIO4 | `SWITCH_1` |
| Tecla 2 | GPIO15 | `SWITCH_2` |
| Entradas analógicas | GPIO0 a GPIO3 | `CH0` a `CH3` |
| UART a la PC (USB) | GPIO16 / GPIO17 | `UART_PC` |
| UART del conector (Bluetooth) | GPIO18 / GPIO19 | `UART_CONNECTOR` |
| I2C | SCL GPIO7, SDA GPIO6 | |
| SPI (J2) | MISO 22, MOSI 21, SCLK 20, CS 19/18/9 | |

Pines digitales libres típicos para sensores/actuadores: GPIO_18, GPIO_19, GPIO_20,
GPIO_21, GPIO_22, GPIO_9 (si no usás SPI ni `UART_CONNECTOR`).

### Funciones de los drivers (confirmar con F12 en VS Code)

| Driver | Funciones |
|---|---|
| `led.h` | `LedsInit()`, `LedOn(LED_1)`, `LedOff(LED_1)`, `LedToggle(LED_1)`, `LedsOffAll()` |
| `switch.h` | `SwitchesInit()`, `SwitchActivInt(SWITCH_1, &func, NULL)`, `SwitchesRead()` |
| `timer_mcu.h` | `TimerInit(&cfg)`, `TimerStart(TIMER_A)`, `TimerStop(TIMER_A)` |
| `uart_mcu.h` | `UartInit(&cfg)`, `UartSendString(UART_PC, str)`, `UartItoa(num, 10)`, `UartReadByte(UART_PC, &byte)` |
| `analog_io_mcu.h` | `AnalogInputInit(&cfg)`, `AnalogInputReadSingle(CH1, &mv)`, `AnalogOutputInit()`, `AnalogOutputWrite(0..255)` |
| `gpio_mcu.h` | `GPIOInit(GPIO_x, GPIO_OUTPUT/GPIO_INPUT)`, `GPIOOn`, `GPIOOff`, `GPIORead`, `GPIOToggle` |
| `hc_sr04.h` | `HcSr04Init(GPIO_3, GPIO_2)`, `HcSr04ReadDistanceInCentimeters()` |
| `lcditse0803.h` | `LcdItsE0803Init()`, `LcdItsE0803Write(num)`, `LcdItsE0803Off()` |
| `dht11.h` | `dht11Init(GPIO_x)`, `dht11Read(&humedad, &temperatura)` → devuelve `true` si leyó bien (floats) |

### Tiempos en µs para los timers

| Tiempo | `.period` |
|---|---|
| 10 ms | `10000` |
| 100 ms | `100000` |
| 500 ms | `500000` |
| 1 s | `1000000` |
| 2 s | `2000000` |
| 5 s | `5000000` |
| Frecuencia f (Hz) | `1000000 / f` |

---

## 13. Funciones más usadas — machete

### 13.1 FreeRTOS

| Función | Dónde va | Qué hace |
|---|---|---|
| `TaskHandle_t Medir_task_handle = NULL;` | Global | "Nombre" de la tarea para poder notificarla |
| `xTaskCreate(&Medir_task, "Medir", 4096, NULL, 5, &Medir_task_handle);` | `app_main` | Crea la tarea: función, nombre, stack, parámetro, prioridad, handle |
| `vTaskNotifyGiveFromISR(Medir_task_handle, pdFALSE);` | Función del **timer** (ISR) | Despierta a la tarea |
| `ulTaskNotifyTake(pdTRUE, portMAX_DELAY);` | Primera línea dentro del `while` de la **tarea** | Bloquea la tarea hasta que llegue la notificación |
| `vTaskDelay(500 / portTICK_PERIOD_MS);` | Dentro de una tarea | Espera 500 ms (bloqueada, sin usar CPU) |
| `vTaskDelay(pdMS_TO_TICKS(500));` | Dentro de una tarea | Lo mismo, otra forma de escribirlo |

Reglas:
- En funciones de timer/tecla/UART (contexto de interrupción) solo funciones terminadas en **`FromISR`**. Nunca `vTaskDelay` ni `UartSendString` largos.
- `ulTaskNotifyTake` → tarea despertada por timer. `vTaskDelay` → tarea que se marca su propio ritmo (ej. buzzer intermitente).
- Toda tarea: `void Nombre_task(void *pvParameter) { while (true) { ... } }` y nunca termina.

### 13.2 Structs de configuración (copiar y completar)

```c
serial_config_t ControlarUart = {
    .port = UART_PC,            // o UART_CONNECTOR (Bluetooth)
    .baud_rate = 115200,
    .func_p = NULL,             // o LeerUart si hay que recibir caracteres
    .param_p = NULL
};
UartInit(&ControlarUart);

analog_input_config_t EntradaAnalogica = {
    .input = CH1,               // CH0 a CH3
    .mode = ADC_SINGLE,
    .func_p = NULL,
    .param_p = NULL,
    .sample_frec = 0
};
AnalogInputInit(&EntradaAnalogica);   // uno por canal si hay varios

timer_config_t timer_medir = {
    .timer = TIMER_A,           // TIMER_A, TIMER_B, TIMER_C
    .period = 1000000,          // en microsegundos
    .func_p = FuncTimerMedir,
    .param_p = NULL
};
TimerInit(&timer_medir);
TimerStart(timer_medir.timer);        // al final, después de xTaskCreate
```

### 13.3 Drivers (uso típico)

```c
LedsInit();               LedOn(LED_1);   LedOff(LED_1);   LedToggle(LED_1);   LedsOffAll();
SwitchesInit();           SwitchActivInt(SWITCH_1, &TeclaUno, NULL);
GPIOInit(GPIO_20, GPIO_OUTPUT);   GPIOOn(GPIO_20);   GPIOOff(GPIO_20);
GPIOInit(GPIO_19, GPIO_INPUT);    bool estado = GPIORead(GPIO_19);
AnalogInputReadSingle(CH1, &tension_mv);             // uint16_t, en mV
AnalogOutputInit();       AnalogOutputWrite(128);    // 0..255 (DAC por sigma-delta)
UartSendString(UART_PC, mensaje);
UartReadByte(UART_PC, &letra);                        // uint8_t, dentro de LeerUart
UartSendString(UART_PC, (char *)UartItoa(valor, 10)); // número sin sprintf
HcSr04Init(GPIO_3, GPIO_2);  distancia = HcSr04ReadDistanceInCentimeters();
dht11Init(GPIO_20);          dht11Read(&humedad, &temperatura);   // floats
LcdItsE0803Init();           LcdItsE0803Write(valor);   LcdItsE0803Off();
```

### 13.4 Tipos de datos

| Tipo | Rango | Uso |
|---|---|---|
| `bool` | `true` / `false` | Flags (`On`, `hold`, `riesgo`) |
| `uint8_t` | 0 a 255 | Caracter recibido por UART, contadores chicos |
| `uint16_t` | 0 a 65535 | mV del ADC, distancia, volumen, peso |
| `int16_t` / `int32_t` | con signo | Valores que pueden ser negativos (temperatura, aceleración) |
| `uint32_t` | 0 a ~4.000 millones | Multiplicaciones intermedias (`(uint32_t)mv * 500`) |
| `float` | decimales | Solo si hace falta (driver DHT11, π) |

---

## 14. Cálculos y límites típicos de los exámenes

### 14.1 Lineal desde 0 (0 V = 0, 3,3 V = MAX)

Ej. radiación: 0 V = 0 mR/h, 3,3 V = 100 mR/h.
```c
radiacion = (uint32_t)tension_mv * 100 / 3300;
```

### 14.2 Lineal con offset (0,5 V = 0, 3,3 V = MAX)

Ej. balanza del recuperatorio: 0,5 V = 0 g, 3,3 V = 500 g → rango útil 3300 − 500 = 2800 mV.
```c
#define OFFSET_MV   500
#define RANGO_MV    2800      // 3300 - 500
#define PESO_MAX_G  500

if (tension_mv > OFFSET_MV)
    peso = (uint32_t)(tension_mv - OFFSET_MV) * PESO_MAX_G / RANGO_MV;
else
    peso = 0;                 // evita que la resta dé negativa
```
Fórmula general: `valor = (mV − mV_min) × (MAX − MIN) / (mV_max − mV_min) + MIN`.

### 14.3 Rango que no arranca en 0 (puede dar negativo)

Ej. sensor de temperatura: 0 V = −20 ºC, 3,3 V = 80 ºC (rango 100 ºC).
```c
int16_t temperatura;
temperatura = -20 + (int32_t)tension_mv * 100 / 3300;
```

### 14.4 Otra tensión máxima (ej. 0–3 V)

Ej. pH (examen de irrigación): 0 V = pH 0, 3 V = pH 14.
```c
ph = (uint32_t)tension_mv * 14 / 3000;
```
Si el umbral tiene decimales (pH 6,7), trabajar ×10: `ph_x10 = (uint32_t)mv * 140 / 3000;` y comparar con 67.

### 14.5 Sensor centrado (acelerómetro)

Ej. 1,65 V = 0 g, sensibilidad 300 mV/g. Caída si la suma de los 3 ejes supera 4 g.
```c
float ax = ((float)mv_x - 1650) / 300;     // en g
float ay = ((float)mv_y - 1650) / 300;
float az = ((float)mv_z - 1650) / 300;
if (ax + ay + az > 4)
    UartSendString(UART_CONNECTOR, "Caída detectada\r\n");
```

### 14.6 Nivel de líquido con HC-SR04 arriba del recipiente

Ej. recuperatorio: sensor a 30 cm de la base, recipiente cilíndrico de 20 cm de diámetro.
1. Área de la base: A = π · r² = π · 10² ≈ **314 cm²**.
2. Altura del líquido: h = 30 − distancia.
3. Volumen: V = A · h (**1 cm³ = 1 ml**).
```c
if (distancia < ALTURA_SENSOR_CM)
    volumen = AREA_BASE_CM2 * (ALTURA_SENSOR_CM - distancia);
else
    volumen = 0;
```
Control de cuentas: 3000 ml / 314 cm² ≈ 9,5 cm (coincide con la altura del recipiente).
Si el recipiente es rectangular: A = largo × ancho.

### 14.7 Tipos de límites

| La consigna dice… | Código |
|---|---|
| "si supera X" | `if (valor > X)` |
| "si es menor a X" / "cae por debajo de X" | `if (valor < X)` |
| "entre A y B" (inclusive) | `if (valor >= A && valor <= B)` |
| "si se cumplen las dos condiciones" | `&&` (ej. humedad > 85 **y** temperatura entre 0 y 2) |
| "si se cumple alguna" | `\|\|` |
| "activar abajo de A y desactivar al llegar a B" (histéresis) | `if (v < A) On; else if (v >= B) Off;` |
| Bandas (ej. ciclista: > 500 cm verde, 300–500 amarillo, < 300 rojo) | `if (d > 500) ...; else if (d >= 300) ...; else ...;` (de mayor a menor) |
| "el X % de la capacidad" | `limite = CAPACIDAD * X / 100` |

### 14.8 Tiempos

| La consigna dice… | Código |
|---|---|
| "cada 2 segundos" | `.period = 2000000` |
| "a 50 Hz" / "50 muestras por segundo" | `.period = 1000000 / 50` (= 20000 µs) |
| "parpadear cada 0,5 s" | `vTaskDelay(500 / portTICK_PERIOD_MS)` + `GPIOToggle` / `LedToggle` |
| "informar cada 10 s y medir cada 2 s" | dos timers distintos, o uno de 2 s con un contador hasta 5 |
| Nyquist: "muestrear una señal de f Hz" | frecuencia de muestreo > 2·f |

---

## 15. Cómo asignar los GPIO

### 15.1 Qué es un GPIO y qué tipos de pines hay

Un **GPIO** es un pin del micro que el programa usa como **salida** (poner 0 V o 3,3 V)
o como **entrada** (leer si hay 0 o 1). En el código se nombran `GPIO_0` a `GPIO_23`.

En la ESP-EDU hay tres tipos de pines que te van a aparecer:

| Tipo | Se nombra en el código | Para qué |
|---|---|---|
| Digital (GPIO) | `GPIO_20` | Prender/apagar algo (válvula, buzzer, relé) o leer un 0/1 (sensor on/off) |
| Analógico (canal ADC) | `CH1` | Leer una tensión 0–3,3 V (balanza, sensor de radiación, potenciómetro) |
| De la placa | `LED_1`, `SWITCH_1` | LEDs y teclas que ya vienen en la placa: **no se eligen**, ya están asignados |

⚠️ `CH0`–`CH3` **son** los pines `GPIO_0`–`GPIO_3`. Si usás `CH1` para un sensor analógico,
no uses `GPIO_1` para otra cosa.

### 15.2 Qué pines están ocupados y cuáles quedan libres

| Pin | Ocupado por | ¿Lo puedo usar? |
|---|---|---|
| GPIO_0 a GPIO_3 | Canales analógicos CH0–CH3 | Sí, como analógico; o como digital si no usás ese canal |
| GPIO_2, GPIO_3 | Usados por el HC-SR04 en los ejemplos (TRIGGER, ECHO) | Solo si no hay HC-SR04 |
| GPIO_4, GPIO_15 | Teclas 1 y 2 | **No** |
| GPIO_5, GPIO_10, GPIO_11 | LEDs rojo, amarillo, verde | **No** |
| GPIO_6, GPIO_7 | I2C (SDA, SCL) | Sí, si no usás I2C |
| GPIO_16, GPIO_17 | UART_PC (USB a la PC) | **No** |
| GPIO_18, GPIO_19 | UART_CONNECTOR (Bluetooth) / CS de SPI | Sí, si no usás Bluetooth ni SPI |
| GPIO_20, GPIO_21, GPIO_22 | SPI (SCLK, MOSI, MISO) | Sí, si no usás SPI |
| GPIO_9 | CS3 de SPI | Sí, si no usás SPI |

**Regla práctica:** para actuadores y sensores digitales usar **GPIO_20, GPIO_21, GPIO_22,
GPIO_18, GPIO_19, GPIO_9**, en ese orden, salteando los que use otra cosa del ejercicio.

### 15.3 Darles nombre con `#define`

La consigna suele decir "un GPIO a elección". Elegís uno libre y le ponés un **nombre
que diga qué es**. Así el código se lee solo y, si tenés que cambiar el pin, lo cambiás
en un único lugar.

```c
/*==================[macros and definitions]=================================*/
#define GPIO_VALVULA      GPIO_20   // salida: electroválvula de agua (alto = abierta)
#define GPIO_ALIMENTADOR  GPIO_21   // salida: mecanismo de paso de alimento
#define GPIO_BUZZER       GPIO_22   // salida: buzzer de alarma
#define GPIO_SENSOR_SECO  GPIO_19   // entrada: sensor de humedad digital (1 = seco)
#define GPIO_DHT11        GPIO_18   // datos del DHT11 (lo maneja su driver)
#define CANAL_BALANZA     CH1       // entrada analógica de la balanza (GPIO_1)
```
⚠️ **Sin punto y coma** al final de un `#define`.

### 15.4 Configurarlos en `app_main`

Cada GPIO que manejás vos (no los de un driver) se configura una vez, antes de usarlo:

```c
GPIOInit(GPIO_VALVULA, GPIO_OUTPUT);      // configura el pin como SALIDA
GPIOOff(GPIO_VALVULA);                    // arranca apagado (válvula cerrada)

GPIOInit(GPIO_ALIMENTADOR, GPIO_OUTPUT);  // salida
GPIOOff(GPIO_ALIMENTADOR);                // arranca apagado

GPIOInit(GPIO_SENSOR_SECO, GPIO_INPUT);   // configura el pin como ENTRADA
```

Los pines que usa un **driver** se le pasan en su `Init` y el driver los configura solo:
```c
HcSr04Init(GPIO_3, GPIO_2);     // el driver configura ECHO como entrada y TRIGGER como salida
dht11Init(GPIO_DHT11);          // el driver maneja el pin de datos
```

Los canales analógicos se configuran con su struct (no con `GPIOInit`):
```c
analog_input_config_t EntradaBalanza = {
    .input = CANAL_BALANZA,     // CH1
    .mode = ADC_SINGLE,         // lectura de a una muestra
    .func_p = NULL,
    .param_p = NULL,
    .sample_frec = 0
};
AnalogInputInit(&EntradaBalanza);
```

### 15.5 Usarlos en las tareas

```c
GPIOOn(GPIO_VALVULA);                       // pone el pin en alto (3,3 V): abre la válvula
GPIOOff(GPIO_VALVULA);                      // pone el pin en bajo (0 V): cierra la válvula
bool seco = GPIORead(GPIO_SENSOR_SECO);     // lee la entrada: true = 1, false = 0
AnalogInputReadSingle(CANAL_BALANZA, &mv);  // lee la tensión del canal analógico en mV
```

### 15.6 Documentarlos en el Doxygen

**Todo** pin que elegiste va en la tabla `hardConn`, con el mismo GPIO que pusiste en el `#define`:
```c
 * |      Peripheral          |   ESP32        |
 * |:------------------------:|:---------------|
 * |  Electroválvula          |  GPIO_20       |
 * |  Mecanismo de alimento   |  GPIO_21       |
 * |  Balanza OUT             |  CH1 (GPIO_1)  |
 * |  Balanza VCC             |  3V3           |
 * |  Balanza GND             |  GND           |
 * |  HC-SR04 ECHO            |  GPIO_3        |
 * |  HC-SR04 TRIGGER         |  GPIO_2        |
 * |  HC-SR04 VCC             |  +5V           |
 * |  HC-SR04 GND             |  GND           |
```

### 15.7 Resumen en 4 pasos

1. **Elegir** un pin libre (tabla 15.2) según el tipo: digital → GPIO_20, 21…; analógico → CH1, CH2…
2. **Nombrarlo** con `#define NOMBRE GPIO_xx` (sin `;`).
3. **Configurarlo** en `app_main`: `GPIOInit(..., GPIO_OUTPUT/GPIO_INPUT)`, el `Init` del driver, o el struct del ADC.
4. **Documentarlo** en la tabla `hardConn`.