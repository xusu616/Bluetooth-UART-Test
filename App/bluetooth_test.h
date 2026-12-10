#ifndef BLUETOOTH_TEST_H
#define BLUETOOTH_TEST_H

#include "stm32f1xx_hal.h"

/* Inspect in GDB if no USB-to-UART adapter is connected. */
typedef struct
{
    uint32_t rx_bytes;
    uint32_t rx_dropped;
    uint32_t uart_errors;
    uint32_t last_uart_error;
    uint32_t tx_failures;
} BluetoothTestStats;

extern volatile BluetoothTestStats bluetooth_test_stats;

HAL_StatusTypeDef BluetoothTest_Init(void);
void BluetoothTest_Poll(void);

#endif
