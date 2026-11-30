/*! @mainpage Estación de monitoreo ambiental
 *
 * @section genDesc General Description
 *
 * El programa monitorea el riesgo de nevada y la radiación ambiente.
 *
 * Cada 1 segundo mide temperatura y humedad con el sensor DHT11 y las envía
 * por UART. Si la humedad es mayor a 85% y la temperatura está entre 0 y 2ºC
 * hay riesgo de nevada: se enciende el LED rojo y se agrega "RIESGO DE NEVADA"
 * al mensaje.
 *
 * Cada 5 segundos mide la radiación con un sensor analógico (0V = 0mR/h y
 * 3.3V = 100mR/h) y la envía por UART. Si supera los 40mR/h se enciende el
 * LED amarillo y se agrega "RADIACIÓN ELEVADA" al mensaje.
 *
 * Si no hay riesgo de nevada ni radiación elevada se enciende el LED verde.
 *
 * La tecla 1 enciende el dispositivo (comienza el muestreo y el envío de datos).
 * La tecla 2 apaga el dispositivo (detiene el muestreo y apaga los LEDs).
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral         |   ESP32       |
 * |:-----------------------:|:--------------|
 * |  DHT11 VCC              |  3V3          |
 * |  DHT11 DATA             |  GPIO_20      |
 * |  DHT11 GND              |  GND          |
 * |  Sensor radiación VCC   |  3V3          |
 * |  Sensor radiación OUT   |  CH1 (GPIO_1) |
 * |  Sensor radiación GND   |  GND          |
 *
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
#include "switch.h"
#include "gpio_mcu.h"
#include "timer_mcu.h"
#include "uart_mcu.h"
#include "analog_io_mcu.h"
#include "dht11.h"

/*==================[macros and definitions]=================================*/
#define PERIODO_DHT11        1000000   // 1 segundo en microsegundos (timer A)
#define PERIODO_RADIACION    5000000   // 5 segundos en microsegundos (timer B)
#define GPIO_DHT11           GPIO_20   // pin de datos del DHT11
#define HUMEDAD_UMBRAL       85        // % de humedad para riesgo de nevada
#define TEMP_MIN             0         // ºC mínimo para riesgo de nevada
#define TEMP_MAX             2         // ºC máximo para riesgo de nevada
#define RADIACION_UMBRAL     40        // mR/h para radiación elevada

/*==================[internal data definition]===============================*/
/**
 * @brief Indica si el dispositivo está encendido (tecla 1) o apagado (tecla 2).
 */
bool On = false;

/**
 * @brief Vale true si hay riesgo de nevada.
 */
bool riesgo_nevada = false;

/**
 * @brief Vale true si la radiación es elevada.
 */
bool riesgo_radiacion = false;

/**
 * @brief Handle de la tarea que mide temperatura y humedad.
 */
TaskHandle_t MedirDHT11_task_handle = NULL;

/**
 * @brief Handle de la tarea que mide la radiación.
 */
TaskHandle_t MedirRadiacion_task_handle = NULL;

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
 * @fn void FuncTimerDHT11(void *param)
 * @brief Función del timer A (cada 1 s). Notifica a la tarea del DHT11.
 */
void FuncTimerDHT11(void *param)
{
    vTaskNotifyGiveFromISR(MedirDHT11_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerRadiacion(void *param)
 * @brief Función del timer B (cada 5 s). Notifica a la tarea de radiación.
 */
void FuncTimerRadiacion(void *param)
{
    vTaskNotifyGiveFromISR(MedirRadiacion_task_handle, pdFALSE);
}

/**
 * @fn void ActualizarLeds()
 * @brief Enciende el LED rojo si hay riesgo de nevada, el amarillo si hay
 *        radiación elevada y el verde si no hay ningún riesgo.
 */
void ActualizarLeds()
{
    if (riesgo_nevada)
        LedOn(LED_3);           // rojo
    else
        LedOff(LED_3);

    if (riesgo_radiacion)
        LedOn(LED_2);           // amarillo
    else
        LedOff(LED_2);

    if (!riesgo_nevada && !riesgo_radiacion)
        LedOn(LED_1);           // verde
    else
        LedOff(LED_1);
}

/**
 * @fn void MedirDHT11_task(void *pvParameter)
 * @brief Tarea que mide temperatura y humedad, evalúa el riesgo de nevada,
 *        envía el mensaje por UART y actualiza los LEDs.
 *        Si el dispositivo está apagado, apaga los LEDs.
 */
void MedirDHT11_task(void *pvParameter)
{
    float humedad = 0;
    float temperatura = 0;
    char mensaje[80];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer A

        if (On)
        {
            dht11Read(&humedad, &temperatura);

            // riesgo de nevada: humedad > 85% y temperatura entre 0 y 2 ºC
            riesgo_nevada = (humedad > HUMEDAD_UMBRAL) && (temperatura >= TEMP_MIN) && (temperatura <= TEMP_MAX);

            if (riesgo_nevada)
                sprintf(mensaje, "Temperatura: %dºC - Húmedad: %d%% - RIESGO DE NEVADA\r\n", (int)temperatura, (int)humedad);
            else
                sprintf(mensaje, "Temperatura: %dºC - Húmedad: %d%%\r\n", (int)temperatura, (int)humedad);

            UartSendString(UART_PC, mensaje);
            ActualizarLeds();
        }
        else
        {
            // dispositivo apagado: todo apagado
            riesgo_nevada = false;
            riesgo_radiacion = false;
            LedsOffAll();
        }
    }
}

/**
 * @fn void MedirRadiacion_task(void *pvParameter)
 * @brief Tarea que mide la radiación, la convierte a mR/h, evalúa si es
 *        elevada y envía el mensaje por UART.
 */
void MedirRadiacion_task(void *pvParameter)
{
    uint16_t tension_mv = 0;
    uint16_t radiacion = 0;
    char mensaje[60];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer B

        if (On)
        {
            AnalogInputReadSingle(CH1, &tension_mv);   // tensión en mV (0 a 3300)

            // regla de 3: 3300 mV -> 100 mR/h
            radiacion = (uint32_t)tension_mv * 100 / 3300;

            riesgo_radiacion = (radiacion > RADIACION_UMBRAL);

            if (riesgo_radiacion)
                sprintf(mensaje, "Radiación %dmR/h - RADIACIÓN ELEVADA\r\n", radiacion);
            else
                sprintf(mensaje, "Radiación %dmR/h\r\n", radiacion);

            UartSendString(UART_PC, mensaje);
            ActualizarLeds();
        }
    }
}

/*==================[external functions definition]==========================*/

/**
 * @fn void app_main(void)
 * @brief Función principal: configura e inicializa los periféricos, crea las
 *        tareas y arranca los timers.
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

    timer_config_t timer_dht11 = {
        .timer = TIMER_A,
        .period = PERIODO_DHT11,
        .func_p = FuncTimerDHT11,
        .param_p = NULL
    };

    timer_config_t timer_radiacion = {
        .timer = TIMER_B,
        .period = PERIODO_RADIACION,
        .func_p = FuncTimerRadiacion,
        .param_p = NULL
    };

    /* Inicialización de periféricos */
    LedsInit();
    SwitchesInit();
    dht11Init(GPIO_DHT11);
    UartInit(&ControlarUart);
    AnalogInputInit(&EntradaAnalogica);
    TimerInit(&timer_dht11);
    TimerInit(&timer_radiacion);

    /* Interrupciones de las teclas */
    SwitchActivInt(SWITCH_1, &Encendido, NULL);
    SwitchActivInt(SWITCH_2, &Apagado, NULL);

    /* Creación de tareas */
    xTaskCreate(&MedirDHT11_task, "MedirDHT11", 4096, NULL, 5, &MedirDHT11_task_handle);
    xTaskCreate(&MedirRadiacion_task, "MedirRadiacion", 4096, NULL, 5, &MedirRadiacion_task_handle);

    /* Arranque de timers */
    TimerStart(timer_dht11.timer);
    TimerStart(timer_radiacion.timer);
}
/*==================[end of file]============================================*/
