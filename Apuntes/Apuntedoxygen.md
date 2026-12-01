# Doxygen – Formato de comentarios (Electrónica Programable)

## 1. Formato de los comentarios

- Van entre **`/**`** y **`*/`** (ojo: dos asteriscos al abrir; un comentario `/* */` normal Doxygen lo ignora).
- Los comandos empiezan con **`@`** (o con `\`, es lo mismo). En la cátedra se usa `@`.
- Usan **palabras reservadas**: `@mainpage`, `@section`, `@brief`, `@param`, `@return`, `@def`, `@fn`, `@author`, etc.

```c
/** @brief Esto sí lo lee Doxygen */
/*  Esto NO lo lee Doxygen        */
```

---

## 2. Encabezado del programa (`@mainpage`)

Va al principio del archivo principal (`main/<proyecto>.c`). Es la portada de la documentación. Seguí siempre esta estructura (es la de la plantilla `x_template`):

```c
/** @mainpage Guía 1 - Ejercicio 6
 *
 * @section genDesc General Description
 *
 * Muestra en el display LCD de 3 dígitos un número de 32 bits.
 * Convierte el dato a BCD y escribe cada dígito en los GPIO
 * conectados a los CD4543.
 *
 * @section hardConn Hardware Connection
 *
 * |   Peripheral   |   ESP32   |
 * |:--------------:|:---------:|
 * |      D1        |  GPIO_20  |
 * |      D2        |  GPIO_21  |
 * |      D3        |  GPIO_22  |
 * |      D4        |  GPIO_23  |
 * |     SEL_1      |  GPIO_19  |
 * |     SEL_2      |  GPIO_18  |
 * |     SEL_3      |  GPIO_9   |
 * |      +5V       |   +5V     |
 * |      GND       |   GND     |
 *
 * @section changelog Changelog
 *
 * |   Date     | Description                     |
 * |:----------:|:--------------------------------|
 * | 23/11/2026 | Document creation               |
 *
 * @author Jean Pierre Arotcharen
 *
 */
```

### Qué es cada parte

| Comando | Qué va |
|---|---|
| `@mainpage <título>` | Título del proyecto |
| `@section genDesc General Description` | Qué hace el programa, explicado en palabras |
| `@section hardConn Hardware Connection` | Tabla de conexiones periférico ↔ placa |
| `@section changelog Changelog` | Tabla con fecha y cambios del documento |
| `@author` | Tu nombre (y mail, si querés) |

> `genDesc`, `hardConn` y `changelog` son los **identificadores** de la sección; lo que sigue es el título que se muestra.
> Las tablas son en formato Markdown: `|` separa columnas y `:---:` centra la columna.

---

## 3. Documentar `#define` (`@def`)

Arriba de cada macro/constante:

```c
/** @def BLINK_PERIOD
 *  @brief Período de parpadeo de los LEDs en milisegundos.
 */
#define BLINK_PERIOD 500
```

---

## 4. Documentar funciones (`@fn`, `@brief`, `@param`, `@return`)

Arriba del prototipo (o de la definición) de cada función:

```c
/** @fn int8_t convertToBcdArray(uint32_t data, uint8_t digits, uint8_t *bcd_number)
 *  @brief Convierte un dato de 32 bits a BCD y guarda cada dígito en un arreglo.
 *  @param[in]  data        Dato a convertir.
 *  @param[in]  digits      Cantidad de dígitos de salida.
 *  @param[out] bcd_number  Puntero al arreglo donde se guardan los dígitos.
 *  @return 0 si la conversión fue correcta, -1 si hubo error.
 */
int8_t convertToBcdArray(uint32_t data, uint8_t digits, uint8_t *bcd_number);
```

| Comando | Qué va |
|---|---|
| `@fn` | La firma completa de la función (copiá el prototipo) |
| `@brief` | Descripción corta de qué hace |
| `@param[in]` | Parámetro de **entrada** (la función solo lo lee) |
| `@param[out]` | Parámetro de **salida** (la función escribe ahí, típicamente un puntero) |
| `@param[in,out]` | Lo lee y lo modifica |
| `@return` | Qué devuelve |

Si la función es `void` sin parámetros (como en el video), `@param` y `@return` pueden quedar vacíos o directamente no ponerlos:

```c
/** @fn void ledsOffAll(void)
 *  @brief Apaga todos los LEDs.
 */
void ledsOffAll(void);
```

### Otros útiles (complemento)

```c
/** @brief Estructura para controlar un LED. */
struct leds {
    uint8_t  mode;      /**< ON, OFF o TOGGLE */
    uint8_t  n_led;     /**< Número de LED a controlar */
    uint8_t  n_ciclos;  /**< Cantidad de ciclos de encendido/apagado */
    uint16_t periodo;   /**< Tiempo de cada ciclo en ms */
};
```

`/**< ... */` documenta el elemento que está **a la izquierda** (ideal para campos de estructuras y variables).

---

## 5. Organización del archivo (como en el video)

Separar el `.c` en bloques con comentarios de sección:

```c
/*==================[inclusions]=============================================*/
#include <stdio.h>
#include "gpio_mcu.h"

/*==================[macros and definitions]=================================*/
/** @def ... */

/*==================[internal data definition]===============================*/

/*==================[internal functions declaration]=========================*/
/** @fn ... */

/*==================[external functions definition]==========================*/
void app_main(void){ ... }

/*==================[end of file]============================================*/
```

> Estos separadores son comentarios `/* */` normales: Doxygen no los muestra, solo ordenan el código.
