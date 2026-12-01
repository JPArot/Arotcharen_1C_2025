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
| Comandos por teclado ('O', 'H'…) | `.func_p` de la UART + `UartReadByte` |
| Umbral → LED | `bool riesgo_x` + función `ActualizarLeds()` |
| Buzzer / bomba / actuador | `GPIOInit(GPIO_x, GPIO_OUTPUT)` + `GPIOOn/GPIOOff` |

### Conversión lineal (regla de 3)

```c
valor = (uint32_t)mv * VALOR_MAX / 3300;              // si arranca en 0
valor = MIN + (uint32_t)mv * (MAX - MIN) / 3300;      // si no arranca en 0
```
El `(uint32_t)` evita que la multiplicación se desborde.

### Sensor con salida centrada (ej. acelerómetro 1,65 V = 0 g, 300 mV/g)

```c
aceleracion_g = ((float)mv - 1650) / 300;
```

---

## 4. Crear el proyecto

1. Explorador de Windows: copiar `firmware/projects/x_template` → `firmware/projects/examen`.
2. Borrar la carpeta `build` si vino copiada.
3. Renombrar `main/<template>.c` → `main/examen.c`.
4. `examen/CMakeLists.txt` → `project(examen)`.
5. `examen/main/CMakeLists.txt` → `SRCS "examen.c"`.
6. VS Code → **File → Add Folder to Workspace…** → `examen` → **File → Save Workspace**.
7. `Ctrl+Shift+P` → **ESP-IDF: Pick a Workspace Folder** → `examen`.
8. **Compilar el template vacío** (`Ctrl+E` `B`) para confirmar que todo está bien.
9. Primer commit (ver sección 9).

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

**Comandos por UART (tecla 'O' prende/apaga, 'H' hold):**
```c
void LeerUart(void *param)
{
    uint8_t letra;
    UartReadByte(UART_PC, &letra);
    switch (letra)
    {
        case 'O': On = !On;     break;
        case 'H': hold = !hold; break;
    }
}
// en la config de la UART:  .func_p = LeerUart,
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
| `dht11.h` | `dht11Init(GPIO_x)`, `dht11Read(&humedad, &temperatura)` (verificar) |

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
