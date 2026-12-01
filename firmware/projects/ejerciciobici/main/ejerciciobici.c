/*! @mainpage Dispositivo de seguridad para ciclistas
 *
 * @section genDesc General Description
 *
 * El programa mide cada 500 ms con un HC-SR04 la distancia a los vehículos
 * que vienen detrás del ciclista:
 * - Más de 5 m: LED verde. Sin alarma.
 * - Entre 3 y 5 m: LEDs verde y amarillo. El buzzer suena cada 1 s y se envía
 *   "Precaución, vehículo cerca." por Bluetooth.
 * - Menos de 3 m: LEDs verde, amarillo y rojo. El buzzer suena cada 0,5 s y se
 *   envía "Peligro, vehículo cerca." por Bluetooth.
 *
 * Además lee un acelerómetro analógico de 3 ejes cada 10 ms (100 Hz)
 * (1,65 V = 0 g, sensibilidad 300 mV/g). Si la suma de las aceleraciones
 * supera 4 g envía "Caída detectada." por Bluetooth.
 *
 * Los mensajes se envían por UART_CONNECTOR a un módulo Bluetooth HC-05.
 *
 * @section hardConn Hardware Connection
 *
 * |      Peripheral         |   ESP32         |
 * |:-----------------------:|:----------------|
 * |  HC-SR04 VCC            |  +5V            |
 * |  HC-SR04 ECHO           |  GPIO_20        |
 * |  HC-SR04 TRIGGER        |  GPIO_21        |
 * |  HC-SR04 GND            |  GND            |
 * |  Acelerómetro VCC       |  3V3            |
 * |  Acelerómetro X         |  CH1 (GPIO_1)   |
 * |  Acelerómetro Y         |  CH2 (GPIO_2)   |
 * |  Acelerómetro Z         |  CH3 (GPIO_3)   |
 * |  Acelerómetro GND       |  GND            |
 * |  Buzzer                 |  GPIO_22        |
 * |  Buzzer GND             |  GND            |
 * |  HC-05 VCC              |  +5V            |
 * |  HC-05 RX               |  GPIO_18 (TX)   |
 * |  HC-05 TX               |  GPIO_19 (RX)   |
 * |  HC-05 GND              |  GND            |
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
#define PERIODO_DISTANCIA     500000    // 500 ms en microsegundos (timer A)
#define PERIODO_ACELEROMETRO  10000     // 10 ms en microsegundos = 100 Hz (timer B)

#define DISTANCIA_SEGURA_CM   500       // más de 5 m: seguro
#define DISTANCIA_PELIGRO_CM  300       // menos de 3 m: peligro

#define BEEP_MS               100       // duración de cada pitido
#define PERIODO_PRECAUCION_MS 1000      // un pitido cada 1 s
#define PERIODO_PELIGRO_MS    500       // un pitido cada 0,5 s

#define CERO_G_MV             1650      // 1,65 V = 0 g
#define SENSIBILIDAD_MV       300       // 300 mV por cada g
#define UMBRAL_CAIDA_G        4         // suma > 4 g = caída

#define GPIO_ECHO             GPIO_20   // HC-SR04 (GPIO_2 y GPIO_3 los usa el acelerómetro)
#define GPIO_TRIGGER          GPIO_21
#define GPIO_BUZZER           GPIO_22   // salida: buzzer

// estados según la distancia
#define SEGURO                0
#define PRECAUCION            1
#define PELIGRO               2

/*==================[internal data definition]===============================*/
/**
 * @brief Estado actual según la distancia (SEGURO, PRECAUCION o PELIGRO).
 */
volatile uint8_t estado = SEGURO;

/**
 * @brief Handle de la tarea que mide la distancia.
 */
TaskHandle_t Distancia_task_handle = NULL;

/**
 * @brief Handle de la tarea que lee el acelerómetro.
 */
TaskHandle_t Acelerometro_task_handle = NULL;

/*==================[internal functions declaration]=========================*/

/**
 * @fn void FuncTimerDistancia(void *param)
 * @brief Función del timer A (cada 500 ms). Notifica a la tarea de distancia.
 */
void FuncTimerDistancia(void *param)
{
    vTaskNotifyGiveFromISR(Distancia_task_handle, pdFALSE);
}

/**
 * @fn void FuncTimerAcelerometro(void *param)
 * @brief Función del timer B (cada 10 ms). Notifica a la tarea del acelerómetro.
 */
void FuncTimerAcelerometro(void *param)
{
    vTaskNotifyGiveFromISR(Acelerometro_task_handle, pdFALSE);
}

/**
 * @fn void Distancia_task(void *pvParameter)
 * @brief Tarea que mide la distancia, define el estado, maneja los LEDs y
 *        envía los mensajes de precaución o peligro.
 */
void Distancia_task(void *pvParameter)
{
    uint16_t distancia = 0;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer A

        distancia = HcSr04ReadDistanceInCentimeters();

        // bandas de distancia: de mayor a menor
        if (distancia > DISTANCIA_SEGURA_CM)            // más de 5 m
        {
            estado = SEGURO;
            LedOn(LED_1);
            LedOff(LED_2);
            LedOff(LED_3);
        }
        else if (distancia >= DISTANCIA_PELIGRO_CM)     // entre 3 y 5 m
        {
            estado = PRECAUCION;
            LedOn(LED_1);
            LedOn(LED_2);
            LedOff(LED_3);
            UartSendString(UART_CONNECTOR, "Precaución, vehículo cerca.\r\n");
        }
        else                                            // menos de 3 m
        {
            estado = PELIGRO;
            LedOn(LED_1);
            LedOn(LED_2);
            LedOn(LED_3);
            UartSendString(UART_CONNECTOR, "Peligro, vehículo cerca.\r\n");
        }
    }
}

/**
 * @fn void Buzzer_task(void *pvParameter)
 * @brief Tarea que hace sonar el buzzer según el estado: un pitido cada 1 s
 *        en precaución y cada 0,5 s en peligro. Marca su propio ritmo con vTaskDelay.
 */
void Buzzer_task(void *pvParameter)
{
    while (true)
    {
        if (estado == PRECAUCION)
        {
            GPIOOn(GPIO_BUZZER);                                             // suena
            vTaskDelay(BEEP_MS / portTICK_PERIOD_MS);
            GPIOOff(GPIO_BUZZER);                                            // calla
            vTaskDelay((PERIODO_PRECAUCION_MS - BEEP_MS) / portTICK_PERIOD_MS);
        }
        else if (estado == PELIGRO)
        {
            GPIOOn(GPIO_BUZZER);
            vTaskDelay(BEEP_MS / portTICK_PERIOD_MS);
            GPIOOff(GPIO_BUZZER);
            vTaskDelay((PERIODO_PELIGRO_MS - BEEP_MS) / portTICK_PERIOD_MS);
        }
        else
        {
            GPIOOff(GPIO_BUZZER);                                            // seguro: silencio
            vTaskDelay(100 / portTICK_PERIOD_MS);                            // vuelve a mirar el estado
        }
    }
}

/**
 * @fn void Acelerometro_task(void *pvParameter)
 * @brief Tarea que lee los 3 ejes del acelerómetro y detecta caídas.
 */
void Acelerometro_task(void *pvParameter)
{
    uint16_t x_mv = 0;
    uint16_t y_mv = 0;
    uint16_t z_mv = 0;
    int32_t suma_mv = 0;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // espera al timer B

        AnalogInputReadSingle(CH1, &x_mv);
        AnalogInputReadSingle(CH2, &y_mv);
        AnalogInputReadSingle(CH3, &z_mv);

        // a cada eje le resto 1650 mV (0 g): queda la aceleración en mV (con signo)
        suma_mv = ((int32_t)x_mv - CERO_G_MV) + ((int32_t)y_mv - CERO_G_MV) + ((int32_t)z_mv - CERO_G_MV);

        // suma > 4 g  <=>  suma_mv > 4 * 300 mV = 1200 mV (así no hace falta float)
        if (suma_mv > UMBRAL_CAIDA_G * SENSIBILIDAD_MV)
            UartSendString(UART_CONNECTOR, "Caída detectada.\r\n");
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
    serial_config_t ControlarBluetooth = {
        .port = UART_CONNECTOR,        // UART del conector (módulo HC-05)
        .baud_rate = 9600,             // velocidad por defecto del HC-05
        .func_p = NULL,
        .param_p = NULL
    };

    analog_input_config_t EjeX = { .input = CH1, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0 };
    analog_input_config_t EjeY = { .input = CH2, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0 };
    analog_input_config_t EjeZ = { .input = CH3, .mode = ADC_SINGLE, .func_p = NULL, .param_p = NULL, .sample_frec = 0 };

    timer_config_t timer_distancia = {
        .timer = TIMER_A,
        .period = PERIODO_DISTANCIA,
        .func_p = FuncTimerDistancia,
        .param_p = NULL
    };

    timer_config_t timer_acelerometro = {
        .timer = TIMER_B,
        .period = PERIODO_ACELEROMETRO,
        .func_p = FuncTimerAcelerometro,
        .param_p = NULL
    };

    /* Inicialización */
    LedsInit();
    HcSr04Init(GPIO_ECHO, GPIO_TRIGGER);
    GPIOInit(GPIO_BUZZER, GPIO_OUTPUT);
    GPIOOff(GPIO_BUZZER);
    UartInit(&ControlarBluetooth);
    AnalogInputInit(&EjeX);            // un Init por cada canal
    AnalogInputInit(&EjeY);
    AnalogInputInit(&EjeZ);
    TimerInit(&timer_distancia);
    TimerInit(&timer_acelerometro);

    /* Tareas (antes de TimerStart) */
    xTaskCreate(&Distancia_task, "Distancia", 4096, NULL, 5, &Distancia_task_handle);
    xTaskCreate(&Acelerometro_task, "Acelerometro", 4096, NULL, 5, &Acelerometro_task_handle);
    xTaskCreate(&Buzzer_task, "Buzzer", 2048, NULL, 5, NULL);   // no la notifica nadie: no necesita handle

    /* Arranque de timers */
    TimerStart(timer_distancia.timer);
    TimerStart(timer_acelerometro.timer);
}
/*==================[end of file]============================================*/