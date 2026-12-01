# Guía de examen — Electrónica Programable (ESP-EDU / ESP32-C6)

> Abrí este archivo en VS Code y apretá **Ctrl + Shift + V** para verlo con formato.
> Complementa a `GUIA_GIT.md` (Git, proyecto nuevo, drivers y commits).

## Índice

1. [Cómo leer la consigna](#1-cómo-leer-la-consigna)
2. [Mapa de la placa ESP-EDU](#2-mapa-de-la-placa-esp-edu)
3. [Estructura de un programa de examen](#3-estructura-de-un-programa-de-examen)
4. [Piezas que se repiten (código comentado)](#4-piezas-que-se-repiten)
5. [Ejemplo resuelto 1: Examen 09/06/25 — Estación de monitoreo](#5-ejemplo-resuelto-1-examen-090625)
6. [Ejemplo resuelto 2: Recuperatorio 26/06/25 — Alimentador de mascotas](#6-ejemplo-resuelto-2-recuperatorio-260625)
7. [Errores encontrados en resoluciones anteriores](#7-errores-encontrados-en-resoluciones-anteriores)
8. [Checklist antes de entregar](#8-checklist-antes-de-entregar)
9. [Diccionario de funciones](#9-diccionario-de-funciones)
10. [Herramientas de lenguaje C](#10-herramientas-de-lenguaje-c)
11. [Funciones útiles listas para copiar](#11-funciones-útiles-listas-para-copiar)

---

## 1. Cómo leer la consigna

Todas las consignas mezclan las mismas piezas. Subrayá cada requisito y buscá su pieza en esta tabla:

| Si la consigna dice… | Usás | Driver / include | Sección |
| --- | --- | --- | --- |
| "cada X segundos", "tomar muestras cada…" | Timer + tarea con notificación | `timer_mcu.h` + FreeRTOS | 4.4 |
| "sensor analógico", "balanza", "0 V para… y 3,3 V para…" | Conversor AD + escala lineal | `analog_io_mcu.h` | 4.5 |
| "enviar por UART", "informar a la PC", "con el formato…" | UART envío + `snprintf` | `uart_mcu.h` | 4.6 |
| "mediante caracteres recibidos por UART", "'w' y 'f'" | UART recepción (callback) | `uart_mcu.h` | 4.7 |
| "tecla 1 / tecla 2", "mediante interrupciones" | Teclas con interrupción | `switch.h` | 4.3 |
| "led rojo / amarillo / verde de la placa" | LEDs | `led.h` | 4.1 |
| "electroválvula", "bomba", "poner en alto un GPIO" | GPIO de salida | `gpio_mcu.h` | 4.2 |
| "sensor HC-SR04", "ultrasonido", "nivel", "distancia" | HC-SR04 | `hc_sr04.h` | 4.8 |
| "cuenta con los siguientes drivers: X.c y X.h" | Driver externo | `X.h` | 4.9 y `GUIA_GIT.md` 7.2 |
| "encender / apagar el dispositivo" | Bandera `bool` | — | 4.10 |
| "se debe encender cuando baje de A y apagar al llegar a B" | Histéresis | — | 4.11 |
| "comentado con formato doxygen", "detalle de conexión" | Encabezado + `@brief` | — | 3 |
| "acelerómetro", "3 ejes", varias señales analógicas | Varios canales del AD | `analog_io_mcu.h` | 4.12 |
| "buzzer que suena cada X s", "titilar más rápido si…" | Tarea con períodos variables | `gpio_mcu.h` o `buzzer.h` | 4.13 |
| "controlar la velocidad / intensidad", "ciclo de trabajo" | PWM | `pwm_mcu.h` | 4.14 |
| "servo", "girar X grados", "barrera" | Servo SG90 | `servo_sg90.h` | 4.15 |
| "motor de continua", "puente H", "sentido de giro" | L293 | `l293.h` | 4.16 |
| "mostrar en el display / LCD" | Display LCD de 3 dígitos | `lcditse0803.h` | 4.17 |
| "enviar por bluetooth", "aplicación del celular" | BLE | `ble_mcu.h` | 4.18 |
| "esperar X ms" dentro de una función | Retardos | `delay_mcu.h` / `vTaskDelay` | 4.19 |
| "detener / reanudar la medición", "cambiar la frecuencia de muestreo" | Control del timer | `timer_mcu.h` | 4.20 |
| "promedio de N muestras", "filtrar", "suavizar" | Promedio o media móvil | — | 11.4 y 11.10 |
| "velocidad", "se acerca a X m/s" | Velocidad con dos distancias | — | 11.7 |
| "máximo registrado", "mínimo" | Máximo y mínimo | — | 11.6 |
| "ingresar el umbral por UART", "configurar desde la PC" | Número por UART | — | 11.8 |
| "estado seguro / precaución / peligro" | `enum` + `switch` | — | 11.9 |
| "tiempo que estuvo encendido" | Acumular tiempo | — | 11.16 |

---

## 2. Mapa de la placa ESP-EDU

Sacado de `gpio_mcu.h`, `led.h` y `switch.h` del repo.

| Elemento | Nombre en el código | GPIO |
| --- | --- | --- |
| LED verde | `LED_1` | GPIO_11 |
| LED amarillo | `LED_2` | GPIO_10 |
| LED rojo | `LED_3` | GPIO_5 |
| Tecla 1 | `SWITCH_1` | GPIO_4 |
| Tecla 2 | `SWITCH_2` | GPIO_15 |
| Entradas analógicas | `CH0`, `CH1`, `CH2`, `CH3` | GPIO_0, GPIO_1, GPIO_2, GPIO_3 |
| UART a la PC (cable USB) | `UART_PC` | GPIO_16 (TX), GPIO_17 (RX) |
| UART del conector J2 | `UART_CONNECTOR` | GPIO_18 (TX), GPIO_19 (RX) |

**GPIOs para conectar cosas tuyas** (actuadores, sensores digitales):

- Libres si no usás SPI: **GPIO_20, GPIO_21, GPIO_22, GPIO_23**. Son las opciones más seguras.
- HC-SR04: la convención de la cátedra es **echo = GPIO_3, trigger = GPIO_2** (en ese caso no uses CH2 ni CH3).
- **No usar**: GPIO_12 y GPIO_13 (USB), GPIO_14 (no existe), GPIO_16 y GPIO_17 (UART a la PC), ni los de LEDs y teclas.
- **Ojo:** el **display LCD** y el **driver L293** usan GPIO_9, GPIO_18, GPIO_19, GPIO_20, GPIO_21, GPIO_22 y GPIO_23. Si la consigna usa alguno de ellos, conectá el resto de tus cosas en otros GPIO (por ejemplo GPIO_6, GPIO_7 o GPIO_8, si no usás I2C ni la tira de LEDs).

---

## 3. Estructura de un programa de examen

Partí siempre de `x_template` (ver `GUIA_GIT.md`, sección 7.1). El `.c` se ordena en bloques; las tres primeras partes de `app_main` van **siempre en este orden**:

```c
/*! @mainpage Nombre del proyecto
 *
 * @section genDesc General Description
 * Qué hace el programa, en 3-5 líneas (resumen de la consigna).
 *
 * @section hardConn Hardware Connection
 * |  Periférico       |   ESP32   |
 * |:-----------------:|:----------|
 * | Sensor X - OUT    | CH1       |      <- TODO lo que se conecta
 * | Bomba             | GPIO_20   |
 *
 * @section changelog Changelog
 * |   Date     | Description            |
 * |:----------:|:-----------------------|
 * | dd/mm/aaaa | Creación del documento |
 *
 * @author Tu nombre
 */

/*==================[inclusions]=============================================*/
// stdio.h (snprintf), stdint.h, stdbool.h, FreeRTOS y los drivers que uses

/*==================[macros and definitions]=================================*/
// #define de períodos, GPIOs, canales y umbrales (¡sin ';' al final!)

/*==================[internal data definition]===============================*/
// TaskHandle_t de cada tarea, banderas bool, variables compartidas

/*==================[internal functions declaration]=========================*/
// 1. funciones auxiliares (conversiones, LEDs)
// 2. funciones de timer      -> solo notifican a una tarea
// 3. funciones de teclas/UART -> solo cambian banderas
// 4. tareas                  -> while(true) { esperar ; trabajar }

/*==================[external functions definition]==========================*/
void app_main(void)
{
    // 1) Inicializar periféricos (LEDs, teclas, GPIO, AD, UART, timers)
    // 2) Activar interrupciones de teclas
    // 3) Crear tareas            <- ANTES de arrancar los timers
    // 4) Arrancar timers
}
```

Cada función lleva su comentario Doxygen:

```c
/**
 * @brief Qué hace la función.
 * @param nombre Qué es el parámetro (o "No se usa").
 * @return Qué devuelve (si devuelve algo).
 */
```

---

## 4. Piezas que se repiten

### 4.1 LEDs

```c
#include "led.h"

LedsInit();           // una vez, en app_main

LedOn(LED_1);         // verde
LedOn(LED_2);         // amarillo
LedOn(LED_3);         // rojo
LedOff(LED_3);
LedToggle(LED_1);     // invierte el estado (para titilar)
LedsOffAll();         // apaga los tres
```

### 4.2 GPIO de salida (bomba, válvula, buzzer) y de entrada digital

```c
#include "gpio_mcu.h"

#define GPIO_BOMBA  GPIO_20            // sin ';' al final

GPIOInit(GPIO_BOMBA, GPIO_OUTPUT);     // una vez, en app_main (¡no olvidarlo!)
GPIOOn(GPIO_BOMBA);                    // "poner en alto"
GPIOOff(GPIO_BOMBA);                   // "poner en bajo"

GPIOInit(GPIO_22, GPIO_INPUT);         // entrada digital (ej. sensor de humedad on/off)
bool estado = GPIORead(GPIO_22);       // true = alto, false = bajo
```

### 4.3 Teclas

**Por interrupción** (cuando la consigna dice "mediante interrupciones"; es lo más usado):

```c
#include "switch.h"

/** @brief Se ejecuta al apretar la tecla 1. @param param No se usa. */
void Tecla1(void *param)
{
    sistema_encendido = true;          // SOLO cambiar banderas acá:
}                                      // nada de UART, vTaskDelay ni cálculos

// en app_main:
SwitchesInit();
SwitchActivInt(SWITCH_1, Tecla1, NULL);   // nombre de la función SIN paréntesis
SwitchActivInt(SWITCH_2, Tecla2, NULL);
```

Para que una misma tecla **inicie y detenga**: `bandera = !bandera;`

**Por lectura** (alternativa, dentro de una tarea que se repite):

```c
uint8_t teclas = SwitchesRead();
if (teclas & SWITCH_1) { /* tecla 1 apretada */ }
if (teclas & SWITCH_2) { /* tecla 2 apretada */ }
```

### 4.4 Timers + tareas (el patrón de la cátedra)

Es el corazón de casi todos los exámenes. Un **timer** cuenta el tiempo y, cada vez que vence, **despierta a una tarea** que hace el trabajo.

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "timer_mcu.h"

#define PERIODO_MEDICION_US  1000000      // ¡en MICROsegundos! 1 s = 1.000.000 us

TaskHandle_t medir_task_handle = NULL;    // "nombre" de la tarea, para notificarla

/** @brief Función del timer: despierta a la tarea de medición. @param param No se usa. */
void FuncTimerMedir(void *param)
{
    vTaskNotifyGiveFromISR(medir_task_handle, pdFALSE);   // la versión FromISR
}

/** @brief Tarea de medición. @param pvParameter No se usa. */
static void TareaMedir(void *pvParameter)
{
    while (true) {                                  // las tareas NUNCA terminan
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);    // duerme hasta que avise el timer
        // ... medir, decidir, enviar ...
    }
}

void app_main(void)
{
    timer_config_t timer_medir = {
        .timer = TIMER_A,                   // TIMER_A, TIMER_B o TIMER_C: uno distinto por timer
        .period = PERIODO_MEDICION_US,
        .func_p = FuncTimerMedir,           // sin paréntesis
        .param_p = NULL
    };
    TimerInit(&timer_medir);

    xTaskCreate(&TareaMedir, "Medir", 4096, NULL, 5, &medir_task_handle);  // 1º crear tarea
    TimerStart(timer_medir.timer);                                          // 2º arrancar timer
}
```

Puntos clave:

- **Período en microsegundos**: 1 s = `1000000`, 5 s = `5000000`, 500 ms = `500000`.
- **Hay solo 3 timers** (`TIMER_A`, `TIMER_B`, `TIMER_C`). Si necesitás más períodos, usá un timer con el período más chico y contá en la tarea:

  ```c
  // timer cada 1 s; esta tarea trabaja cada 5 s
  static void TareaCada5s(void *pvParameter)
  {
      uint8_t contador = 0;
      while (true) {
          ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
          contador++;
          if (contador >= 5) {
              contador = 0;
              // ... trabajo cada 5 s ...
          }
      }
  }
  ```

- Un mismo timer puede despertar a **dos tareas** si tienen el mismo período: dos `vTaskNotifyGiveFromISR` en la misma función.
- Tamaño de pila (`4096`): con 512 alcanza solo para tareas mínimas; si usás `snprintf` o UART, poné **4096**.

**Alternativa más simple: tarea con `vTaskDelay`** (la cátedra la muestra en `2_blinking_tasks`). Sirve, pero el período no es exacto. Si la consigna habla de timers o de muestreo preciso, usá el patrón con timer.

```c
static void TareaInforme(void *pvParameter)
{
    while (true) {
        // ... trabajo ...
        vTaskDelay(10000 / portTICK_PERIOD_MS);    // en MILIsegundos, DENTRO del while
    }
}
```

### 4.5 Conversor AD + escala lineal

```c
#include "analog_io_mcu.h"

analog_input_config_t config_adc = {
    .input = CH1,              // UN canal por estructura
    .mode = ADC_SINGLE,        // lectura simple
    .func_p = NULL,
    .param_p = NULL,
    .sample_frec = 0
};
AnalogInputInit(&config_adc);  // si usás 2 canales: 2 estructuras y 2 AnalogInputInit

uint16_t lectura;                        // ¡uint16_t!, no float
AnalogInputReadSingle(CH1, &lectura);
```

> **Ojo con la unidad.** El `.h` dice que devuelve mV, pero el código actual del driver devuelve el **valor crudo** (0 a 4095, 12 bits). Usá esta función para trabajar siempre en mV, y probala una vez con la placa: con 3,3 V en la entrada tiene que dar unos 3300.

```c
/**
 * @brief Convierte la lectura del conversor AD a milivoltios.
 * @param canal Canal del conversor AD.
 * @return Tensión en mV (0 a 3300).
 */
uint16_t LeerMilivoltios(adc_ch_t canal)
{
    uint16_t lectura = 0;
    AnalogInputReadSingle(canal, &lectura);
    return (uint32_t)lectura * 3300 / 4095;   // si ya diera mV: return lectura;
}
```

**Fórmula general de la escala lineal** (recta que pasa por dos puntos):

```
valor = (mV - mV_min) * (valor_max - valor_min) / (mV_max - mV_min) + valor_min
```

| Consigna | mV_min → valor_min | mV_max → valor_max | Código |
| --- | --- | --- | --- |
| Radiación: 0 V = 0 mR/h, 3,3 V = 100 mR/h | 0 → 0 | 3300 → 100 | `rad = mV * 100 / 3300;` |
| Balanza: 0,5 V = 0 g, 3,3 V = 500 g (offset) | 500 → 0 | 3300 → 500 | `g = (mV - 500) * 500 / 2800;` (si mV < 500, g = 0) |
| pH: 0 V = 0, 3 V = 14 | 0 → 0 | 3000 → 14 | `ph = mV * 14.0 / 3000;` (float, por los decimales) |

Reglas para no equivocarse:
- **Multiplicá primero y dividí al final**: `mV * 100 / 3300`, nunca `mV * (100 / 3300)` (eso da 0 en enteros).
- Si el resultado tiene decimales que importan (pH), usá `float` y escribí los números con punto: `14.0`.
- Si hay offset, controlá que `mV - offset` no dé negativo.

### 4.6 UART: enviar mensajes con formato

```c
#include <stdio.h>
#include "uart_mcu.h"

serial_config_t config_uart = {
    .port = UART_PC,          // la que va a la PC por el cable USB
    .baud_rate = 115200,
    .func_p = UART_NO_INT,    // UART_NO_INT si no recibís datos (ver 4.7 si recibís)
    .param_p = NULL
};
UartInit(&config_uart);
```

**Forma recomendada: `snprintf`** (arma el texto completo como `printf`):

```c
char mensaje[80];
snprintf(mensaje, sizeof(mensaje),
         "Temperatura: %dºC - Húmedad: %d%%\r\n",     // %% para escribir '%'
         (int)temperatura, (int)humedad);
UartSendString(UART_PC, mensaje);
```

| Formato | Para |
| --- | --- |
| `%d` | entero (pasale `(int)variable`) |
| `%.1f` | float con 1 decimal |
| `%s` | texto |
| `%%` | el símbolo % |
| `\r\n` | salto de línea al final de cada mensaje |

**Forma de la cátedra: `UartItoa`** (solo enteros positivos, sin decimales):

```c
UartSendString(UART_PC, "Radiación ");
UartSendString(UART_PC, (char *)UartItoa(radiacion, 10));   // número -> texto, base 10
UartSendString(UART_PC, "mR/h\r\n");
```

- `UartSendString` es para textos; `UartSendByte` es para **un solo** carácter.
- Para ver los mensajes: en VS Code, el botón **Monitor Device** de ESP-IDF, a 115200 baudios.

### 4.7 UART: recibir comandos (ej. 'w', 'f')

```c
/**
 * @brief Se ejecuta cada vez que llega un dato por UART.
 * @param param No se usa.
 */
void RecibirUart(void *param)
{
    uint8_t caracter;
    UartReadByte(UART_PC, &caracter);
    if (caracter == 'w') {
        agua_habilitada = !agua_habilitada;
    } else if (caracter == 'f') {
        alimento_habilitado = !alimento_habilitado;
    }
}

serial_config_t config_uart = {
    .port = UART_PC,
    .baud_rate = 115200,
    .func_p = RecibirUart,    // nombre de la función, SIN paréntesis
    .param_p = NULL
};
```

### 4.8 Sensor de ultrasonido HC-SR04

```c
#include "hc_sr04.h"

HcSr04Init(GPIO_3, GPIO_2);                         // (ECHO, TRIGGER) — en ese orden
uint16_t distancia = HcSr04ReadDistanceInCentimeters();
```

Cálculo típico de **volumen en un recipiente cilíndrico** con el sensor arriba:

```c
// sensor a 30 cm de la base, recipiente de 20 cm de diámetro (radio 10 cm)
// área = pi * r^2 = 3,14 * 10 * 10 = 314 cm2 ; 1 cm3 = 1 ml
int16_t altura_agua = 30 - distancia;               // lo que NO es aire es agua
if (altura_agua < 0) altura_agua = 0;
uint16_t volumen_ml = altura_agua * 314;
```

### 4.9 Driver externo que te dan (ej. DHT11)

1. Copiar `dht11.h` a `firmware/drivers/devices/inc/` y `dht11.c` a `firmware/drivers/devices/src/`.
2. Agregar `"devices/src/dht11.c"` en `set(srcs ...)` de `firmware/drivers/CMakeLists.txt`.
3. `#include "dht11.h"` y usar sus funciones. **Abrí el `.h` para ver cómo se llaman.** El DHT11 que usaste en la cursada tenía:

```c
#include "dht11.h"

dht11Init(GPIO_20);                       // en app_main: GPIO donde va el pin DATA

float humedad, temperatura;
dht11Read(&humedad, &temperatura);        // en la tarea: devuelve true si leyó bien
```

### 4.10 Encender / apagar el sistema

Una bandera global que las teclas cambian y las tareas consultan:

```c
volatile bool sistema_encendido = false;   // volatile: la cambia una interrupción

void Tecla1(void *param) { sistema_encendido = true;  }
void Tecla2(void *param) { sistema_encendido = false; }

// dentro de cada tarea, después de ulTaskNotifyTake:
if (sistema_encendido) {
    // medir, enviar, encender LEDs
} else {
    LedsOffAll();              // "apagar todas las notificaciones"
    GPIOOff(GPIO_BOMBA);       // apagar actuadores
}
```

### 4.11 Histéresis ("activar debajo de A, desactivar al llegar a B")

```c
if (agua_ml < 500) {
    GPIOOn(GPIO_VALVULA);          // por debajo del mínimo: abrir
} else if (agua_ml >= 2500) {
    GPIOOff(GPIO_VALVULA);         // al llegar al máximo: cerrar
}
// entre 500 y 2500: NO tocar nada (mantiene el estado anterior)
```

Usá `<`, `>=`: **nunca `==`** con mediciones (es casi imposible que dé justo 2500).

### 4.12 Varios canales analógicos (ej. acelerómetro de 3 ejes)

Una estructura y un `AnalogInputInit` **por canal**; después se lee cada uno por separado.

```c
analog_input_config_t eje_x = {.input = CH0, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0};
analog_input_config_t eje_y = {.input = CH1, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0};
analog_input_config_t eje_z = {.input = CH2, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0};
AnalogInputInit(&eje_x);
AnalogInputInit(&eje_y);
AnalogInputInit(&eje_z);
```

Ejemplo con un acelerómetro típico de examen (**1,65 V = 0 g** y **0,3 V por g**). Como en 0 g la salida no es 0 V, el resultado puede ser **negativo**: usá `int16_t`, no `uint16_t`.

```c
#include <stdlib.h>   // abs()

/**
 * @brief Lee los 3 ejes cada 10 ms y avisa si la suma supera 4 g (caída).
 * @param pvParameter No se usa.
 */
static void TareaAcelerometro(void *pvParameter)
{
    int16_t g_x, g_y, g_z;    // en DÉCIMAS de g (15 = 1,5 g), para no usar float
    int16_t g_total;

    while (true) {
        // g = (mV - 1650) / 300   -> x10 para tener décimas
        g_x = ((int16_t)LeerMilivoltios(CH0) - 1650) * 10 / 300;
        g_y = ((int16_t)LeerMilivoltios(CH1) - 1650) * 10 / 300;
        g_z = ((int16_t)LeerMilivoltios(CH2) - 1650) * 10 / 300;

        g_total = abs(g_x) + abs(g_y) + abs(g_z);   // abs = valor absoluto
        if (g_total > 40) {                         // 40 décimas = 4 g
            UartSendString(UART_PC, "Caída detectada\r\n");
        }
        vTaskDelay(10 / portTICK_PERIOD_MS);        // cada 10 ms
    }
}
```

> Si la consigna dice "suma de las aceleraciones" sin valor absoluto, sacá los `abs()`. Leé bien qué pide.

### 4.13 Buzzer o titilado con período que depende de un estado

Ejemplo: "el buzzer suena cada 1 s en precaución y cada 0,5 s en peligro". Lo más claro es **una tarea propia con `vTaskDelay`**, que lee una variable de estado:

```c
#define GPIO_BUZZER  GPIO_22

/** @brief 0 = seguro, 1 = precaución, 2 = peligro. La cambia la tarea que mide. */
volatile uint8_t estado_seguridad = 0;

/**
 * @brief Hace sonar el buzzer más o menos seguido según el estado.
 * @param pvParameter No se usa.
 */
static void TareaBuzzer(void *pvParameter)
{
    while (true) {
        if (estado_seguridad == 1) {                 // precaución: 1 pitido por segundo
            GPIOOn(GPIO_BUZZER);
            vTaskDelay(100 / portTICK_PERIOD_MS);    // pitido de 100 ms
            GPIOOff(GPIO_BUZZER);
            vTaskDelay(900 / portTICK_PERIOD_MS);    // 100 + 900 = 1000 ms
        } else if (estado_seguridad == 2) {          // peligro: cada 0,5 s
            GPIOOn(GPIO_BUZZER);
            vTaskDelay(100 / portTICK_PERIOD_MS);
            GPIOOff(GPIO_BUZZER);
            vTaskDelay(400 / portTICK_PERIOD_MS);    // 100 + 400 = 500 ms
        } else {                                     // seguro: silencio
            GPIOOff(GPIO_BUZZER);
            vTaskDelay(100 / portTICK_PERIOD_MS);    // ¡siempre un delay! si no, la tarea bloquea el micro
        }
    }
}
// en app_main: GPIOInit(GPIO_BUZZER, GPIO_OUTPUT);
//              xTaskCreate(&TareaBuzzer, "Buzzer", 2048, NULL, 5, NULL);
```

Esto sirve para un **buzzer activo** (suena solo al darle tensión) y también para hacer **titilar un LED** cambiando `GPIOOn/Off` por `LedOn/Off`.

**Buzzer pasivo con tonos** (driver `buzzer.h`; hay que descomentar `"devices/src/buzzer.c"` en `drivers/CMakeLists.txt`. Usa `PWM_3`):

```c
#include "buzzer.h"

BuzzerInit(GPIO_22);            // en app_main
BuzzerPlayTone(1000, 200);      // tono de 1000 Hz durante 200 ms (espera hasta terminar)
BuzzerSetFrec(2000);            // cambia la frecuencia
BuzzerOn();                     // suena hasta que...
BuzzerOff();                    // ...se apaga
```

### 4.14 PWM (velocidad de un motor, intensidad de un LED)

PWM = una señal cuadrada en la que se elige qué **porcentaje del tiempo** está en alto (*ciclo de trabajo*). Ya está activado en `drivers/CMakeLists.txt`. Hay 4 salidas: `PWM_0` a `PWM_3`.

```c
#include "pwm_mcu.h"

PWMInit(PWM_0, GPIO_23, 1000);      // salida PWM_0 en el GPIO_23, a 1000 Hz
PWMSetDutyCycle(PWM_0, 75);         // 75 % del tiempo en alto (0 a 100)
PWMOn(PWM_0);                       // arranca la señal
PWMOff(PWM_0);                      // la detiene
```

Combinado con el AD, por ejemplo "la velocidad del motor depende del potenciómetro":

```c
uint8_t duty = (uint32_t)LeerMilivoltios(CH1) * 100 / 3300;   // 0-3300 mV -> 0-100 %
PWMSetDutyCycle(PWM_0, duty);
```

### 4.15 Servo SG90

Hay que descomentar `"devices/src/servo_sg90.c"` en `drivers/CMakeLists.txt` (usa el PWM, que ya está activo).

```c
#include "servo_sg90.h"

ServoInit(SERVO_0, GPIO_23);    // SERVO_0 usa la salida PWM_0
ServoMove(SERVO_0, 90);         // ángulo de -90 a 90 grados
ServoMove(SERVO_0, -90);
ServoMove(SERVO_0, 0);          // centro
```

### 4.16 Motor de continua con el L293 (puente H)

Ya está activado. Usa GPIO_9, GPIO_18 a GPIO_22 y las salidas `PWM_0` y `PWM_1`.

```c
#include "l293.h"

L293Init();                     // en app_main
L293SetSpeed(MOTOR_1, 80);      // de -100 a 100: el signo da el sentido de giro
L293SetSpeed(MOTOR_1, -50);     // al revés, a media velocidad
L293SetSpeed(MOTOR_1, 0);       // detenido
```

### 4.17 Display LCD de 3 dígitos (placa LCD de la cátedra)

Ya está activado. Es el mismo display de la Guía 1 (ejercicio 6): usa GPIO_20 a GPIO_23 (datos) y GPIO_19, GPIO_18, GPIO_9 (selección de dígito).

```c
#include "lcditse0803.h"

LcdItsE0803Init();              // en app_main
LcdItsE0803Write(123);          // muestra un número de 0 a 999 (devuelve false si es mayor)
LcdItsE0803Off();               // apaga el display
```

### 4.18 Bluetooth (BLE)

Requiere **tres** cosas (si falta una, no compila o no conecta):

1. En `drivers/CMakeLists.txt`: descomentar `"microcontroller/src/ble_mcu.c"` y, en `PRIV_REQUIRES`, `nvs_flash bt`.
2. En el proyecto, habilitar Bluetooth en el **menuconfig** (engranaje ⚙ al lado de `esp32c6`): *Component config → Bluetooth* → activar **Bluetooth** y elegir **Bluedroid** como host. Guardar.
3. Recordar que con `ble_mcu.c` activado, **los proyectos sin Bluetooth dejan de compilar**: volvé a comentarlo cuando cambies de proyecto.

```c
#include "ble_mcu.h"

/**
 * @brief Se llama cuando llegan datos por Bluetooth.
 * @param datos Bytes recibidos.
 * @param largo Cantidad de bytes.
 */
void RecibirBle(uint8_t *datos, uint8_t largo)
{
    if (datos[0] == 'a') {
        LedOn(LED_1);
    }
}

// en app_main:
ble_config_t config_ble = {
    .device_name = "ESP_EDU_JP",    // nombre que ves en el celular
    .func_p = RecibirBle            // o BLE_NO_INT si no recibís nada
};
BleInit(&config_ble);

// para enviar (igual que la UART):
if (BleStatus() == BLE_CONNECTED) {
    BleSendString("Peligro, vehículo cerca\r\n");
}
```

> Si la consigna dice "enviar por bluetooth" pero el examen se corrige mirando la PC, preguntale al docente si alcanza con la UART. En resoluciones anteriores se usó `UART_PC` en su lugar.

### 4.19 Retardos

| Función | Cuándo usarla |
| --- | --- |
| `vTaskDelay(500 / portTICK_PERIOD_MS)` | **Dentro de tareas.** Duerme la tarea y deja trabajar a las otras. Es la que hay que usar casi siempre. |
| `DelayMs(500)`, `DelaySec(1)`, `DelayUs(10)` | Espera "activa": el procesador queda ocupado. Solo para esperas muy cortas en drivers (ej. pulsos de µs). |

Nunca uses ninguno de los dos dentro de una interrupción (teclas o timers).

### 4.20 Controlar el timer en marcha

```c
TimerStop(TIMER_A);                     // deja de generar interrupciones (pausar la medición)
TimerStart(TIMER_A);                    // las reanuda
TimerReset(TIMER_A);                    // vuelve la cuenta a cero
TimerUpdatePeriod(TIMER_A, 500000);     // cambia el período en marcha (en us)
```

Ejemplo de uso: "la tecla 1 duplica la frecuencia de muestreo" → `TimerUpdatePeriod(TIMER_A, periodo / 2)`. Como las interrupciones de teclas deben ser cortas, lo prolijo es que la tecla cambie una bandera y la tarea llame a `TimerUpdatePeriod`.

---

## 5. Ejemplo resuelto 1: Examen 09/06/25

**Consigna resumida:** DHT11 cada 1 s (riesgo de nevada si humedad > 85 % y temperatura entre 0 y 2 ºC → LED rojo); radiación analógica cada 5 s (0–3,3 V = 0–100 mR/h; > 40 mR/h → LED amarillo); sin riesgos → LED verde; mensajes por UART; tecla 1 enciende y tecla 2 apaga. Driver DHT11 provisto.

**Piezas usadas:** 4.1 LEDs · 4.3 teclas · 4.4 dos timers (A = 1 s, B = 5 s) · 4.5 AD · 4.6 UART · 4.9 DHT11 · 4.10 encendido.

**Pasos de Git/proyecto:** crear `examen` desde `x_template`, agregar el driver DHT11 y hacer dos commits (drivers y proyecto): `GUIA_GIT.md`, sección 7.

```c
/*! @mainpage Estación de monitoreo ambiental (Examen 09/06/25)
 *
 * @section genDesc General Description
 *
 * Estación que mide temperatura y humedad (DHT11) cada 1 s y radiación
 * (sensor analógico) cada 5 s. Envía las mediciones por UART a la PC.
 * - Riesgo de nevada (humedad > 85 % y temperatura entre 0 y 2 ºC): LED rojo.
 * - Radiación elevada (> 40 mR/h): LED amarillo.
 * - Sin riesgos: LED verde.
 * La tecla 1 enciende el sistema y la tecla 2 lo apaga.
 *
 * @section hardConn Hardware Connection
 *
 * |  Periférico           |   ESP32 / ESP-EDU   |
 * |:---------------------:|:--------------------|
 * | DHT11 - DATA          | GPIO_20             |
 * | DHT11 - VCC           | 3V3                 |
 * | DHT11 - GND           | GND                 |
 * | Sensor radiación - OUT| CH1 (GPIO_1)        |
 * | Sensor radiación - GND| GND                 |
 *
 * @section changelog Changelog
 *
 * |   Date     | Description                                    |
 * |:----------:|:-----------------------------------------------|
 * | 09/06/2025 | Creación del documento                         |
 *
 * @author Jean Pierre Arotcharen
 *
 */

/*==================[inclusions]=============================================*/
#include <stdio.h>               /* snprintf: armar mensajes con formato */
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"   /* sistema operativo (tareas)          */
#include "freertos/task.h"
#include "led.h"                 /* LEDs de la placa                    */
#include "switch.h"              /* teclas de la placa                  */
#include "timer_mcu.h"           /* timers (marcan cada cuánto medir)   */
#include "uart_mcu.h"            /* puerto serie hacia la PC            */
#include "analog_io_mcu.h"       /* conversor AD                        */
#include "dht11.h"               /* driver que da la consigna           */

/*==================[macros and definitions]=================================*/
/** @brief Período de medición de temperatura y humedad (en us: 1 s) */
#define PERIODO_DHT_US          1000000
/** @brief Período de medición de radiación (en us: 5 s) */
#define PERIODO_RADIACION_US    5000000
/** @brief GPIO donde se conecta la salida de datos del DHT11 */
#define GPIO_DHT11              GPIO_20
/** @brief Canal del conversor AD donde se conecta el sensor de radiación */
#define CANAL_RADIACION         CH1
/** @brief Umbral de radiación elevada (mR/h) */
#define UMBRAL_RADIACION        40

/*==================[internal data definition]===============================*/
/** @brief Handle de la tarea que mide temperatura y humedad */
TaskHandle_t tarea_dht_handle = NULL;
/** @brief Handle de la tarea que mide radiación */
TaskHandle_t tarea_radiacion_handle = NULL;

/** @brief true = sistema encendido (tecla 1), false = apagado (tecla 2) */
volatile bool sistema_encendido = false;
/** @brief true si hay riesgo de nevada */
volatile bool riesgo_nevada = false;
/** @brief true si la radiación supera el umbral */
volatile bool radiacion_elevada = false;

/*==================[internal functions declaration]=========================*/

/**
 * @brief Convierte la lectura del conversor AD a milivoltios.
 * @param canal Canal del conversor AD (CH0 a CH3).
 * @return Tensión leída en mV (0 a 3300).
 */
uint16_t LeerMilivoltios(adc_ch_t canal)
{
    uint16_t lectura = 0;
    AnalogInputReadSingle(canal, &lectura);
    /* El driver devuelve el valor crudo (0 a 4095, 12 bits).
       Se escala a 0 - 3300 mV. Si al probar ves que ya devuelve mV,
       reemplazá esta línea por: return lectura; */
    return (uint32_t)lectura * 3300 / 4095;
}

/**
 * @brief Enciende el LED que corresponde según los riesgos detectados.
 *        Rojo = nevada, amarillo = radiación, verde = sin riesgos.
 */
void ActualizarLeds(void)
{
    LedsOffAll();
    if (riesgo_nevada) {
        LedOn(LED_3);                 /* LED_3 = rojo */
    }
    if (radiacion_elevada) {
        LedOn(LED_2);                 /* LED_2 = amarillo */
    }
    if (!riesgo_nevada && !radiacion_elevada) {
        LedOn(LED_1);                 /* LED_1 = verde */
    }
}

/**
 * @brief Función del timer A: cada 1 s despierta a la tarea del DHT11.
 * @param param No se usa.
 */
void FuncTimerDht(void *param)
{
    vTaskNotifyGiveFromISR(tarea_dht_handle, pdFALSE);
}

/**
 * @brief Función del timer B: cada 5 s despierta a la tarea de radiación.
 * @param param No se usa.
 */
void FuncTimerRadiacion(void *param)
{
    vTaskNotifyGiveFromISR(tarea_radiacion_handle, pdFALSE);
}

/**
 * @brief Interrupción de la tecla 1: enciende el sistema.
 * @param param No se usa.
 */
void Tecla1Encender(void *param)
{
    sistema_encendido = true;
}

/**
 * @brief Interrupción de la tecla 2: apaga el sistema.
 * @param param No se usa.
 */
void Tecla2Apagar(void *param)
{
    sistema_encendido = false;
}

/**
 * @brief Tarea que mide temperatura y humedad, detecta riesgo de nevada
 *        y envía el resultado por UART. Se ejecuta cada 1 s.
 * @param pvParameter No se usa.
 */
static void TareaDht(void *pvParameter)
{
    float humedad = 0;
    float temperatura = 0;
    char mensaje[80];

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* espera al timer A */

        if (sistema_encendido) {
            dht11Read(&humedad, &temperatura);

            riesgo_nevada = (humedad > 85) && (temperatura >= 0) && (temperatura <= 2);

            if (riesgo_nevada) {
                snprintf(mensaje, sizeof(mensaje),
                         "Temperatura: %dºC - Húmedad: %d%% - RIESGO DE NEVADA\r\n",
                         (int)temperatura, (int)humedad);
            } else {
                snprintf(mensaje, sizeof(mensaje),
                         "Temperatura: %dºC - Húmedad: %d%%\r\n",
                         (int)temperatura, (int)humedad);
            }
            UartSendString(UART_PC, mensaje);
            ActualizarLeds();
        } else {
            riesgo_nevada = false;
            LedsOffAll();                          /* apagado: sin avisos */
        }
    }
}

/**
 * @brief Tarea que mide la radiación, detecta si es elevada y envía el
 *        resultado por UART. Se ejecuta cada 5 s.
 * @param pvParameter No se usa.
 */
static void TareaRadiacion(void *pvParameter)
{
    uint16_t milivoltios = 0;
    uint16_t radiacion = 0;
    char mensaje[60];

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* espera al timer B */

        if (sistema_encendido) {
            milivoltios = LeerMilivoltios(CANAL_RADIACION);
            /* Escala lineal: 0 mV -> 0 mR/h ; 3300 mV -> 100 mR/h */
            radiacion = (uint32_t)milivoltios * 100 / 3300;

            radiacion_elevada = (radiacion > UMBRAL_RADIACION);

            if (radiacion_elevada) {
                snprintf(mensaje, sizeof(mensaje),
                         "Radiación %dmR/h - RADIACIÓN ELEVADA\r\n", (int)radiacion);
            } else {
                snprintf(mensaje, sizeof(mensaje), "Radiación %dmR/h\r\n", (int)radiacion);
            }
            UartSendString(UART_PC, mensaje);
            ActualizarLeds();
        } else {
            radiacion_elevada = false;
            LedsOffAll();
        }
    }
}

/*==================[external functions definition]==========================*/
void app_main(void)
{
    /* 1) Inicializar periféricos */
    LedsInit();
    SwitchesInit();
    dht11Init(GPIO_DHT11);

    analog_input_config_t config_adc = {
        .input = CANAL_RADIACION,
        .mode = ADC_SINGLE,
        .func_p = NULL,
        .param_p = NULL,
        .sample_frec = 0
    };
    AnalogInputInit(&config_adc);

    serial_config_t config_uart = {
        .port = UART_PC,
        .baud_rate = 115200,
        .func_p = UART_NO_INT,          /* no se reciben datos */
        .param_p = NULL
    };
    UartInit(&config_uart);

    timer_config_t timer_dht = {
        .timer = TIMER_A,
        .period = PERIODO_DHT_US,
        .func_p = FuncTimerDht,
        .param_p = NULL
    };
    TimerInit(&timer_dht);

    timer_config_t timer_radiacion = {
        .timer = TIMER_B,               /* otro timer: cada uno el suyo */
        .period = PERIODO_RADIACION_US,
        .func_p = FuncTimerRadiacion,
        .param_p = NULL
    };
    TimerInit(&timer_radiacion);

    /* 2) Teclas por interrupción */
    SwitchActivInt(SWITCH_1, Tecla1Encender, NULL);
    SwitchActivInt(SWITCH_2, Tecla2Apagar, NULL);

    /* 3) Crear tareas (antes de arrancar los timers) */
    xTaskCreate(&TareaDht, "DHT11", 4096, NULL, 5, &tarea_dht_handle);
    xTaskCreate(&TareaRadiacion, "Radiacion", 4096, NULL, 5, &tarea_radiacion_handle);

    /* 4) Arrancar timers */
    TimerStart(timer_dht.timer);
    TimerStart(timer_radiacion.timer);
}
/*==================[end of file]============================================*/
```

---

## 6. Ejemplo resuelto 2: Recuperatorio 26/06/25

**Consigna resumida:** agua con HC-SR04 a 30 cm de la base, cada 2 s, recipiente de 20 cm de diámetro (válvula ON < 500 ml, OFF ≥ 2500 ml); alimento con balanza analógica cada 5 s (0,5 V = 0 g, 3,3 V = 500 g; dispensador ON < 25 g, OFF ≥ 250 g); informe por UART cada 10 s; tecla 1 o 'w' inicia/detiene el agua; tecla 2 o 'f', el alimento.

**Piezas usadas:** 4.2 GPIO salida · 4.3 teclas · 4.4 tres timers (A = 2 s, B = 5 s, C = 10 s) · 4.5 AD con offset · 4.6 y 4.7 UART · 4.8 HC-SR04 · 4.11 histéresis.

```c
/*! @mainpage Alimentador automático de mascotas (Recuperatorio 26/06/25)
 *
 * @section genDesc General Description
 *
 * Controla el agua y el alimento de una mascota.
 * - Agua: un HC-SR04 a 30 cm de la base mide el nivel cada 2 s. La
 *   electroválvula se abre por debajo de 500 ml y se cierra a 2500 ml.
 * - Alimento: una balanza analógica (0,5 V = 0 g ; 3,3 V = 500 g) se lee
 *   cada 5 s. El dispensador se activa por debajo de 25 g hasta 250 g.
 * - Cada 10 s informa por UART cuánta agua y alimento hay.
 * - Tecla 1 o 'w' por UART: inicia/detiene el suministro de agua.
 * - Tecla 2 o 'f' por UART: inicia/detiene el suministro de alimento.
 *
 * @section hardConn Hardware Connection
 *
 * |  Periférico             |   ESP32 / ESP-EDU   |
 * |:-----------------------:|:--------------------|
 * | HC-SR04 - ECHO          | GPIO_3              |
 * | HC-SR04 - TRIGGER       | GPIO_2              |
 * | HC-SR04 - VCC / GND     | +5V / GND           |
 * | Balanza - salida        | CH1 (GPIO_1)        |
 * | Electroválvula (agua)   | GPIO_20             |
 * | Dispensador (alimento)  | GPIO_21             |
 *
 * @section changelog Changelog
 *
 * |   Date     | Description                                    |
 * |:----------:|:-----------------------------------------------|
 * | 26/06/2025 | Creación del documento                         |
 *
 * @author Jean Pierre Arotcharen
 *
 */

/*==================[inclusions]=============================================*/
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_mcu.h"
#include "switch.h"
#include "timer_mcu.h"
#include "uart_mcu.h"
#include "analog_io_mcu.h"
#include "hc_sr04.h"

/*==================[macros and definitions]=================================*/
/** @brief Período de medición del agua (us): 2 s */
#define PERIODO_AGUA_US        2000000
/** @brief Período de medición del alimento (us): 5 s */
#define PERIODO_ALIMENTO_US    5000000
/** @brief Período del informe por UART (us): 10 s */
#define PERIODO_INFORME_US     10000000

/** @brief GPIO que abre la electroválvula de agua */
#define GPIO_VALVULA           GPIO_20
/** @brief GPIO que activa el dispensador de alimento */
#define GPIO_DISPENSADOR       GPIO_21
/** @brief Canal del conversor AD de la balanza */
#define CANAL_BALANZA          CH1

/** @brief Distancia del sensor a la base del recipiente (cm) */
#define ALTURA_SENSOR_CM       30
/** @brief Área de la base del recipiente: pi * 10^2 (cm2). 1 cm3 = 1 ml */
#define AREA_RECIPIENTE_CM2    314

/** @brief Nombre de la mascota para el informe */
#define NOMBRE_MASCOTA         "Firulais"

/*==================[internal data definition]===============================*/
TaskHandle_t tarea_agua_handle = NULL;      /**< @brief Tarea de agua     */
TaskHandle_t tarea_alimento_handle = NULL;  /**< @brief Tarea de alimento */
TaskHandle_t tarea_informe_handle = NULL;   /**< @brief Tarea de informe  */

/** @brief true si el suministro de agua está habilitado */
volatile bool agua_habilitada = false;
/** @brief true si el suministro de alimento está habilitado */
volatile bool alimento_habilitado = false;

/** @brief Último volumen de agua medido (ml) */
uint16_t agua_ml = 0;
/** @brief Último peso de alimento medido (g) */
uint16_t alimento_g = 0;

/*==================[internal functions declaration]=========================*/

/**
 * @brief Convierte la lectura del conversor AD a milivoltios.
 * @param canal Canal del conversor AD.
 * @return Tensión en mV (0 a 3300).
 */
uint16_t LeerMilivoltios(adc_ch_t canal)
{
    uint16_t lectura = 0;
    AnalogInputReadSingle(canal, &lectura);
    /* Valor crudo (0-4095) -> mV. Si al probar ya da mV: return lectura; */
    return (uint32_t)lectura * 3300 / 4095;
}

/** @brief Timer A (2 s): despierta a la tarea de agua. @param param No se usa. */
void FuncTimerAgua(void *param)
{
    vTaskNotifyGiveFromISR(tarea_agua_handle, pdFALSE);
}

/** @brief Timer B (5 s): despierta a la tarea de alimento. @param param No se usa. */
void FuncTimerAlimento(void *param)
{
    vTaskNotifyGiveFromISR(tarea_alimento_handle, pdFALSE);
}

/** @brief Timer C (10 s): despierta a la tarea de informe. @param param No se usa. */
void FuncTimerInforme(void *param)
{
    vTaskNotifyGiveFromISR(tarea_informe_handle, pdFALSE);
}

/** @brief Interrupción de la tecla 1: inicia/detiene el agua. @param param No se usa. */
void Tecla1Agua(void *param)
{
    agua_habilitada = !agua_habilitada;
}

/** @brief Interrupción de la tecla 2: inicia/detiene el alimento. @param param No se usa. */
void Tecla2Alimento(void *param)
{
    alimento_habilitado = !alimento_habilitado;
}

/**
 * @brief Se llama cuando llega un dato por UART. 'w' = agua, 'f' = alimento.
 * @param param No se usa.
 */
void RecibirUart(void *param)
{
    uint8_t caracter;
    UartReadByte(UART_PC, &caracter);
    if (caracter == 'w') {
        agua_habilitada = !agua_habilitada;
    } else if (caracter == 'f') {
        alimento_habilitado = !alimento_habilitado;
    }
}

/**
 * @brief Tarea de agua: mide el nivel cada 2 s y controla la electroválvula.
 * @param pvParameter No se usa.
 */
static void TareaAgua(void *pvParameter)
{
    uint16_t distancia_cm = 0;
    int16_t altura_cm = 0;

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        distancia_cm = HcSr04ReadDistanceInCentimeters();
        altura_cm = ALTURA_SENSOR_CM - distancia_cm;   /* altura del agua */
        if (altura_cm < 0) {
            altura_cm = 0;
        }
        agua_ml = altura_cm * AREA_RECIPIENTE_CM2;      /* volumen = área x altura */

        if (agua_habilitada) {
            if (agua_ml < 500) {
                GPIOOn(GPIO_VALVULA);                   /* abre */
            } else if (agua_ml >= 2500) {
                GPIOOff(GPIO_VALVULA);                  /* cierra */
            }
            /* entre 500 y 2500 ml no se cambia nada (histéresis) */
        } else {
            GPIOOff(GPIO_VALVULA);
        }
    }
}

/**
 * @brief Tarea de alimento: pesa cada 5 s y controla el dispensador.
 * @param pvParameter No se usa.
 */
static void TareaAlimento(void *pvParameter)
{
    uint16_t milivoltios = 0;

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        milivoltios = LeerMilivoltios(CANAL_BALANZA);
        /* Escala lineal con offset: 500 mV -> 0 g ; 3300 mV -> 500 g */
        if (milivoltios <= 500) {
            alimento_g = 0;
        } else {
            alimento_g = (uint32_t)(milivoltios - 500) * 500 / (3300 - 500);
        }

        if (alimento_habilitado) {
            if (alimento_g < 25) {
                GPIOOn(GPIO_DISPENSADOR);
            } else if (alimento_g >= 250) {
                GPIOOff(GPIO_DISPENSADOR);
            }
        } else {
            GPIOOff(GPIO_DISPENSADOR);
        }
    }
}

/**
 * @brief Tarea de informe: cada 10 s envía el estado por UART.
 * @param pvParameter No se usa.
 */
static void TareaInforme(void *pvParameter)
{
    char mensaje[80];

    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        snprintf(mensaje, sizeof(mensaje),
                 "%s tiene %d g de alimento y %d ml de agua.\r\n",
                 NOMBRE_MASCOTA, (int)alimento_g, (int)agua_ml);
        UartSendString(UART_PC, mensaje);
    }
}

/*==================[external functions definition]==========================*/
void app_main(void)
{
    /* 1) Periféricos */
    GPIOInit(GPIO_VALVULA, GPIO_OUTPUT);
    GPIOInit(GPIO_DISPENSADOR, GPIO_OUTPUT);
    HcSr04Init(GPIO_3, GPIO_2);                  /* (echo, trigger) */
    SwitchesInit();

    analog_input_config_t config_adc = {
        .input = CANAL_BALANZA,
        .mode = ADC_SINGLE,
        .func_p = NULL,
        .param_p = NULL,
        .sample_frec = 0
    };
    AnalogInputInit(&config_adc);

    serial_config_t config_uart = {
        .port = UART_PC,
        .baud_rate = 115200,
        .func_p = RecibirUart,                   /* se llama al recibir datos */
        .param_p = NULL
    };
    UartInit(&config_uart);

    timer_config_t timer_agua = {
        .timer = TIMER_A, .period = PERIODO_AGUA_US,
        .func_p = FuncTimerAgua, .param_p = NULL
    };
    timer_config_t timer_alimento = {
        .timer = TIMER_B, .period = PERIODO_ALIMENTO_US,
        .func_p = FuncTimerAlimento, .param_p = NULL
    };
    timer_config_t timer_informe = {
        .timer = TIMER_C, .period = PERIODO_INFORME_US,
        .func_p = FuncTimerInforme, .param_p = NULL
    };
    TimerInit(&timer_agua);
    TimerInit(&timer_alimento);
    TimerInit(&timer_informe);

    /* 2) Teclas por interrupción */
    SwitchActivInt(SWITCH_1, Tecla1Agua, NULL);
    SwitchActivInt(SWITCH_2, Tecla2Alimento, NULL);

    /* 3) Tareas */
    xTaskCreate(&TareaAgua, "Agua", 4096, NULL, 5, &tarea_agua_handle);
    xTaskCreate(&TareaAlimento, "Alimento", 4096, NULL, 5, &tarea_alimento_handle);
    xTaskCreate(&TareaInforme, "Informe", 4096, NULL, 5, &tarea_informe_handle);

    /* 4) Arrancar timers */
    TimerStart(timer_agua.timer);
    TimerStart(timer_alimento.timer);
    TimerStart(timer_informe.timer);
}
/*==================[end of file]============================================*/
```

---

## 7. Errores encontrados en resoluciones anteriores

Revisando los códigos de exámenes anteriores (tuyos y de otros), estos errores se repiten. Cada uno hace que el programa no compile o no funcione:

| Error | Ejemplo visto | Corrección |
| --- | --- | --- |
| Usar el mismo timer para todo | Tres `timer_config_t` con `.timer = TIMER_A` | Uno distinto cada uno: `TIMER_A`, `TIMER_B`, `TIMER_C` |
| Período en ms en vez de µs | `.period = 3000` pensando en 3 s (son 3 ms) | `.period = 3000000` |
| `;` al final de un `#define` | `#define GPIO_BOMBA GPIO_9;` | `#define GPIO_BOMBA GPIO_9` |
| Notificar sin `FromISR` desde el timer | `xTaskNotifyGive(handle)` | `vTaskNotifyGiveFromISR(handle, pdFALSE)` |
| Tarea sin `while(true)` | `void Mostrar(...) { ...envía y termina... }` | Toda tarea: `while (true) { esperar; trabajar; }` |
| `vTaskDelay` fuera del `while` | `while(true){...}` y el delay después | El delay va **adentro** del `while` |
| `while (bandera)` en una tarea | `while (iniciar) {...}`: cuando es false la tarea termina y el micro se reinicia | `while (true) { if (iniciar) {...} }` |
| Handles cruzados | `xTaskCreate(&regar, ..., &medirTaskHandle)` | Cada tarea con su propio handle |
| Arrancar timers antes de crear tareas | `TimerStart` y después `xTaskCreate` | Primero `xTaskCreate`, después `TimerStart` |
| Llamar a la función en vez de pasarla | `.func_p = Leer_teclas()` | `.func_p = Leer_teclas` (sin paréntesis) |
| Callback con parámetros inventados | `void Tecla1(timer_config_t a, timer_config_t b)` | `void Tecla1(void *param)` |
| División entera que da 0 | `uint32_t aux = 14 / 3000;` | Multiplicar primero o usar `14.0f / 3000` |
| Variable `float` para leer el AD | `float ph; AnalogInputReadSingle(CH1, &ph);` | `uint16_t lectura;` y convertir después |
| Varios canales en una sola configuración | `.input = CH1, CH2, CH0` | Una estructura y un `AnalogInputInit` por canal |
| GPIO de salida sin inicializar | Usar `GPIOOn(GPIO_9)` sin `GPIOInit` | `GPIOInit(GPIO_9, GPIO_OUTPUT);` en `app_main` |
| `UartSendByte` con un texto | `UartSendByte(UART_PC, "Peligro\r\n")` | `UartSendString(...)` |
| Comparar mediciones con `==` | `if (peso_comida == 500)` | `if (peso_comida >= 500)` |
| Pila muy chica | `xTaskCreate(..., 512, ...)` con UART | `4096` |
| UART o delays dentro de la interrupción de una tecla | Enviar mensajes desde `Tecla1()` | En la interrupción solo cambiar banderas |
| HC-SR04 con los pines al revés | `HcSr04Init(TRIG, ECHO)` | `HcSr04Init(ECHO, TRIGGER)` |
| Función que no existe | `HcSr04ReadDistance(&distancia)` | `HcSr04ReadDistanceInCentimeters()` |
| Teclas en GPIOs que no son las teclas | Teclas en GPIO_9 y GPIO_10 (GPIO_10 es el LED amarillo) | `SwitchesInit()` + `SwitchActivInt(SWITCH_1, ...)` |
| Volumen mal calculado | `(30 - d) * 100` | `(30 - d) * 314` (área = π·r²) |
| Período distinto al pedido | Informe cada 1 s cuando pedía 10 s | Revisar cada período contra la consigna |
| Copiar código de la EDU-CIAA | `int main(void)`, `systemclock.h`, `timer.h` | Es otra placa: en ESP-EDU es `void app_main(void)` y los drivers `*_mcu.h` |

---

## 8. Checklist antes de entregar

**Código**
- [ ] Cada requisito de la consigna tiene su pieza (sección 1).
- [ ] Cada período coincide con la consigna, en µs para timers.
- [ ] Cada timer usa un `TIMER_X` distinto (máximo 3).
- [ ] Todas las tareas tienen `while (true)` y su propio handle.
- [ ] Tareas creadas **antes** de `TimerStart`.
- [ ] Todo GPIO de salida tiene su `GPIOInit`.
- [ ] Los mensajes por UART tienen **exactamente** el formato pedido y terminan en `\r\n`.
- [ ] Las escalas lineales están verificadas con los dos puntos de la consigna (ej. 0,5 V → 0 g y 3,3 V → 500 g).

**Documentación**
- [ ] `@mainpage` con el nombre del proyecto y la descripción.
- [ ] Tabla **Hardware Connection** con todo lo conectado.
- [ ] `@brief` en cada función, tarea y variable global.

**Compilar y probar**
- [ ] Current Project = el proyecto del examen, target `esp32c6`.
- [ ] Compila con la llave 🔧 sin errores.
- [ ] Probado en la placa con **Monitor Device**.

**Entregar** (ver `GUIA_GIT.md`, sección 7.4)
- [ ] Commit de drivers (si agregaste) y commit del proyecto, separados.
- [ ] `git push` / *Sync Changes*.
- [ ] En GitHub se ven los commits.

---

## 9. Diccionario de funciones

Qué hace cada función, qué es cada parámetro y qué devuelve. Sacado de los `.h` del repo y de FreeRTOS.

### 9.1 Sistema operativo (FreeRTOS)

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
```

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `xTaskCreate(&funcion, "nombre", pila, param, prioridad, &handle)` | Crea una tarea que corre en paralelo con las demás | `&funcion`: la función de la tarea · `"nombre"`: texto para depurar · `pila`: memoria en bytes (**4096**) · `param`: dato que recibe la tarea en `pvParameter` (**NULL**) · `prioridad`: mayor número = más prioridad (**5**) · `&handle`: variable donde se guarda el "nombre" de la tarea para notificarla (**NULL** si nadie la notifica) | — |
| `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)` | La tarea **se duerme hasta recibir una notificación** (de un timer, por ejemplo) | `pdTRUE`: al despertar, borra las notificaciones acumuladas · `portMAX_DELAY`: espera sin límite de tiempo | Cantidad de notificaciones recibidas (no se usa) |
| `vTaskNotifyGiveFromISR(handle, pdFALSE)` | **Despierta** a la tarea `handle`. Se usa dentro de interrupciones (funciones de timer) | `handle`: el de la tarea a despertar · `pdFALSE`: sin cambio de contexto forzado | — |
| `vTaskDelay(ms / portTICK_PERIOD_MS)` | Duerme la tarea actual durante `ms` milisegundos | Cantidad de *ticks*; dividir por `portTICK_PERIOD_MS` convierte ms a ticks | — |
| `xTaskGetTickCount()` | Cuánto tiempo pasó desde que arrancó el programa (dentro de tareas) | — | Ticks (× `portTICK_PERIOD_MS` = ms) |
| `xTaskGetTickCountFromISR()` | Lo mismo, pero dentro de interrupciones (teclas, timers) | — | Ticks |

| Tipo / constante | Qué es |
| --- | --- |
| `TaskHandle_t` | Tipo de la variable que identifica a una tarea. Se declara global e inicializada en `NULL`. |
| `static void Tarea(void *pvParameter)` | Forma obligatoria de una función de tarea: no devuelve nada y recibe un puntero (no se usa). |

### 9.2 GPIO (`gpio_mcu.h`)

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `GPIOInit(pin, io)` | Configura un pin | `pin`: `GPIO_0` … `GPIO_23` · `io`: `GPIO_OUTPUT` o `GPIO_INPUT` | — |
| `GPIOOn(pin)` | Pone el pin en alto (3,3 V) | `pin` | — |
| `GPIOOff(pin)` | Pone el pin en bajo (0 V) | `pin` | — |
| `GPIOState(pin, estado)` | Pone el pin en alto o bajo según un `bool` | `estado`: `true` = alto, `false` = bajo | — |
| `GPIOToggle(pin)` | Invierte el estado del pin | `pin` | — |
| `GPIORead(pin)` | Lee un pin de entrada | `pin` | `true` si está en alto, `false` si está en bajo |
| `GPIOActivInt(pin, funcion, flanco, args)` | Llama a `funcion` cuando el pin cambia (interrupción) | `flanco`: `true` = subida, `false` = bajada · `args`: dato para la función (`NULL`) | — |
| `GPIOInputFilter(pin)` | Activa un filtro contra rebotes y ruido en una entrada | `pin` | — |
| `GPIODeinit()` | Libera **todos** los GPIO | — | — |

### 9.3 LEDs (`led.h`)

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `LedsInit()` | Inicializa los 3 LEDs (apagados) | — | (no se usa) |
| `LedOn(led)` / `LedOff(led)` | Enciende / apaga un LED | `LED_1` (verde), `LED_2` (amarillo), `LED_3` (rojo) | (no se usa) |
| `LedToggle(led)` | Invierte un LED | `led` | (no se usa) |
| `LedsOffAll()` | Apaga los tres | — | (no se usa) |
| `LedsMask(mascara)` | Prende/apaga los tres de una vez según los bits | bit 0 = `LED_3`, bit 1 = `LED_2`, bit 2 = `LED_1` (ej. `0b101` = rojo y verde) | (no se usa) |

### 9.4 Teclas (`switch.h`)

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `SwitchesInit()` | Inicializa las 2 teclas | — | (no se usa) |
| `SwitchesRead()` | Lee qué teclas están apretadas **en este momento** | — | Máscara: `SWITCH_1`, `SWITCH_2`, ambas (`SWITCH_1 \| SWITCH_2`) o 0 |
| `SwitchActivInt(tecla, funcion, args)` | Llama a `funcion` cada vez que se aprieta la tecla | `tecla`: `SWITCH_1` o `SWITCH_2` · `funcion`: `void f(void *param)`, sin paréntesis · `args`: `NULL` | — |

### 9.5 Timers (`timer_mcu.h`)

```c
timer_config_t mi_timer = {
    .timer   = TIMER_A,         // TIMER_A, TIMER_B o TIMER_C
    .period  = 1000000,         // período en MICROsegundos (1 s)
    .func_p  = FuncTimer,       // función que se llama cada vez que vence: void f(void *param)
    .param_p = NULL             // dato para esa función
};
```

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `TimerInit(&config)` | Configura el timer (no lo arranca) | puntero a `timer_config_t` | — |
| `TimerStart(timer)` | Arranca el timer | `TIMER_A/B/C` (o `mi_timer.timer`) | — |
| `TimerStop(timer)` | Lo detiene | `timer` | — |
| `TimerReset(timer)` | Pone su cuenta en cero | `timer` | — |
| `TimerRead(timer)` | Lee cuánto tiempo contó | `timer` | Tiempo en µs |
| `TimerUpdatePeriod(timer, periodo)` | Cambia el período | `periodo` en µs | — |

### 9.6 UART (`uart_mcu.h`)

```c
serial_config_t mi_uart = {
    .port      = UART_PC,       // UART_PC (USB a la PC) o UART_CONNECTOR (GPIO_18/19)
    .baud_rate = 115200,        // velocidad: la misma que en el monitor
    .func_p    = UART_NO_INT,   // UART_NO_INT, o la función void f(void *param) que se llama al recibir
    .param_p   = NULL
};
```

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `UartInit(&config)` | Configura el puerto | puntero a `serial_config_t` | — |
| `UartSendString(puerto, texto)` | Envía un texto | `puerto`: `UART_PC` · `texto`: `"..."` o un `char[]` | — |
| `UartSendByte(puerto, &caracter)` | Envía **un** carácter | puntero a un `char` | — |
| `UartSendBuffer(puerto, datos, n)` | Envía `n` bytes | `datos`: arreglo · `n`: cantidad | — |
| `UartReadByte(puerto, &dato)` | Lee un carácter recibido | `&dato`: variable `uint8_t` donde se guarda | 1 si leyó algo, 0 si no había nada |
| `UartReadBuffer(puerto, datos, n)` | Lee hasta `n` bytes | `datos`: arreglo destino | Cantidad leída |
| `UartItoa(numero, base)` | Convierte un número a texto | `numero`: entero **positivo** · `base`: 10 | Texto (usar con `(char *)`) |

### 9.7 Conversor AD y salida analógica (`analog_io_mcu.h`)

```c
analog_input_config_t mi_adc = {
    .input       = CH1,         // CH0, CH1, CH2 o CH3 (GPIO_0 a GPIO_3)
    .mode        = ADC_SINGLE,  // ADC_SINGLE (una lectura cuando la pedís) o ADC_CONTINUOUS
    .func_p      = NULL,        // solo para modo continuo
    .param_p     = NULL,
    .sample_frec = 0            // solo para modo continuo
};
```

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `AnalogInputInit(&config)` | Configura **un** canal | puntero a `analog_input_config_t` | — |
| `AnalogInputReadSingle(canal, &valor)` | Hace una conversión | `canal`: `CH0`…`CH3` · `&valor`: variable **`uint16_t`** | — (el resultado queda en `valor`; ver nota de unidades en 4.5) |
| `AnalogOutputInit()` | Configura la salida analógica (CH0) | — | — |
| `AnalogOutputWrite(valor)` | Genera una tensión en la salida analógica | `valor`: 0 a 255 (0 a 3,3 V) | — |

### 9.8 Retardos (`delay_mcu.h`)

| Función | Qué hace | Parámetro |
| --- | --- | --- |
| `DelaySec(s)` / `DelayMs(ms)` / `DelayUs(us)` | Espera activa (bloquea el procesador) | Tiempo en s, ms o µs |

### 9.9 Sensor HC-SR04 (`hc_sr04.h`)

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `HcSr04Init(echo, trigger)` | Inicializa el sensor | `echo`: `GPIO_3` · `trigger`: `GPIO_2` (en ese orden) | `true` si salió bien |
| `HcSr04ReadDistanceInCentimeters()` | Mide la distancia | — | Distancia en cm (`uint16_t`) |
| `HcSr04ReadDistanceInInches()` | Mide la distancia | — | Distancia en pulgadas |

### 9.10 PWM, buzzer, servo, motor, display y Bluetooth

| Función | Qué hace | Parámetros | Devuelve |
| --- | --- | --- | --- |
| `PWMInit(salida, pin, frecuencia)` | Configura una salida PWM | `salida`: `PWM_0`…`PWM_3` · `pin`: GPIO · `frecuencia`: Hz | 0 si salió bien |
| `PWMSetDutyCycle(salida, duty)` | Cambia el ciclo de trabajo | `duty`: 0 a 100 (%) | — |
| `PWMSetFreq(salida, frecuencia)` | Cambia la frecuencia | Hz | 0 si salió bien |
| `PWMOn(salida)` / `PWMOff(salida)` | Arranca / detiene la señal | `salida` | — |
| `BuzzerInit(pin)` | Inicializa un buzzer pasivo (usa `PWM_3`) | GPIO | — |
| `BuzzerPlayTone(frecuencia, duracion)` | Toca un tono y espera a que termine | Hz, ms | — |
| `BuzzerSetFrec(f)` / `BuzzerOn()` / `BuzzerOff()` | Cambia el tono / suena / calla | Hz | — |
| `ServoInit(servo, pin)` | Inicializa un servo | `SERVO_0`…`SERVO_3` (usa `PWM_0`…`PWM_3`) · GPIO | 0 si salió bien |
| `ServoMove(servo, angulo)` | Mueve el servo | -90 a 90 grados | — |
| `L293Init()` | Inicializa el puente H | — | 0 si salió bien |
| `L293SetSpeed(motor, velocidad)` | Velocidad y sentido | `MOTOR_1` o `MOTOR_2` · -100 a 100 | 0 si salió bien |
| `LcdItsE0803Init()` | Inicializa el display | — | `true` si salió bien |
| `LcdItsE0803Write(numero)` | Muestra un número | 0 a 999 | `false` si es mayor a 999 |
| `LcdItsE0803Read()` | Devuelve el número mostrado | — | El número |
| `LcdItsE0803Off()` | Apaga el display | — | — |
| `BleInit(&config)` | Inicia el Bluetooth | `ble_config_t`: `.device_name` y `.func_p` (`BLE_NO_INT` o `void f(uint8_t *datos, uint8_t largo)`) | — |
| `BleStatus()` | Estado de la conexión | — | `BLE_OFF`, `BLE_DISCONNECTED` o `BLE_CONNECTED` |
| `BleSendString(texto)` | Envía un texto por Bluetooth | `texto` | — |

### 9.11 Lenguaje C que se usa seguido

| Elemento | Qué hace | Ejemplo |
| --- | --- | --- |
| `#define NOMBRE valor` | Constante con nombre. Sin `;` | `#define PERIODO_US 1000000` |
| `uint8_t`, `uint16_t`, `uint32_t` | Enteros **sin signo** de 8, 16 y 32 bits (0 a 255, 0 a 65535, 0 a 4 mil millones) | `uint16_t distancia;` |
| `int8_t`, `int16_t`, `int32_t` | Enteros **con signo** (pueden ser negativos) | `int16_t aceleracion;` |
| `float` | Número con decimales | `float ph;` |
| `bool` | `true` o `false` (requiere `stdbool.h`) | `bool encendido = false;` |
| `volatile` | Avisa que la variable la cambia una interrupción. Usalo en banderas de teclas | `volatile bool encendido;` |
| `(tipo)valor` | Conversión de tipo (*cast*) | `(uint32_t)mv * 100`, `(int)temperatura` |
| `snprintf(texto, sizeof(texto), "formato", ...)` | Arma un texto con números adentro | ver 4.6 |
| `abs(x)` | Valor absoluto (requiere `stdlib.h`) | `abs(-5)` da 5 |
| `x % 10` | Resto de dividir por 10 (último dígito) | `123 % 10` da 3 |
| `x / 10` | División **entera** (descarta decimales) | `123 / 10` da 12 |
| `&` (con números) | AND bit a bit: ver si un bit está en 1 | `if (bcd & (1 << 2))` |
| `1 << n` | Un 1 desplazado `n` lugares (el bit `n`) | `1 << 3` = `0b1000` |
| `&variable` | Dirección de la variable (para pasarla a una función que la modifica) | `AnalogInputReadSingle(CH1, &lectura);` |
| `*puntero` | El valor al que apunta un puntero | `*bcd_number = 5;` |
| `puntero->campo` | Campo de una estructura a través de un puntero | `leds->mode` |

---

## 10. Herramientas de lenguaje C

Todo lo de C que aparece en las guías y en los exámenes, con un ejemplo comentado. Los ejemplos son **genéricos**: no son la resolución de los ejercicios de las guías. Los probé compilándolos y ejecutándolos, así que los valores de los comentarios son los que dan de verdad.

### 10.1 Tipos de datos

| Tipo | Rango | Usar para |
| --- | --- | --- |
| `uint8_t` | 0 a 255 | contadores chicos, caracteres, dígitos, estados |
| `uint16_t` | 0 a 65.535 | lecturas del AD, distancias, mV |
| `uint32_t` | 0 a 4.294.967.295 | períodos en µs, sumas grandes, tiempos |
| `int8_t` / `int16_t` / `int32_t` | con signo (negativos) | aceleración, velocidad, diferencias |
| `float` | con decimales | pH, temperatura con decimales |
| `bool` | `true` / `false` | banderas (requiere `#include <stdbool.h>`) |
| `char` | un carácter (`'a'`) | letras recibidas por UART |

Regla práctica: si una resta puede dar negativo, usá un tipo **con signo**. Si una suma o multiplicación puede pasar de 65.535, usá **32 bits**.

### 10.2 Conversiones de tipo, división entera y desbordamiento

Es donde más errores aparecen en los exámenes.

```c
void EjemploTiposYCasts(void)
{
    uint8_t chico = 250;
    chico = chico + 10;                    /* 4, no 260: uint8_t solo llega a 255 (desborda) */

    uint16_t mv = 3000;
    uint16_t ok   = mv * 100 / 3300;       /* 90: multiplicar primero y dividir al final */
    uint16_t mal  = mv * (100 / 3300);     /* 0 : 100 / 3300 da 0 en enteros */
    float bien  = mv * 14.0f / 3000;       /* 14.0: con un float en la cuenta, todo es float */
    int entero  = (int)7.9f;               /* 7 : el cast a entero TRUNCA (no redondea) */
    float div   = 7 / 2;                   /* 3.0: 7 / 2 se calcula en enteros ANTES de guardarse */
    float div2  = 7 / 2.0f;                /* 3.5 */
}
```

### 10.3 División entera y resto (`/` y `%`)

```c
void EjemploDivisionYResto(void)
{
    uint16_t n = 4725;
    uint16_t unidad  = n % 10;           /* 5   : resto de dividir por 10 = último dígito */
    uint16_t sin_ult = n / 10;           /* 472 : división ENTERA, descarta el último dígito */
    uint16_t decena  = (n / 10) % 10;    /* 2   */
    uint16_t centena = (n / 100) % 10;   /* 7   */
    bool es_par = (n % 2 == 0);          /* false: % 2 dice si es par */
}
```

### 10.4 Bucles (`for`, `while`, `do-while`, `break`, `continue`)

```c
void EjemploBucles(void)
{
    /* for: cuando sabés cuántas veces repetir */
    for (uint8_t i = 0; i < 10; i++) {   /* i = 0, 1, ..., 9 (10 vueltas) */
        /* ... */
    }

    /* while: mientras se cumpla una condición (puede no ejecutarse nunca) */
    uint16_t n = 1000;
    while (n > 0) {
        n = n / 10;                      /* se repite hasta que n llegue a 0 */
    }

    /* do-while: se ejecuta AL MENOS una vez */
    uint8_t intentos = 0;
    do {
        intentos++;
    } while (intentos < 3);

    /* break y continue */
    for (uint8_t i = 0; i < 10; i++) {
        if (i == 2) {
            continue;                    /* saltea el resto de ESTA vuelta */
        }
        if (i == 5) {
            break;                       /* sale del for */
        }
    }
}
```

### 10.5 `enum` y `switch`

Un `enum` le pone nombre a un conjunto de valores, que es más claro que usar 0, 1, 2. El `switch` elige qué hacer según un valor.

```c
/** @brief Modos de funcionamiento (los valores de un enum son 0, 1, 2...) */
typedef enum {
    MODO_APAGADO,    /*!< = 0 */
    MODO_MANUAL,     /*!< = 1 */
    MODO_AUTOMATICO  /*!< = 2 */
} modo_t;

/**
 * @brief Devuelve un texto según el modo. Ejemplo de switch.
 * @param modo Modo actual.
 * @return Texto del modo.
 */
const char *TextoModo(modo_t modo)
{
    switch (modo) {
        case MODO_APAGADO:
            return "Apagado";
        case MODO_MANUAL:
            return "Manual";
        case MODO_AUTOMATICO:
            return "Automatico";
        default:                 /* cualquier otro valor */
            return "Desconocido";
    }
    /* Si no usás return, cada case termina con break; (si no, sigue de largo al siguiente case) */
}
```

### 10.6 Estructuras (`struct` y `typedef`)

Una estructura agrupa varias variables relacionadas. Con `typedef` se crea un tipo nuevo que se usa igual que `uint8_t`. Se usa el **punto `.`** con una variable y la **flecha `->`** cuando tenés un puntero.

```c
/* 1) Definir el tipo (afuera de las funciones, arriba del archivo) */
typedef struct {
    uint8_t  numero;        /*!< número de sensor */
    uint16_t valor;         /*!< última medición */
    bool     activo;        /*!< true si está habilitado */
} sensor_t;

/* 2) Crear variables de ese tipo */
sensor_t sensor_agua = {1, 0, true};                              /* en orden */
sensor_t sensor_luz  = {.numero = 2, .valor = 0, .activo = false}; /* por nombre (más claro) */

/**
 * @brief Recibe la estructura POR PUNTERO y la modifica.
 * @param s Puntero a la estructura.
 * @param medicion Valor a guardar.
 */
void GuardarMedicion(sensor_t *s, uint16_t medicion)
{
    s->valor = medicion;      /* con puntero se usa la flecha -> */
    s->activo = true;
}

/**
 * @brief Recibe la estructura POR PUNTERO solo para leerla.
 * @param s Puntero a la estructura.
 * @return true si el sensor está activo y midió más de 100.
 */
bool SuperaUmbral(const sensor_t *s)   /* const: promete no modificarla */
{
    return s->activo && (s->valor > 100);
}

/* 3) Uso: */
void EjemploStruct(void)
{
    sensor_agua.valor = 50;                 /* variable directa: se usa el punto . */
    GuardarMedicion(&sensor_luz, 300);      /* & = "pasale la dirección" */
    if (SuperaUmbral(&sensor_luz)) {
        /* ... */
    }
}
```

### 10.7 Punteros: una función que "devuelve" varios valores

Un puntero guarda la **dirección** de una variable. `&variable` da su dirección y `*puntero` accede al valor guardado ahí.

```c
/**
 * @brief Una función solo puede devolver UN valor con return. Para "devolver"
 *        varios, recibe punteros y escribe en ellos.
 * @param total_segundos Tiempo en segundos.
 * @param minutos Puntero donde se guardan los minutos.
 * @param segundos Puntero donde se guardan los segundos restantes.
 */
void SepararTiempo(uint32_t total_segundos, uint8_t *minutos, uint8_t *segundos)
{
    *minutos  = total_segundos / 60;    /* *puntero = escribir en la variable apuntada */
    *segundos = total_segundos % 60;
}

void EjemploPuntero(void)
{
    uint8_t min, seg;
    SepararTiempo(135, &min, &seg);     /* min = 2, seg = 15 */
}
```

Así funciona `AnalogInputReadSingle(CH1, &lectura)`: la función escribe el resultado en tu variable.

### 10.8 Arreglos y arreglos pasados a funciones

```c
/** @brief Arreglo de 5 enteros (posiciones 0 a 4) */
uint16_t mediciones[5] = {10, 20, 30, 40, 50};

/**
 * @brief Recibe un arreglo (en realidad, un puntero a su primer elemento)
 *        y su largo, y devuelve la suma de todos los elementos.
 * @param datos Arreglo.
 * @param largo Cantidad de elementos.
 * @return Suma.
 */
uint32_t SumarArreglo(const uint16_t *datos, uint8_t largo)
{
    uint32_t suma = 0;
    for (uint8_t i = 0; i < largo; i++) {
        suma += datos[i];               /* datos[i] funciona igual que con arreglos */
    }
    return suma;
}

/**
 * @brief Llena un arreglo que recibe por puntero (la función lo modifica).
 * @param destino Arreglo a llenar.
 * @param largo Cantidad de elementos.
 * @param valor Valor con el que se llena.
 */
void LlenarArreglo(uint16_t *destino, uint8_t largo, uint16_t valor)
{
    for (uint8_t i = 0; i < largo; i++) {
        destino[i] = valor;
    }
}

void EjemploArreglo(void)
{
    uint8_t largo = sizeof(mediciones) / sizeof(mediciones[0]);   /* = 5, se calcula solo */
    uint32_t total = SumarArreglo(mediciones, largo);             /* = 150 (sin & : el nombre ya es la dirección) */
    LlenarArreglo(mediciones, largo, 0);                          /* ahora todos valen 0 */
}
```

### 10.9 Operaciones con bits

Sirven para leer o escribir bits sueltos de un número (BCD, máscaras de teclas, registros).

| Operador | Nombre | Ejemplo | Resultado |
| --- | --- | --- | --- |
| `&` | AND | `0b1100 & 0b1010` | `0b1000` |
| `\|` | OR | `0b1100 \| 0b1010` | `0b1110` |
| `^` | XOR | `0b1100 ^ 0b1010` | `0b0110` |
| `~` | NOT | `~0b00001111` (8 bits) | `0b11110000` |
| `<<` | desplazar a la izquierda | `1 << 3` | `0b1000` (8) |
| `>>` | desplazar a la derecha | `0b1000 >> 3` | `1` |

```c
void EjemploBits(void)
{
    uint8_t registro = 0b00000000;

    registro |= (1 << 3);       /* PONER en 1 el bit 3        -> 0b00001000 */
    registro |= (1 << 0);       /* PONER en 1 el bit 0        -> 0b00001001 */
    registro &= ~(1 << 3);      /* PONER en 0 el bit 3        -> 0b00000001 */
    registro ^= (1 << 1);       /* INVERTIR el bit 1          -> 0b00000011 */

    uint8_t dato = 6;           /* 6 = 0b0110 */
    bool bit0 = (dato >> 0) & 1;    /* LEER el bit 0 -> 0 */
    bool bit1 = (dato >> 1) & 1;    /* LEER el bit 1 -> 1 */
    bool bit2 = (dato >> 2) & 1;    /* LEER el bit 2 -> 1 */
    bool bit3 = (dato >> 3) & 1;    /* LEER el bit 3 -> 0 */

    /* recorrer los bits con un for */
    for (uint8_t i = 0; i < 4; i++) {
        bool bit = (dato >> i) & 1;     /* bit i de 'dato' (0 o 1) */
        /* ... usar 'bit' ... */
    }
}
```

### 10.10 Variables `static` y `volatile`

```c
/**
 * @brief Cuenta cuántas veces se la llamó. 'static' hace que la variable
 *        conserve su valor entre llamadas (no vuelve a 0 cada vez).
 * @return Cantidad de llamadas.
 */
uint16_t ContarLlamadas(void)
{
    static uint16_t contador = 0;    /* se inicializa UNA sola vez */
    contador++;
    return contador;
}
```

`volatile` se pone en las variables globales que cambia una **interrupción** (teclas, timer, UART), para que el compilador las relea siempre: `volatile bool encendido = false;`

### 10.11 Caracteres y textos

```c
void EjemploCaracteres(void)
{
    char letra = 'w';                 /* UN carácter: comillas simples */
    const char *texto = "Hola";       /* un texto: comillas dobles (termina en '\0') */
    uint8_t digito = '7' - '0';       /* 7: convierte el carácter '7' en el número 7 */
    char caracter = 3 + '0';          /* '3': convierte el número 3 en el carácter '3' */
    bool es_numero = (letra >= '0' && letra <= '9');   /* false */
    bool es_minuscula = (letra >= 'a' && letra <= 'z'); /* true */
    char mayus = letra - 'a' + 'A';   /* 'W' */
}
```

### 10.12 Errores típicos de C

| Error | Qué pasa | Bien |
| --- | --- | --- |
| `if (x = 5)` | **asigna** 5 y siempre es verdadero | `if (x == 5)` |
| `if (x > 5);` | el `;` termina el `if`: lo de abajo se ejecuta siempre | `if (x > 5) { ... }` |
| `#define PERIODO 1000;` | el `;` se copia en cada uso y rompe la compilación | `#define PERIODO 1000` |
| `uint8_t i; for (i = 0; i < 300; i++)` | `i` nunca llega a 300: bucle infinito | `uint16_t i` |
| `uint16_t resta = a - b;` con `b > a` | da un número enorme, no negativo | `int16_t resta` |
| `mv * (100 / 3300)` | `100 / 3300` = 0 | `mv * 100 / 3300` |
| `float x = 7 / 2;` | da 3.0 | `7 / 2.0f` |
| `case 1:` sin `break;` | sigue ejecutando el `case` siguiente | terminar cada `case` con `break;` |
| Usar una variable sin inicializar | tiene basura | `uint16_t suma = 0;` |
| `arreglo[5]` en un arreglo de 5 | se sale del arreglo (posiciones 0 a 4) | `i < 5` en el `for` |
| Usar una función antes de definirla | error "implicit declaration" | definila más arriba o declará su prototipo |

---

## 11. Funciones útiles listas para copiar

Estas funciones resuelven problemas que aparecieron en los exámenes que revisé: promedios de balanzas, velocidad del camión, umbrales con histéresis, estados de seguridad y números por UART. Todas están comentadas en Doxygen. Las de la 11.1 a la 11.9 las **probé ejecutándolas** con casos de prueba. Las de la 11.10 en adelante usan drivers, así que solo verifiqué que compilen sin errores contra los `.h` del repo.

Para usarlas, copiá la función en la sección `internal functions declaration` de tu `.c`, **antes** de la función que la usa.

### 11.1 Escala lineal genérica (con recorte)

Reemplaza todas las cuentas del tipo "X V equivale a Y unidades".

```c
/**
 * @brief Convierte un valor de un rango a otro con una recta (escala lineal).
 *        Sirve para cualquier sensor: "x_min equivale a y_min y x_max a y_max".
 *        Si x queda fuera de [x_min, x_max], el resultado se recorta al rango.
 * @param x     Valor a convertir (ej. tensión en mV).
 * @param x_min Valor de entrada mínimo (ej. 500 mV).
 * @param x_max Valor de entrada máximo (ej. 3300 mV).
 * @param y_min Valor de salida para x_min (ej. 0 g).
 * @param y_max Valor de salida para x_max (ej. 500 g).
 * @return Valor convertido.
 */
int32_t EscalaLineal(int32_t x, int32_t x_min, int32_t x_max, int32_t y_min, int32_t y_max)
{
    if (x < x_min) {
        x = x_min;                         /* por debajo del rango: recorta */
    }
    if (x > x_max) {
        x = x_max;                         /* por encima del rango: recorta */
    }
    /* recta por dos puntos; se multiplica antes de dividir para no perder precisión */
    return y_min + (x - x_min) * (y_max - y_min) / (x_max - x_min);
}
```

Uso:

```c
uint16_t mv = LeerMilivoltios(CH1);
int32_t gramos    = EscalaLineal(mv, 500, 3300, 0, 500);   // balanza con offset
int32_t radiacion = EscalaLineal(mv, 0, 3300, 0, 100);     // 0-3,3 V -> 0-100 mR/h
int32_t temp      = EscalaLineal(mv, 0, 1500, 0, 150);     // ej. LM35: 10 mV/ºC
```

### 11.2 Escala lineal con decimales

```c
/**
 * @brief Igual que EscalaLineal pero con decimales (ej. pH, temperatura).
 * @return Valor convertido, con decimales.
 */
float EscalaLinealFloat(float x, float x_min, float x_max, float y_min, float y_max)
{
    if (x < x_min) {
        x = x_min;
    }
    if (x > x_max) {
        x = x_max;
    }
    return y_min + (x - x_min) * (y_max - y_min) / (x_max - x_min);
}
```

Uso: `float ph = EscalaLinealFloat(LeerMilivoltios(CH1), 0, 3000, 0, 14);`

### 11.3 Limitar un valor a un rango

```c
/**
 * @brief Recorta un valor para que quede entre un mínimo y un máximo.
 * @param valor Valor a recortar.
 * @param minimo Límite inferior.
 * @param maximo Límite superior.
 * @return El valor recortado.
 */
int32_t Limitar(int32_t valor, int32_t minimo, int32_t maximo)
{
    if (valor < minimo) {
        return minimo;
    }
    if (valor > maximo) {
        return maximo;
    }
    return valor;
}
```

Uso: `PWMSetDutyCycle(PWM_0, Limitar(duty, 0, 100));`

### 11.4 Filtro de media móvil (suavizar mediciones)

```c
/** @brief Cantidad de muestras que se promedian */
#define N_MUESTRAS  10

/** @brief Últimas N_MUESTRAS lecturas (buffer circular) */
uint16_t buffer_muestras[N_MUESTRAS] = {0};
/** @brief Posición donde se guarda la próxima muestra */
uint8_t indice_muestra = 0;

/**
 * @brief Filtro de media móvil: guarda la muestra nueva (pisando la más
 *        vieja) y devuelve el promedio de las últimas N_MUESTRAS.
 *        Suaviza mediciones ruidosas (balanza, sensores analógicos).
 * @param nueva Muestra nueva.
 * @return Promedio de las últimas N_MUESTRAS.
 */
uint16_t MediaMovil(uint16_t nueva)
{
    uint32_t suma = 0;

    buffer_muestras[indice_muestra] = nueva;          /* pisa la más vieja */
    indice_muestra++;
    if (indice_muestra >= N_MUESTRAS) {
        indice_muestra = 0;                           /* vuelve al principio */
    }

    for (uint8_t i = 0; i < N_MUESTRAS; i++) {
        suma += buffer_muestras[i];
    }
    return suma / N_MUESTRAS;
}
```

Uso, dentro de la tarea que mide: `uint16_t mv_filtrado = MediaMovil(LeerMilivoltios(CH1));`

### 11.5 Histéresis

```c
/**
 * @brief Control con histéresis: activa la salida por debajo de 'umbral_on'
 *        y la desactiva al llegar a 'umbral_off'. Entre ambos, mantiene el
 *        estado anterior.
 * @param valor Medición actual.
 * @param umbral_on Por debajo de este valor se activa.
 * @param umbral_off A partir de este valor se desactiva.
 * @param estado_actual Estado actual de la salida.
 * @return Nuevo estado de la salida (true = activa).
 */
bool Histeresis(int32_t valor, int32_t umbral_on, int32_t umbral_off, bool estado_actual)
{
    if (valor < umbral_on) {
        return true;
    }
    if (valor >= umbral_off) {
        return false;
    }
    return estado_actual;                  /* zona intermedia: no cambia */
}
```

Uso:

```c
bool valvula_abierta = false;      // global, o static dentro de la tarea
valvula_abierta = Histeresis(agua_ml, 500, 2500, valvula_abierta);
GPIOState(GPIO_VALVULA, valvula_abierta);
```

### 11.6 Máximo y mínimo registrados

```c
/** @brief Máximo registrado desde el inicio (o desde el último reinicio) */
uint16_t valor_maximo = 0;
/** @brief Mínimo registrado (arranca en el mayor valor posible) */
uint16_t valor_minimo = UINT16_MAX;

/**
 * @brief Actualiza el máximo y el mínimo registrados con una medición nueva.
 * @param medicion Medición nueva.
 */
void ActualizarMaxMin(uint16_t medicion)
{
    if (medicion > valor_maximo) {
        valor_maximo = medicion;
    }
    if (medicion < valor_minimo) {
        valor_minimo = medicion;
    }
}
```

### 11.7 Velocidad a partir de dos distancias

Para consignas del tipo "calcular la velocidad del vehículo que se acerca". Si la tarea mide cada 100 ms, el intervalo es 100.

```c
/**
 * @brief Calcula la velocidad de un objeto que se acerca al sensor a partir
 *        de dos distancias medidas con un intervalo de tiempo conocido.
 * @param distancia_anterior_cm Distancia en la medición anterior (cm).
 * @param distancia_actual_cm Distancia en la medición actual (cm).
 * @param intervalo_ms Tiempo entre las dos mediciones (ms).
 * @return Velocidad en cm/s (positiva si se acerca, negativa si se aleja).
 */
int32_t CalcularVelocidad(uint16_t distancia_anterior_cm, uint16_t distancia_actual_cm, uint32_t intervalo_ms)
{
    int32_t diferencia_cm = (int32_t)distancia_anterior_cm - (int32_t)distancia_actual_cm;
    return diferencia_cm * 1000 / (int32_t)intervalo_ms;      /* cm/ms -> cm/s */
}
```

Uso, dentro de la tarea que mide cada `PERIODO_MS`:

```c
static uint16_t distancia_anterior = 0;
uint16_t distancia = HcSr04ReadDistanceInCentimeters();
int32_t velocidad_cm_s = CalcularVelocidad(distancia_anterior, distancia, PERIODO_MS);
distancia_anterior = distancia;          // guardar para la próxima vuelta
// m/s = cm/s / 100 ; km/h = cm/s * 36 / 1000
```

### 11.8 Recibir un número por UART (ej. "125" + Enter)

Para consignas que piden "configurar el umbral desde la PC".

```c
/** @brief Número que se va armando con los dígitos recibidos */
uint32_t numero_en_construccion = 0;
/** @brief Último número completo recibido (se completa con Enter) */
volatile uint32_t numero_recibido = 0;
/** @brief true cuando llegó un número completo */
volatile bool hay_numero_nuevo = false;

/**
 * @brief Procesa un carácter recibido: arma un número con los dígitos
 *        y lo da por terminado al recibir Enter ('\r' o '\n').
 *        Se llama desde la función de recepción de la UART.
 * @param caracter Carácter recibido.
 */
void ProcesarCaracterNumero(uint8_t caracter)
{
    if (caracter >= '0' && caracter <= '9') {
        /* '7' - '0' = 7 : convierte el carácter en su valor numérico */
        numero_en_construccion = numero_en_construccion * 10 + (caracter - '0');
    } else if (caracter == '\r' || caracter == '\n') {
        numero_recibido = numero_en_construccion;
        hay_numero_nuevo = true;
        numero_en_construccion = 0;
    }
}
```

Uso: en la función de recepción de la UART (sección 4.7), llamá a `ProcesarCaracterNumero(caracter);`. En la tarea:

```c
if (hay_numero_nuevo) {
    umbral = numero_recibido;
    hay_numero_nuevo = false;
}
```

### 11.9 Estados del sistema con `enum`

Para consignas con varios niveles (seguro, precaución, peligro).

```c
/** @brief Estados posibles del sistema */
typedef enum {
    ESTADO_SEGURO,       /*!< sin riesgo     */
    ESTADO_PRECAUCION,   /*!< riesgo medio   */
    ESTADO_PELIGRO       /*!< riesgo alto    */
} estado_t;

/**
 * @brief Decide el estado según la distancia medida.
 * @param distancia_cm Distancia en cm.
 * @return ESTADO_SEGURO (> 500 cm), ESTADO_PRECAUCION (300 a 500 cm) o ESTADO_PELIGRO (< 300 cm).
 */
estado_t CalcularEstado(uint16_t distancia_cm)
{
    if (distancia_cm > 500) {
        return ESTADO_SEGURO;
    } else if (distancia_cm >= 300) {
        return ESTADO_PRECAUCION;
    } else {
        return ESTADO_PELIGRO;
    }
}
```

Uso (con `MostrarLeds` de la 11.14):

```c
switch (CalcularEstado(distancia)) {
    case ESTADO_SEGURO:     MostrarLeds(true, false, false); break;
    case ESTADO_PRECAUCION: MostrarLeds(true, true,  false); break;
    case ESTADO_PELIGRO:    MostrarLeds(true, true,  true);  break;
}
```

### 11.10 Promedio de varias lecturas del AD

Es lo que intentaba hacer el examen de la balanza de camiones ("promedio de 50 muestras").

```c
/**
 * @brief Lee varias veces un canal del AD y devuelve el promedio en mV.
 *        Reduce el ruido de sensores analógicos (balanzas, galgas).
 * @param canal Canal del conversor AD.
 * @param cantidad Cantidad de lecturas a promediar (ej. 10).
 * @return Promedio en mV.
 */
uint16_t PromedioMilivoltios(adc_ch_t canal, uint8_t cantidad)
{
    uint32_t suma = 0;                         /* 32 bits: la suma puede superar 65535 */
    for (uint8_t i = 0; i < cantidad; i++) {
        suma += LeerMilivoltios(canal);
    }
    return suma / cantidad;
}
```

### 11.11 Enviar valores por UART en una línea

```c
/**
 * @brief Envía por UART una línea del tipo "Texto: valor unidad".
 *        Ej.: EnviarValor("Distancia", 35, "cm") -> "Distancia: 35 cm"
 * @param texto Nombre de la magnitud.
 * @param valor Valor entero (puede ser negativo).
 * @param unidad Unidad ("cm", "ml", "%"...).
 */
void EnviarValor(const char *texto, int32_t valor, const char *unidad)
{
    char mensaje[64];
    snprintf(mensaje, sizeof(mensaje), "%s: %ld %s\r\n", texto, (long)valor, unidad);
    UartSendString(UART_PC, mensaje);
}

/**
 * @brief Igual que EnviarValor, pero con 2 decimales. Ej.: "pH: 6.85"
 * @param texto Nombre de la magnitud.
 * @param valor Valor con decimales.
 * @param unidad Unidad ("" si no tiene).
 */
void EnviarValorDecimal(const char *texto, float valor, const char *unidad)
{
    char mensaje[64];
    snprintf(mensaje, sizeof(mensaje), "%s: %.2f %s\r\n", texto, valor, unidad);
    UartSendString(UART_PC, mensaje);
}
```

### 11.12 Vector de GPIO (`gpioConf_t`) e inicialización con `for`

Útil cuando hay varios actuadores. Es la estructura que propone la cátedra.

```c
/** @brief Un GPIO con su dirección (estructura de la cátedra) */
typedef struct {
    gpio_t pin;      /*!< número de GPIO */
    io_t dir;        /*!< GPIO_INPUT (0) o GPIO_OUTPUT (1) */
} gpioConf_t;

/** @brief Ejemplo: los GPIO de tres actuadores, todos salidas */
gpioConf_t actuadores[] = {
    {GPIO_20, GPIO_OUTPUT},      /* actuadores[0] */
    {GPIO_21, GPIO_OUTPUT},      /* actuadores[1] */
    {GPIO_22, GPIO_OUTPUT}       /* actuadores[2] */
};

/** @brief Cantidad de elementos del vector (se calcula sola) */
#define N_ACTUADORES  (sizeof(actuadores) / sizeof(actuadores[0]))

/**
 * @brief Inicializa todos los GPIO de un vector de gpioConf_t.
 * @param vector Vector de GPIO.
 * @param cantidad Cantidad de elementos del vector.
 */
void InicializarGpios(gpioConf_t *vector, uint8_t cantidad)
{
    for (uint8_t i = 0; i < cantidad; i++) {
        GPIOInit(vector[i].pin, vector[i].dir);
    }
}

/**
 * @brief Apaga todos los GPIO de un vector.
 * @param vector Vector de GPIO.
 * @param cantidad Cantidad de elementos del vector.
 */
void ApagarGpios(gpioConf_t *vector, uint8_t cantidad)
{
    for (uint8_t i = 0; i < cantidad; i++) {
        GPIOOff(vector[i].pin);
    }
}
```

Uso en `app_main`: `InicializarGpios(actuadores, N_ACTUADORES);`. Después se usa así: `GPIOOn(actuadores[1].pin);`.

### 11.13 Pulso en un GPIO

```c
/**
 * @brief Genera un pulso en un GPIO: lo pone en alto y enseguida en bajo.
 *        Sirve para "latchear" (habilitar un chip, dar una orden de un disparo).
 * @param pin GPIO donde se genera el pulso.
 */
void PulsoGpio(gpio_t pin)
{
    GPIOOn(pin);
    GPIOOff(pin);    /* el pulso dura lo que tarda una instrucción (< 1 us) */
}
```

### 11.14 Encender un conjunto de LEDs

```c
/**
 * @brief Enciende solo los LEDs pedidos y apaga los demás.
 * @param verde true para encender LED_1 (verde).
 * @param amarillo true para encender LED_2 (amarillo).
 * @param rojo true para encender LED_3 (rojo).
 */
void MostrarLeds(bool verde, bool amarillo, bool rojo)
{
    if (verde)    { LedOn(LED_1); } else { LedOff(LED_1); }
    if (amarillo) { LedOn(LED_2); } else { LedOff(LED_2); }
    if (rojo)     { LedOn(LED_3); } else { LedOff(LED_3); }
}
/* Uso: MostrarLeds(true, true, false);  -> verde y amarillo, rojo apagado */
```

### 11.15 Antirrebote en las teclas

Las teclas mecánicas "rebotan": una sola pulsación puede generar varias interrupciones, y un `bandera = !bandera` cambiaría varias veces. Esta versión ignora las que llegan muy seguidas.

```c
/** @brief Tiempo mínimo entre dos pulsaciones válidas (ms) */
#define TIEMPO_ANTIRREBOTE_MS  200

/** @brief true = sistema encendido */
volatile bool sistema_encendido = false;
/** @brief Momento (en ticks) de la última pulsación aceptada */
volatile TickType_t ultima_pulsacion = 0;

/**
 * @brief Interrupción de la tecla 1 con antirrebote: cambia el estado del
 *        sistema, pero ignora las pulsaciones que llegan menos de
 *        TIEMPO_ANTIRREBOTE_MS después de la anterior (los "rebotes"
 *        mecánicos de la tecla generan varias interrupciones seguidas).
 * @param param No se usa.
 */
void Tecla1ConAntirrebote(void *param)
{
    TickType_t ahora = xTaskGetTickCountFromISR();      /* tiempo actual en ticks */
    if ((ahora - ultima_pulsacion) * portTICK_PERIOD_MS >= TIEMPO_ANTIRREBOTE_MS) {
        sistema_encendido = !sistema_encendido;
        ultima_pulsacion = ahora;
    }
}
```

Uso: `SwitchActivInt(SWITCH_1, Tecla1ConAntirrebote, NULL);`

### 11.16 Acumular tiempo (ej. "cuánto tiempo estuvo encendida la bomba")

```c
/** @brief Segundos que la bomba estuvo encendida en total */
uint32_t segundos_bomba_encendida = 0;

/**
 * @brief Tarea que corre cada 1 s (con su timer) y acumula el tiempo
 *        que la bomba estuvo encendida.
 * @param pvParameter No se usa.
 */
static void TareaContarTiempo(void *pvParameter)
{
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);    /* timer de 1 s */
        if (GPIORead(GPIO_20)) {                    /* ¿la bomba está encendida? */
            segundos_bomba_encendida++;
        }
    }
}
```
