#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include "uart.h"
#include "i2c.h"
#include "imu.h"

int main(void)
{
    uart_init();
    printf("UART Initialized.\r\n");

    // Initialize IMU
    printf("Initializing IMU...\r\n");
    if (IMU_init(0x6B) < 0)
    {
        printf("ERROR: IMU not found at address 0x6B!\r\n");
        printf("Check wiring: SDA->PC4, SCL->PC5, 3.3V, GND\r\n");
        while (1);
    }

    printf("IMU Ready! Outputting CSV at 10Hz...\r\n");

    uint8_t buf[6];
    float ax, ay, az;

    uint32_t timestamp_ms = 0;

    // Print CSV header once
    printf("timestamp_ms,X,Y,Z\r\n");

    while (1) {

        if (IMU_readAccBytes(buf) == 0) {

            int16_t raw_x = (int16_t)((buf[1] << 8) | buf[0]);
            int16_t raw_y = (int16_t)((buf[3] << 8) | buf[2]);
            int16_t raw_z = (int16_t)((buf[5] << 8) | buf[4]);

            ax = raw_x / 4096.0f;
            ay = raw_y / 4096.0f;
            az = raw_z / 4096.0f;

            // CSV formatted output
            printf("%lu,%.3f,%.3f,%.3f\r\n",
                   timestamp_ms, ax, ay, az);
        }
        else {
            printf("I2C ERROR\r\n");
        }

        _delay_ms(100);   // 100 ms = 10 Hz
        timestamp_ms += 100;
    }
}
