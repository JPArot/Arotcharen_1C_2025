/*! @mainpage Balanza para camiones
 *
 * @section genDesc General Description
 *
 * El programa mide la velocidad de entrada de un camión y lo pesa cuando se detiene.
 *
 * Cada 100 ms mide con un HC-SR04 la distancia al camión. Si está a menos de
 * 10 m calcula la velocidad (diferencia de distancia / 0,1 s) e indica con LEDs:
 * - Más de 8 m/s: LED rojo.
 * - Entre 0 y 8 m/s: LED amarillo.
 * - Detenido (0 m/s): LED verde.
 *
 * Cuando el camión está detenido, toma 50 muestras de dos galgas analógicas
 * (0-3,3 V = 0-20000 kg cada una) a 200 Hz, promedia y suma las dos. Envía por
 * UART: "Peso: XX kg" y "Velocidad máxima: YY m/s".
 *
 * Por UART: 'o' abre la barrera y 'c' la cierra.
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral         |   ESP32         |
 * |:-----------------------:|:----------------|
 * |  HC-SR04 VCC            |  +5V            |
 * |  HC-SR04 ECHO           |  GPIO_3         |
 * |  HC-SR04 TRIGGER        |  GPIO_2         |
 * |  HC-SR04 GND            |  GND            |
 * |  Galga 1 VCC            |  3V3            |
 * |  Galga 1 OUT            |  CH0 (GPIO_0)   |
 * |  Galga 1 GND            |  GND            |
 * |  Galga 2 VCC            |  3V3            |
 * |  Galga 2 OUT            |  CH1 (GPIO_1)   |
 * |  Galga 2 GND            |  GND            |
 * |  Barrera                |  GPIO_20        |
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

/*==================[inclusions]=============================================*/
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"
#include "gpio_mcu.h"
#include "timer_mcu.h"
#include "uart_mcu.h"
#include "analog_io_mcu.h"
#include "hc_sr04.h"

/*==================[macros and definitions]=================================*/
#define PERIODO_DISTANCIA     100000    // 100 ms en microsegundos (timer A)
#define PERIODO_BALANZA       5000      // 5 ms en microsegundos = 200 Hz (timer B)

#define DISTANCIA_MAX_CM      1000      // a menos de 10 m se calcula la velocidad
#define VELOCIDAD_ALTA_CMS    800       // 8 m/s expresado en cm/s
#define CANTIDAD_MUESTRAS     50        // muestras para el promedio del peso
#define PESO_MAX_KG           20000     // 3,3 V = 20000 kg (cada galga)
#define TENSION_MAX_MV        3300

#define GPIO_BARRERA          GPIO_20   // salida: barrera (alto = abierta)

/*==================[internal data definition]===============================*/
/**
 * @brief Velocidad actual del camión en cm/s.
 */
volatile uint16_t velocidad_cms = 0;

/**
 * @brief Velocidad máxima registrada en cm/s.
 */
volatile uint16_t velocidad_max_cms = 0;

/**
 * @brief true si hay un camión a menos de 10 m y está detenido.
 */
volatile bool detenido = false;

/**
 * @brief true si el camión detenido ya fue pesado (para informar una sola vez).
 */
volatile bool pesado = false;

/**
 * @brief Handle de la tarea que mide la distancia y la velocidad.
 */
TaskHandle_t Distancia_task_handle = NULL;

/**
 * @brief Handle de la tarea que pesa el camión.
 */
TaskHandle_t Balanza_task_handle = NULL;

/*==================[internal functions declaration]=========================*/

/**
 * @fn void LeerUart(void *param)
 * @brief Se llama al recibir un caracter por UART. 'o' abre la barrera, 'c' la cierra.
 */
void LeerUart(void *param)
{
    uint8_t letra;
    UartReadByte(UART_PC, &letra);

    if (letra == 'o' || letra == 'O')
        GPIOOn(GPIO_BARRERA);       // abre
    if (letra == 'c' || letra == 'C')
        GPIOOff(GPIO_BARRERA);      // cierra
}

/**
 * @fn void FuncTimerDistancia(void *param)
 * @brief Función del timer A (cada 100 ms). Notifica a la tarea de distancia.
 */
void FuncTimerDistancia(void *param)
{
    vTaskNotifyGiveFromISR(Distancia_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerBalanza(void *param)
 * @brief Función del timer B (cada 5 ms). Notifica a la tarea de la balanza.
 */
void FuncTimerBalanza(void *param)
{
    vTaskNotifyGiveFromISR(Balanza_task_handle, pdFALSE);
}

/**
 * @fn void ActualizarLeds()
 * @brief Enciende un LED según la velocidad: rojo > 8 m/s, amarillo en movimiento, verde detenido.
 */
void ActualizarLeds()
{
    LedsOffAll();
    if (velocidad_cms > VELOCIDAD_ALTA_CMS)
        LedOn(LED_3);               // rojo: muy rápido
    else if (velocidad_cms > 0)
        LedOn(LED_2);               // amarillo: en movimiento
    else
        LedOn(LED_1);               // verde: detenido
}

/**
 * @fn void Distancia_task(void *pvParameter)
 * @brief Tarea que mide la distancia, calcula la velocidad y la máxima, y actualiza los LEDs.
 */
void Distancia_task(void *pvParameter)
{
    uint16_t distancia_actual = 0;
    uint16_t distancia_anterior = 0;   // la medida de hace 100 ms

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer A

        distancia_actual = HcSr04ReadDistanceInCentimeters();

        if (distancia_actual < DISTANCIA_MAX_CM)    // hay un camión a menos de 10 m
        {
            // v = distancia recorrida / tiempo = (anterior - actual) [cm] / 0,1 s = x 10 [cm/s]
            if (distancia_anterior > distancia_actual)
                velocidad_cms = (distancia_anterior - distancia_actual) * 10;
            else
                velocidad_cms = 0;                  // no se acercó: detenido

            if (velocidad_cms > velocidad_max_cms)  // guarda la máxima
                velocidad_max_cms = velocidad_cms;

            detenido = (velocidad_cms == 0);
            if (!detenido)
                pesado = false;                     // se movió: habrá que pesar de nuevo

            ActualizarLeds();
        }
        else
        {
            detenido = false;                       // no hay camión
            LedsOffAll();
        }

        distancia_anterior = distancia_actual;      // para la próxima medición
    }
}

/**
 * @fn void Balanza_task(void *pvParameter)
 * @brief Tarea que, con el camión detenido, promedia 50 muestras de cada galga,
 *        calcula el peso total y lo informa junto con la velocidad máxima.
 */
void Balanza_task(void *pvParameter)
{
    uint16_t galga1_mv = 0;
    uint16_t galga2_mv = 0;
    uint32_t acumulado1 = 0;           // uint32_t: 50 * 3300 = 165000 no entra en uint16_t
    uint32_t acumulado2 = 0;
    uint8_t contador = 0;
    uint32_t peso_kg = 0;
    char mensaje[80];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer B

        if (detenido && !pesado)
        {
            AnalogInputReadSingle(CH0, &galga1_mv);
            AnalogInputReadSingle(CH1, &galga2_mv);
            acumulado1 += galga1_mv;               // suma para el promedio
            acumulado2 += galga2_mv;
            contador++;

            if (contador == CANTIDAD_MUESTRAS)
            {
                // promedio de cada galga (en mV) y conversión a kg con regla de 3
                peso_kg = (acumulado1 / CANTIDAD_MUESTRAS) * PESO_MAX_KG / TENSION_MAX_MV
                        + (acumulado2 / CANTIDAD_MUESTRAS) * PESO_MAX_KG / TENSION_MAX_MV;

                // velocidad máxima en m/s con un decimal: 850 cm/s -> "8.5"
                sprintf(mensaje, "Peso: %d kg\r\nVelocidad máxima: %d.%d m/s\r\n",
                        (int)peso_kg, velocidad_max_cms / 100, (velocidad_max_cms % 100) / 10);
                UartSendString(UART_PC, mensaje);

                acumulado1 = 0;                    // reinicio para el próximo camión
                acumulado2 = 0;
                contador = 0;
                pesado = true;
                velocidad_max_cms = 0;
            }
        }
        else if (!detenido)
        {
            acumulado1 = 0;                        // si se mueve, descarto lo acumulado
            acumulado2 = 0;
            contador = 0;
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
        .func_p = LeerUart,            // recibe 'o' y 'c'
        .param_p = NULL
    };

    analog_input_config_t Galga1 = { .input = CH0, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0 };
    analog_input_config_t Galga2 = { .input = CH1, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0 };

    timer_config_t timer_distancia = {
        .timer = TIMER_A,
        .period = PERIODO_DISTANCIA,
        .func_p = FuncTimerDistancia,
        .param_p = NULL
    };

    timer_config_t timer_balanza = {
        .timer = TIMER_B,
        .period = PERIODO_BALANZA,
        .func_p = FuncTimerBalanza,
        .param_p = NULL
    };

    /* Inicialización */
    LedsInit();
    HcSr04Init(GPIO_3, GPIO_2);        // ECHO, TRIGGER
    GPIOInit(GPIO_BARRERA, GPIO_OUTPUT);
    GPIOOff(GPIO_BARRERA);             // arranca cerrada
    UartInit(&ControlarUart);
    AnalogInputInit(&Galga1);
    AnalogInputInit(&Galga2);
    TimerInit(&timer_distancia);
    TimerInit(&timer_balanza);

    /* Tareas (antes de TimerStart) */
    xTaskCreate(&Distancia_task, "Distancia", 4096, NULL, 5, &Distancia_task_handle);
    xTaskCreate(&Balanza_task, "Balanza", 4096, NULL, 5, &Balanza_task_handle);

    /* Arranque de timers */
    TimerStart(timer_distancia.timer);
    TimerStart(timer_balanza.timer);
}
/*==================[end of file]============================================*/