#include <avr/io.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "uart.h"

// -------------------------------------------------------------
// UART Initialization
// -------------------------------------------------------------
void uart_init(void)
{
    // Set baud rate
    UBRR0H = (unsigned char)(UART_BAUD_PRESCALER >> 8);
    UBRR0L = (unsigned char)(UART_BAUD_PRESCALER);

    // Enable RX + TX
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);

    // Frame format: 8 data bits, 2 stop bits
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);  // 8-bit
    UCSR0C |= (1 << USBS0);                  // 2 stop bits

    // Redirect stdio
    __init_stdout(uart_send);
    __init_stdin(uart_receive);
}

// -------------------------------------------------------------
// UART Send
// -------------------------------------------------------------
int uart_send(char data, FILE *stream)
{
    while (!(UCSR0A & (1 << UDRE0)));  // Wait until buffer is empty
    UDR0 = data;
    return 0;
}

// -------------------------------------------------------------
// UART Receive
// -------------------------------------------------------------
int uart_receive(FILE *stream)
{
    while (!(UCSR0A & (1 << RXC0)));   // Wait for data
    return UDR0;
}

// -------------------------------------------------------------
// Line Ending Detection (debug helper)
// -------------------------------------------------------------
void determine_line_ending(void)
{
    char c;
    printf("Press Enter to detect line ending...\n");

    while (1)
    {
        c = uart_receive(NULL);

        if (c == '\r')
            printf("Detected: CR (\\r)\n");
        else if (c == '\n')
            printf("Detected: LF (\\n)\n");
        else
            printf("Unknown character: 0x%02X\n", c);
    }
}

// -------------------------------------------------------------
// uart_scanf — supports %d, %s, %c
// User must #define CR / LF / CRLF and MAX_STRING_LENGTH
// -------------------------------------------------------------
#if defined(CR) || defined(LF) || defined(CRLF)

#ifndef MAX_STRING_LENGTH
#error "MAX_STRING_LENGTH undefined"
#endif

void uart_scanf(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    const char *p = format;
    char buffer[MAX_STRING_LENGTH];
    int index = 0;
    char c;

    while (*p)
    {
        if (*p == '%')
        {
            p++;
            switch (*p)
            {
                case 'd':   // integer
                {
                    int value = 0;
                    while (1)
                    {
                        c = uart_receive(NULL);

                        if (c >= '0' && c <= '9')
                        {
                            value = value * 10 + (c - '0');
                        }
#if defined(CR) || defined(CRLF)
                        else if (c == '\r')
                        {
#ifdef CRLF
                            uart_receive(NULL);  // consume LF
#endif
                            break;
                        }
#endif
#ifdef LF
                        else if (c == '\n')
                            break;
#endif
                    }
                    int *ptr = va_arg(args, int *);
                    *ptr = value;
                    break;
                }

                case 's':   // string
                {
                    index = 0;
                    while (1)
                    {
                        c = uart_receive(NULL);

#if defined(CR) || defined(CRLF)
                        if (c == '\r')
                        {
#ifdef CRLF
                            uart_receive(NULL);
#endif
                            break;
                        }
#endif
#ifdef LF
                        if (c == '\n')
                            break;
#endif
                        if (index < MAX_STRING_LENGTH - 1)
                            buffer[index++] = c;
                    }

                    buffer[index] = '\0';
                    char *str_ptr = va_arg(args, char *);
                    strcpy(str_ptr, buffer);
                    break;
                }

                case 'c':   // single char
                {
                    while (1)
                    {
                        c = uart_receive(NULL);

#if defined(CR) || defined(CRLF)
                        if (c == '\r')
                        {
#ifdef CRLF
                            uart_receive(NULL);
#endif
                            continue;   // skip CR/LF
                        }
#endif
#ifdef LF
                        if (c == '\n')
                            continue;
#endif
                        char *char_ptr = va_arg(args, char *);
                        *char_ptr = c;
                        break;
                    }
                    break;
                }
            }
        }
        p++;
    }

    va_end(args);
}

#else
#error "No line termination defined! Use #define CR, LF, or CRLF"
#endif
