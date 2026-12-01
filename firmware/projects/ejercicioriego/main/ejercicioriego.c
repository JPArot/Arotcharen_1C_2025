/*! @mainpage Riego automático de plantas
 *
 * @section genDesc General Description
 *
 * El programa controla la humedad y el pH de una planta.
 *
 * Cada 3 segundos:
 * - Lee un sensor de humedad digital (1 = falta humedad). Si falta humedad
 *   enciende la bomba de agua; si no, la apaga.
 * - Lee un sensor de pH analógico (0 V = pH 0, 3 V = pH 14). Si el pH es
 *   menor a 6 enciende la bomba de solución básica; si es mayor a 6,7
 *   enciende la bomba de solución ácida; si está entre 6 y 6,7 apaga las dos.
 *
 * Cada 5 segundos informa por UART el estado:
 * "pH: 6.5, humedad correcta" y qué bombas están encendidas.
 *
 * La tecla 1 enciende el sistema y la tecla 2 lo apaga (apaga todas las bombas).
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral             |   ESP32       |
 * |:---------------------------:|:--------------|
 * |  Sensor humedad VCC         |  3V3          |
 * |  Sensor humedad OUT         |  GPIO_19      |
 * |  Sensor humedad GND         |  GND          |
 * |  Sensor pH VCC              |  3V3          |
 * |  Sensor pH OUT              |  CH1 (GPIO_1) |
 * |  Sensor pH GND              |  GND          |
 * |  Bomba de agua              |  GPIO_20      |
 * |  Bomba solución ácida (pHA) |  GPIO_21      |
 * |  Bomba solución básica (pHB)|  GPIO_22      |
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

/*==================[macros and definitions]=================================*/
#define PERIODO_MEDICION     3000000   // 3 segundos en microsegundos (timer A)
#define PERIODO_INFORMAR     5000000   // 5 segundos en microsegundos (timer B)

#define GPIO_HUMEDAD         GPIO_19   // entrada: sensor de humedad (1 = falta humedad)
#define GPIO_BOMBA_AGUA      GPIO_20   // salida: bomba de agua
#define GPIO_BOMBA_ACIDA     GPIO_21   // salida: bomba de solución ácida (baja el pH)
#define GPIO_BOMBA_BASICA    GPIO_22   // salida: bomba de solución básica (sube el pH)
#define CANAL_PH             CH1       // entrada analógica del sensor de pH

// el pH se maneja multiplicado por 10 para no usar float (6,7 -> 67)
#define PH_ESCALA_X10        140       // pH 14 * 10 (corresponde a 3 V)
#define TENSION_PH_MAX_MV    3000      // 3 V = pH 14
#define PH_MIN_X10           60        // pH 6,0: por debajo, bomba básica
#define PH_MAX_X10           67        // pH 6,7: por encima, bomba ácida

/*==================[internal data definition]===============================*/
/**
 * @brief true = sistema encendido (tecla 1), false = apagado (tecla 2).
 */
volatile bool On = false;

/**
 * @brief true si el sensor indica que falta humedad.
 */
volatile bool falta_humedad = false;

/**
 * @brief Último pH medido, multiplicado por 10 (ej. 65 = pH 6,5).
 */
volatile uint16_t ph_x10 = 0;

/**
 * @brief Handle de la tarea que mide y controla las bombas.
 */
TaskHandle_t Medir_task_handle = NULL;

/**
 * @brief Handle de la tarea que informa por UART.
 */
TaskHandle_t Informar_task_handle = NULL;

/*==================[internal functions declaration]=========================*/

/**
 * @fn void Encendido()
 * @brief Se llama al apretar la tecla 1. Enciende el sistema.
 */
void Encendido()
{
    On = true;
}

/**
 * @fn void Apagado()
 * @brief Se llama al apretar la tecla 2. Apaga el sistema.
 */
void Apagado()
{
    On = false;
}

/**
 * @fn void FuncTimerMedir(void *param)
 * @brief Función del timer A (cada 3 s). Notifica a la tarea de medición.
 */
void FuncTimerMedir(void *param)
{
    vTaskNotifyGiveFromISR(Medir_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerInformar(void *param)
 * @brief Función del timer B (cada 5 s). Notifica a la tarea que informa.
 */
void FuncTimerInformar(void *param)
{
    vTaskNotifyGiveFromISR(Informar_task_handle, pdFALSE);
}

/**
 * @fn void ApagarBombas()
 * @brief Apaga las tres bombas.
 */
void ApagarBombas()
{
    GPIOOff(GPIO_BOMBA_AGUA);
    GPIOOff(GPIO_BOMBA_ACIDA);
    GPIOOff(GPIO_BOMBA_BASICA);
}

/**
 * @fn void Medir_task(void *pvParameter)
 * @brief Tarea que lee humedad y pH y controla las bombas.
 */
void Medir_task(void *pvParameter)
{
    uint16_t tension_mv = 0;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer A

        if (On)
        {
            /* --- humedad: sensor digital --- */
            falta_humedad = GPIORead(GPIO_HUMEDAD);  // 1 = falta humedad

            if (falta_humedad)
                GPIOOn(GPIO_BOMBA_AGUA);             // riega
            else
                GPIOOff(GPIO_BOMBA_AGUA);

            /* --- pH: sensor analógico 0-3 V = pH 0-14 --- */
            AnalogInputReadSingle(CANAL_PH, &tension_mv);
            ph_x10 = (uint32_t)tension_mv * PH_ESCALA_X10 / TENSION_PH_MAX_MV;  // regla de 3 (x10)

            if (ph_x10 < PH_MIN_X10)                 // muy ácido -> agregar básica
            {
                GPIOOn(GPIO_BOMBA_BASICA);
                GPIOOff(GPIO_BOMBA_ACIDA);
            }
            else if (ph_x10 > PH_MAX_X10)            // muy básico -> agregar ácida
            {
                GPIOOn(GPIO_BOMBA_ACIDA);
                GPIOOff(GPIO_BOMBA_BASICA);
            }
            else                                     // pH correcto (entre 6 y 6,7)
            {
                GPIOOff(GPIO_BOMBA_ACIDA);
                GPIOOff(GPIO_BOMBA_BASICA);
            }
        }
        else
        {
            ApagarBombas();                          // sistema apagado
        }
    }
}

/**
 * @fn void Informar_task(void *pvParameter)
 * @brief Tarea que envía por UART el pH, el estado de la humedad y las bombas encendidas.
 */
void Informar_task(void *pvParameter)
{
    char mensaje[60];

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer B

        if (On)
        {
            // pH con un decimal: 65 -> "6.5" (parte entera = /10, decimal = %10)
            if (falta_humedad)
                sprintf(mensaje, "pH: %d.%d, humedad incorrecta\r\n", ph_x10 / 10, ph_x10 % 10);
            else
                sprintf(mensaje, "pH: %d.%d, humedad correcta\r\n", ph_x10 / 10, ph_x10 % 10);
            UartSendString(UART_PC, mensaje);

            // informa qué bombas están encendidas (mismas condiciones que en Medir_task)
            if (falta_humedad)
                UartSendString(UART_PC, "Bomba de agua encendida\r\n");
            if (ph_x10 < PH_MIN_X10)
                UartSendString(UART_PC, "Bomba de pHB encendida\r\n");
            if (ph_x10 > PH_MAX_X10)
                UartSendString(UART_PC, "Bomba de pHA encendida\r\n");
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

    analog_input_config_t EntradaPh = {
        .input = CANAL_PH,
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

    timer_config_t timer_informar = {
        .timer = TIMER_B,
        .period = PERIODO_INFORMAR,
        .func_p = FuncTimerInformar,
        .param_p = NULL
    };

    /* Inicialización */
    SwitchesInit();
    GPIOInit(GPIO_HUMEDAD, GPIO_INPUT);          // sensor de humedad = entrada
    GPIOInit(GPIO_BOMBA_AGUA, GPIO_OUTPUT);      // bombas = salidas
    GPIOInit(GPIO_BOMBA_ACIDA, GPIO_OUTPUT);
    GPIOInit(GPIO_BOMBA_BASICA, GPIO_OUTPUT);
    ApagarBombas();                              // arrancan apagadas
    UartInit(&ControlarUart);
    AnalogInputInit(&EntradaPh);
    TimerInit(&timer_medir);
    TimerInit(&timer_informar);

    /* Teclas */
    SwitchActivInt(SWITCH_1, &Encendido, NULL);
    SwitchActivInt(SWITCH_2, &Apagado, NULL);

    /* Tareas (antes de TimerStart) */
    xTaskCreate(&Medir_task, "Medir", 4096, NULL, 5, &Medir_task_handle);
    xTaskCreate(&Informar_task, "Informar", 4096, NULL, 5, &Informar_task_handle);

    /* Arranque de timers */
    TimerStart(timer_medir.timer);
    TimerStart(timer_informar.timer);
}
/*==================[end of file]============================================*/