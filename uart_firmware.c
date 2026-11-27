/* PROJECT TITLE : UART Communication Firmware Simulator
 * TASK         : Week 2 - Firmware Development and Implementation
 * LANGUAGE     : C*/

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define UART_BUFFER_SIZE 64

#define DEFAULT_BAUD_RATE 9600
#define DEFAULT_DATA_BITS 8
#define DEFAULT_STOP_BITS 1

typedef enum
{
    UART_OK = 0,
    UART_ERROR_INVALID_BAUD,
    UART_ERROR_INVALID_DATA_BITS,
    UART_ERROR_INVALID_STOP_BITS,
    UART_ERROR_BUFFER_FULL,
    UART_ERROR_BUFFER_EMPTY,
    UART_ERROR_NOT_INITIALIZED
} UART_Error;

/* ---------------- CIRCULAR BUFFER ---------------- */

typedef struct
{
    uint8_t data[UART_BUFFER_SIZE];

    uint16_t head;
    uint16_t tail;
    uint16_t count;

} UART_Buffer;

typedef struct
{
    uint32_t baud_rate;
    uint8_t data_bits;
    uint8_t stop_bits;

} UART_Config;

typedef struct
{
    UART_Config config;

    UART_Buffer tx_buffer;
    UART_Buffer rx_buffer;

    bool initialized;

    UART_Error last_error;

    uint32_t transmitted_bytes;
    uint32_t received_bytes;

} UART_Device;

/* Simulated UART hardware instance */

static UART_Device uart1;

void Buffer_Init(UART_Buffer *buffer);

bool Buffer_Write(UART_Buffer *buffer, uint8_t data);

bool Buffer_Read(UART_Buffer *buffer, uint8_t *data);

bool Buffer_IsFull(UART_Buffer *buffer);

bool Buffer_IsEmpty(UART_Buffer *buffer);

bool UART_Init(UART_Device *uart, UART_Config config);

bool UART_Transmit(UART_Device *uart, uint8_t data);

bool UART_SendString(UART_Device *uart, const char *message);

bool UART_Receive(UART_Device *uart, uint8_t *data);

bool UART_TransferPendingData(UART_Device *uart);

void UART_PrintStatus(UART_Device *uart);

const char *UART_GetErrorString(UART_Error error);

void Run_TestCases(void);

void Buffer_Init(UART_Buffer *buffer)
{
    buffer->head = 0;
    buffer->tail = 0;
    buffer->count = 0;
}

bool Buffer_IsFull(UART_Buffer *buffer)
{
    return (buffer->count == UART_BUFFER_SIZE);
}

bool Buffer_IsEmpty(UART_Buffer *buffer)
{
    return (buffer->count == 0);
}

bool Buffer_Write(UART_Buffer *buffer, uint8_t data)
{
    if (Buffer_IsFull(buffer))
    {
        return false;
    }

    buffer->data[buffer->head] = data;

    buffer->head = (buffer->head + 1) % UART_BUFFER_SIZE;

    buffer->count++;

    return true;
}

bool Buffer_Read(UART_Buffer *buffer, uint8_t *data)
{
    if (Buffer_IsEmpty(buffer))
    {
        return false;
    }

    *data = buffer->data[buffer->tail];

    buffer->tail = (buffer->tail + 1) % UART_BUFFER_SIZE;

    buffer->count--;

    return true;
}

bool UART_Init(UART_Device *uart, UART_Config config)
{
    uart->initialized = false;

    if (config.baud_rate == 0)
    {
        uart->last_error = UART_ERROR_INVALID_BAUD;
        return false;
    }

    if (config.data_bits < 5 || config.data_bits > 8)
    {
        uart->last_error = UART_ERROR_INVALID_DATA_BITS;
        return false;
    }

    if (config.stop_bits < 1 || config.stop_bits > 2)
    {
        uart->last_error = UART_ERROR_INVALID_STOP_BITS;
        return false;
    }

    uart->config = config;

    Buffer_Init(&uart->tx_buffer);
    Buffer_Init(&uart->rx_buffer);

    uart->transmitted_bytes = 0;
    uart->received_bytes = 0;

    uart->initialized = true;

    uart->last_error = UART_OK;

    printf("\nUART initialized successfully!\n");

    printf("Baud Rate : %lu bps\n",
           (unsigned long)config.baud_rate);

    printf("Data Bits : %u\n", config.data_bits);

    printf("Stop Bits : %u\n", config.stop_bits);

    return true;
}

bool UART_Transmit(UART_Device *uart, uint8_t data)
{
    if (!uart->initialized)
    {
        uart->last_error = UART_ERROR_NOT_INITIALIZED;
        return false;
    }

    if (!Buffer_Write(&uart->tx_buffer, data))
    {
        uart->last_error = UART_ERROR_BUFFER_FULL;
        return false;
    }

    uart->transmitted_bytes++;

    uart->last_error = UART_OK;

    return true;
}

bool UART_SendString(UART_Device *uart, const char *message)
{
    if (!uart->initialized)
    {
        uart->last_error = UART_ERROR_NOT_INITIALIZED;
        return false;
    }

    if (message == NULL)
    {
        return false;
    }

    while (*message != '\0')
    {
        if (!UART_Transmit(uart, (uint8_t)*message))
        {
            return false;
        }

        message++;
    }

    return true;
}

bool UART_TransferPendingData(UART_Device *uart)
{
    uint8_t data;

    if (!uart->initialized)
    {
        uart->last_error = UART_ERROR_NOT_INITIALIZED;
        return false;
    }

    while (!Buffer_IsEmpty(&uart->tx_buffer))
    {
        // Prevent data loss if receiver buffer is full
        if (Buffer_IsFull(&uart->rx_buffer))
        {
            uart->last_error = UART_ERROR_BUFFER_FULL;
            return false;
        }

        Buffer_Read(&uart->tx_buffer, &data);

        Buffer_Write(&uart->rx_buffer, data);
    }

    uart->last_error = UART_OK;

    return true;
}

bool UART_Receive(UART_Device *uart, uint8_t *data)
{
    if (!uart->initialized)
    {
        uart->last_error = UART_ERROR_NOT_INITIALIZED;
        return false;
    }

    if (data == NULL)
    {
        return false;
    }

    if (!Buffer_Read(&uart->rx_buffer, data))
    {
        uart->last_error = UART_ERROR_BUFFER_EMPTY;
        return false;
    }

    uart->received_bytes++;

    uart->last_error = UART_OK;

    return true;
}

const char *UART_GetErrorString(UART_Error error)
{
    switch (error)
    {
        case UART_OK:
            return "No Error";

        case UART_ERROR_INVALID_BAUD:
            return "Invalid Baud Rate";

        case UART_ERROR_INVALID_DATA_BITS:
            return "Invalid Data Bits";

        case UART_ERROR_INVALID_STOP_BITS:
            return "Invalid Stop Bits";

        case UART_ERROR_BUFFER_FULL:
            return "Buffer Overflow / Buffer Full";

        case UART_ERROR_BUFFER_EMPTY:
            return "Receive Buffer Empty";

        case UART_ERROR_NOT_INITIALIZED:
            return "UART Not Initialized";

        default:
            return "Unknown Error";
    }
}

void UART_PrintStatus(UART_Device *uart)
{
    printf("\n--------- UART STATUS ---------\n");

    printf("Initialization : %s\n",
           uart->initialized ? "READY" : "NOT READY");

    printf("Baud Rate      : %lu\n",
           (unsigned long)uart->config.baud_rate);

    printf("Transmitted    : %lu bytes\n",
           (unsigned long)uart->transmitted_bytes);

    printf("Received       : %lu bytes\n",
           (unsigned long)uart->received_bytes);

    printf("TX Buffer      : %u / %u\n",
           uart->tx_buffer.count, UART_BUFFER_SIZE);

    printf("RX Buffer      : %u / %u\n",
           uart->rx_buffer.count, UART_BUFFER_SIZE);

    printf("Last Error     : %s\n",
           UART_GetErrorString(uart->last_error));

    printf("--------------------------------\n");
}

static int tests_passed = 0;
static int tests_failed = 0;

// Display test result
void Check_Result(const char *test_name, bool result)
{
    if (result)
    {
        printf("[PASS] %s\n", test_name);
        tests_passed++;
    }
    else
    {
        printf("[FAIL] %s\n", test_name);
        tests_failed++;
    }
}

void Run_TestCases(void)
{
    uint8_t received_data;

    UART_Config valid_config =
    {
        DEFAULT_BAUD_RATE,
        DEFAULT_DATA_BITS,
        DEFAULT_STOP_BITS
    };

    printf("\n========== UART TESTING ==========\n");

    // TEST 1: UART initialization
    Check_Result(
        "UART Initialization",
        UART_Init(&uart1, valid_config)
    );

    // TEST 2: Data transmission
    Check_Result(
        "Single Byte Transmission",
        UART_Transmit(&uart1, 'A')
    );

    // TEST 3: Hardware data transfer
    Check_Result(
        "Transmitter to Receiver Transfer",
        UART_TransferPendingData(&uart1)
    );

    // TEST 4: Data reception
    Check_Result(
        "Single Byte Reception",
        UART_Receive(&uart1, &received_data) &&
        received_data == 'A'
    );

    // TEST 5: String transmission
    Check_Result(
        "String Transmission",
        UART_SendString(&uart1, "HELLO UART")
    );

    // TEST 6: String transfer
    Check_Result(
        "String Data Transfer",
        UART_TransferPendingData(&uart1)
    );

    // TEST 7: String reception
    bool string_received = true;

    const char expected[] = "HELLO UART";

    for (int i = 0; expected[i] != '\0'; i++)
    {
        if (!UART_Receive(&uart1, &received_data) ||
            received_data != (uint8_t)expected[i])
        {
            string_received = false;
            break;
        }
    }

    Check_Result("String Reception Verification", string_received);

    // TEST 8: Empty receive buffer error
    bool empty_result = UART_Receive(&uart1, &received_data);

    Check_Result(
        "Empty Receive Buffer Detection",
        !empty_result &&
        uart1.last_error == UART_ERROR_BUFFER_EMPTY
    );

    // TEST 9: Invalid baud rate detection
    UART_Config invalid_config =
    {
        0, 8, 1
    };

    bool invalid_result = UART_Init(&uart1, invalid_config);

    Check_Result(
        "Invalid Baud Rate Detection",
        !invalid_result &&
        uart1.last_error == UART_ERROR_INVALID_BAUD
    );

    // TEST 10: Buffer overflow detection
    UART_Init(&uart1, valid_config);

    bool buffer_test = true;

    for (int i = 0; i < UART_BUFFER_SIZE; i++)
    {
        if (!UART_Transmit(&uart1, 'X'))
        {
            buffer_test = false;
            break;
        }
    }

    bool overflow_detected =
        !UART_Transmit(&uart1, 'Y') &&
        uart1.last_error == UART_ERROR_BUFFER_FULL;

    Check_Result(
        "Transmit Buffer Overflow Detection",
        buffer_test && overflow_detected
    );

    // Display final test summary
    printf("\n========== TEST SUMMARY ==========\n");

    printf("Total Tests : %d\n",
           tests_passed + tests_failed);

    printf("Passed      : %d\n", tests_passed);

    printf("Failed      : %d\n", tests_failed);

    printf("=================================\n");

    UART_PrintStatus(&uart1);
}

int main(void)
{
    printf("\n");
    printf("========================================\n");
    printf("   UART COMMUNICATION FIRMWARE SIMULATOR\n");
    printf("========================================\n");

    Run_TestCases();

    printf("\nFirmware simulation completed.\n");

    return 0;
}
