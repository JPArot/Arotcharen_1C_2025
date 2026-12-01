/*! @mainpage Alimentador automático de mascotas
 *
 * @section genDesc General Description
 *
 * El programa controla el suministro de agua y de alimento de una mascota.
 *
 * Agua: cada 2 segundos mide con un HC-SR04 (ubicado 30 cm sobre la base del
 * recipiente) la distancia a la superficie del agua y calcula el volumen.
 * Si el volumen baja de 500 ml abre la electroválvula, y la cierra al
 * alcanzar los 2500 ml.
 *
 * Alimento: cada 5 segundos lee la balanza analógica (0,5 V = 0 g y
 * 3,3 V = 500 g). Si hay menos de 25 g activa el mecanismo de llenado, y lo
 * detiene al alcanzar los 250 g.
 *
 * Cada 10 segundos envía por UART a la PC el mensaje:
 * "Firulais tiene XX g de alimento y YY ml de agua."
 *
 * La tecla 1 (o la letra 'w' por UART) inicia y detiene el suministro de agua.
 * La tecla 2 (o la letra 'f' por UART) inicia y detiene el suministro de alimento.
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral              |   ESP32        |
 * |:----------------------------:|:---------------|
 * |  HC-SR04 VCC                 |  +5V           |
 * |  HC-SR04 ECHO                |  GPIO_3        |
 * |  HC-SR04 TRIGGER             |  GPIO_2        |
 * |  HC-SR04 GND                 |  GND           |
 * |  Balanza VCC                 |  3V3           |
 * |  Balanza OUT                 |  CH1 (GPIO_1)  |
 * |  Balanza GND                 |  GND           |
 * |  Electroválvula (agua)       |  GPIO_20       |
 * |  Mecanismo de alimento       |  GPIO_21       |
 * |  PC                          |  UART_PC (USB) |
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
#include "switch.h"
#include "gpio_mcu.h"
#include "timer_mcu.h"
#include "uart_mcu.h"
#include "analog_io_mcu.h"
#include "hc_sr04.h"

/*==================[macros and definitions]=================================*/
#define PERIODO_AGUA         2000000    // 2 segundos en microsegundos (timer A)
#define PERIODO_ALIMENTO     5000000    // 5 segundos en microsegundos (timer B)
#define PERIODO_INFORMAR     10000000   // 10 segundos en microsegundos (timer C)

#define GPIO_VALVULA         GPIO_20    // electroválvula de agua
#define GPIO_ALIMENTADOR     GPIO_21    // mecanismo de paso de alimento

#define NOMBRE_MASCOTA       "Firulais"

#define ALTURA_SENSOR_CM     30         // distancia del sensor a la base del recipiente
#define AREA_BASE_CM2        314        // pi * (10 cm)^2 = 314 cm2 (diámetro 20 cm)
#define AGUA_MIN_ML          500        // abre la válvula por debajo de este volumen
#define AGUA_MAX_ML          2500       // cierra la válvula al llegar a este volumen

#define OFFSET_BALANZA_MV    500        // 0,5 V = 0 g
#define RANGO_BALANZA_MV     2800       // 3300 mV - 500 mV
#define PESO_MAX_G           500        // 3,3 V = 500 g
#define ALIMENTO_MIN_G       25         // activa el llenado por debajo de este peso
#define ALIMENTO_MAX_G       250        // detiene el llenado al llegar a este peso

/*==================[internal data definition]===============================*/
/**
 * @brief true = suministro de agua activo (tecla 1 o 'w').
 */
volatile bool agua_on = false;

/**
 * @brief true = suministro de alimento activo (tecla 2 o 'f').
 */
volatile bool alimento_on = false;

/**
 * @brief Volumen de agua en el recipiente (ml).
 */
volatile uint16_t volumen_agua = 0;

/**
 * @brief Peso del alimento en el recipiente (g).
 */
volatile uint16_t peso_alimento = 0;

/**
 * @brief Handle de la tarea que controla el agua.
 */
TaskHandle_t Agua_task_handle = NULL;

/**
 * @brief Handle de la tarea que controla el alimento.
 */
TaskHandle_t Alimento_task_handle = NULL;

/**
 * @brief Handle de la tarea que informa por UART.
 */
TaskHandle_t Informar_task_handle = NULL;

/*==================[internal functions declaration]=========================*/

/**
 * @fn void TeclaAgua()
 * @brief Se llama al apretar la tecla 1. Inicia o detiene el suministro de agua.
 */
void TeclaAgua()
{
    agua_on = !agua_on;
}

/**
 * @fn void TeclaAlimento()
 * @brief Se llama al apretar la tecla 2. Inicia o detiene el suministro de alimento.
 */
void TeclaAlimento()
{
    alimento_on = !alimento_on;
}

/**
 * @fn void LeerUart(void *param)
 * @brief Se llama al recibir un byte por UART.
 *        'w' inicia o detiene el agua; 'f' inicia o detiene el alimento.
 */
void LeerUart(void *param)
{
    uint8_t letra;
    UartReadByte(UART_PC, &letra);

    if (letra == 'w')
        agua_on = !agua_on;
    if (letra == 'f')
        alimento_on = !alimento_on;
}

/**
 * @fn void FuncTimerAgua(void *param)
 * @brief Función del timer A (cada 2 s). Notifica a la tarea del agua.
 */
void FuncTimerAgua(void *param)
{
    vTaskNotifyGiveFromISR(Agua_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerAlimento(void *param)
 * @brief Función del timer B (cada 5 s). Notifica a la tarea del alimento.
 */
void FuncTimerAlimento(void *param)
{
    vTaskNotifyGiveFromISR(Alimento_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerInformar(void *param)
 * @brief Función del timer C (cada 10 s). Notifica a la tarea que informa.
 */
void FuncTimerInformar(void *param)
{
    vTaskNotifyGiveFromISR(Informar_task_handle, pdFALSE);
}

/**
 * @fn void Agua_task(void *pvParameter)
 * @brief Tarea que mide la distancia al agua, calcula el volumen y controla
 *        la electroválvula (abre por debajo de 500 ml, cierra en 2500 ml).
 */
void Agua_task(void *pvParameter)
{
    uint16_t distancia = 0;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer A

        distancia = HcSr04ReadDistanceInCentimeters();

        // altura del agua = 30 cm - distancia; volumen = área * altura (1 cm3 = 1 ml)
        if (distancia < ALTURA_SENSOR_CM)
            volumen_agua = AREA_BASE_CM2 * (ALTURA_SENSOR_CM - distancia);
        else
            volumen_agua = 0;

        if (agua_on)
        {
            if (volumen_agua < AGUA_MIN_ML)
                GPIOOn(GPIO_VALVULA);          // abre la válvula
            else if (volumen_agua >= AGUA_MAX_ML)
                GPIOOff(GPIO_VALVULA);         // cierra la válvula
            // entre 500 y 2500 ml queda como estaba (sigue llenando o sigue cerrada)
        }
        else
        {
            GPIOOff(GPIO_VALVULA);             // suministro detenido
        }
    }
}

/**
 * @fn void Alimento_task(void *pvParameter)
 * @brief Tarea que lee la balanza, calcula el peso y controla el mecanismo
 *        de alimento (activa por debajo de 25 g, detiene en 250 g).
 */
void Alimento_task(void *pvParameter)
{
    uint16_t tension_mv = 0;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer B

        AnalogInputReadSingle(CH1, &tension_mv);   // tensión en mV

        // 500 mV -> 0 g ; 3300 mV -> 500 g
        if (tension_mv > OFFSET_BALANZA_MV)
            peso_alimento = (uint32_t)(tension_mv - OFFSET_BALANZA_MV) * PESO_MAX_G / RANGO_BALANZA_MV;
        else
            peso_alimento = 0;

        if (alimento_on)
        {
            if (peso_alimento < ALIMENTO_MIN_G)
                GPIOOn(GPIO_ALIMENTADOR);      // deja pasar alimento
            else if (peso_alimento >= ALIMENTO_MAX_G)
                GPIOOff(GPIO_ALIMENTADOR);     // corta el paso de alimento
        }
        else
        {
            GPIOOff(GPIO_ALIMENTADOR);         // suministro detenido
        }
    }
}

/**
 * @fn void Informar_task(void *pvParameter)
 * @brief Tarea que envía por UART cuánto alimento y agua tiene la mascota.
 */
void Informar_task(void *pvParameter)
{
    char mensaje[80];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer C

        sprintf(mensaje, "%s tiene %d g de alimento y %d ml de agua.\r\n",
                NOMBRE_MASCOTA, peso_alimento, volumen_agua);
        UartSendString(UART_PC, mensaje);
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
        .func_p = LeerUart,        // se llama al recibir un caracter
        .param_p = NULL
    };

    analog_input_config_t EntradaBalanza = {
        .input = CH1,
        .mode = ADC_SINGLE,
        .func_p = NULL,
        .param_p = NULL,
        .sample_frec = 0
    };

    timer_config_t timer_agua = {
        .timer = TIMER_A,
        .period = PERIODO_AGUA,
        .func_p = FuncTimerAgua,
        .param_p = NULL
    };

    timer_config_t timer_alimento = {
        .timer = TIMER_B,
        .period = PERIODO_ALIMENTO,
        .func_p = FuncTimerAlimento,
        .param_p = NULL
    };

    timer_config_t timer_informar = {
        .timer = TIMER_C,
        .period = PERIODO_INFORMAR,
        .func_p = FuncTimerInformar,
        .param_p = NULL
    };

    /* Inicialización de periféricos */
    SwitchesInit();
    HcSr04Init(GPIO_3, GPIO_2);                // ECHO, TRIGGER
    GPIOInit(GPIO_VALVULA, GPIO_OUTPUT);
    GPIOInit(GPIO_ALIMENTADOR, GPIO_OUTPUT);
    GPIOOff(GPIO_VALVULA);
    GPIOOff(GPIO_ALIMENTADOR);
    UartInit(&ControlarUart);
    AnalogInputInit(&EntradaBalanza);
    TimerInit(&timer_agua);
    TimerInit(&timer_alimento);
    TimerInit(&timer_informar);

    /* Interrupciones de las teclas */
    SwitchActivInt(SWITCH_1, &TeclaAgua, NULL);
    SwitchActivInt(SWITCH_2, &TeclaAlimento, NULL);

    /* Creación de tareas */
    xTaskCreate(&Agua_task, "Agua", 4096, NULL, 5, &Agua_task_handle);
    xTaskCreate(&Alimento_task, "Alimento", 4096, NULL, 5, &Alimento_task_handle);
    xTaskCreate(&Informar_task, "Informar", 4096, NULL, 5, &Informar_task_handle);

    /* Arranque de timers */
    TimerStart(timer_agua.timer);
    TimerStart(timer_alimento.timer);
    TimerStart(timer_informar.timer);
}
/*==================[end of file]============================================*/