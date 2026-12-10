#include "bluetooth_test.h"
#include "usart.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define RX_QUEUE_SIZE       256U
#define TEXT_SIZE           64U
#define TEXT_IDLE_MS        200U
#define TX_TIMEOUT_MS       200U
#define STATUS_PERIOD_MS   2000U

volatile BluetoothTestStats bluetooth_test_stats;

/* Only the USART3 ISR writes head; only the main loop writes tail. */
static volatile uint8_t rx_queue[RX_QUEUE_SIZE];
static volatile uint16_t rx_head;
static volatile uint16_t rx_tail;
static uint8_t rx_byte;
static volatile uint8_t rx_restart;
static uint8_t text[TEXT_SIZE];
static uint16_t text_size;
static uint32_t text_last_tick;
static uint32_t status_last_tick;

static void DebugWrite(const uint8_t *data, uint16_t size)
{
    if (HAL_UART_Transmit(&huart2, data, size, TX_TIMEOUT_MS) != HAL_OK)
    {
        bluetooth_test_stats.tx_failures++;
    }
}

static void Reply(void)
{
    uint8_t frame[8U + TEXT_SIZE + 2U];

    if (text_size == 0U)
    {
        return;
    }

    memcpy(frame, "[STM32] ", 8U);
    memcpy(frame + 8U, text, text_size);
    frame[8U + text_size] = '\r';
    frame[9U + text_size] = '\n';

    /* Transmit in the main loop, leaving the RX interrupt running. */
    if (HAL_UART_Transmit(&huart3, frame, text_size + 10U,
                          TX_TIMEOUT_MS) != HAL_OK)
    {
        bluetooth_test_stats.tx_failures++;
    }

    memcpy(frame, "[BT RX] ", 8U);
    DebugWrite(frame, text_size + 10U);
    text_size = 0U;
}

HAL_StatusTypeDef BluetoothTest_Init(void)
{
    char banner[128];
    int size;
    HAL_StatusTypeDef result;

    result = HAL_UART_Receive_IT(&huart3, &rx_byte, 1U);
    size = snprintf(banner, sizeof(banner),
                    "\r\nBluetooth UART test ready\r\n"
                    "SYSCLK=%" PRIu32 " Hz; UART3=%" PRIu32
                    " 8N1; debug UART2=115200 8N1\r\n",
                    HAL_RCC_GetSysClockFreq(), huart3.Init.BaudRate);
    if ((size > 0) && ((size_t)size < sizeof(banner)))
    {
        DebugWrite((const uint8_t *)banner, (uint16_t)size);
    }
    status_last_tick = HAL_GetTick();
    return result;
}

void BluetoothTest_Poll(void)
{
    uint32_t now;

    if (rx_restart != 0U)
    {
        /* Restart after line errors/overrun without racing the RX callback. */
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        (void)HAL_UART_AbortReceive(&huart3);
        rx_restart = 0U;
        if (HAL_UART_Receive_IT(&huart3, &rx_byte, 1U) != HAL_OK)
        {
            rx_restart = 1U;
        }
        __set_PRIMASK(primask);
    }

    while (rx_tail != rx_head)
    {
        uint8_t value = rx_queue[rx_tail];
        rx_tail = (uint16_t)((rx_tail + 1U) % RX_QUEUE_SIZE);

        /* Apply commands immediately, without waiting for a line ending. */
        if (value == '1')
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
        }
        else if (value == '0')
        {
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
        }

        if ((value == '\r') || (value == '\n'))
        {
            Reply();
        }
        else
        {
            text[text_size++] = value;
            text_last_tick = HAL_GetTick();
            if (text_size == TEXT_SIZE)
            {
                Reply();
            }
        }
    }

    now = HAL_GetTick();
    /* Works with phone apps that send text without a line ending. */
    if ((text_size != 0U) && ((uint32_t)(now - text_last_tick) >= TEXT_IDLE_MS))
    {
        Reply();
    }

    if ((uint32_t)(now - status_last_tick) >= STATUS_PERIOD_MS)
    {
        char status[128];
        int size;
        status_last_tick = now;
        size = snprintf(status, sizeof(status),
                        "[STAT] rx=%" PRIu32 " dropped=%" PRIu32
                        " errors=%" PRIu32 " tx_fail=%" PRIu32 "\r\n",
                        bluetooth_test_stats.rx_bytes,
                        bluetooth_test_stats.rx_dropped,
                        bluetooth_test_stats.uart_errors,
                        bluetooth_test_stats.tx_failures);
        if ((size > 0) && ((size_t)size < sizeof(status)))
        {
            DebugWrite((const uint8_t *)status, (uint16_t)size);
        }
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
    uint16_t next;
    if (uart->Instance != USART3)
    {
        return;
    }

    bluetooth_test_stats.rx_bytes++;
    next = (uint16_t)((rx_head + 1U) % RX_QUEUE_SIZE);
    if (next != rx_tail)
    {
        rx_queue[rx_head] = rx_byte;
        rx_head = next;
    }
    else
    {
        bluetooth_test_stats.rx_dropped++;
    }

    /* HAL's one-byte receive must be rearmed after every byte. */
    if (HAL_UART_Receive_IT(uart, &rx_byte, 1U) != HAL_OK)
    {
        rx_restart = 1U;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart->Instance == USART3)
    {
        bluetooth_test_stats.uart_errors++;
        bluetooth_test_stats.last_uart_error = uart->ErrorCode;
        rx_restart = 1U;
    }
}
