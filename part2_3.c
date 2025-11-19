#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <math.h>
#include "uart.h"
#include "i2c.h"
#include "imu.h"

#define STEP_THRESHOLD   0.3f     // Adjust this as needed
#define DEBOUNCE_MS      500       // Minimum delay between steps
#define ALPHA            0.90f     // High-pass filter factor

int main(void)
{
    uart_init();
    printf("UART Initialized.\r\n");

    // Initialize IMU
    printf("Initializing IMU...\r\n");
    if (IMU_init(0x6B) < 0)
    {
        printf("ERROR: IMU not found at address 0x6B!\r\n");
        while (1);
    }

    printf("Pedometer running...\r\n");

    uint8_t buf[6];
    float ax, ay, az;

    uint32_t timestamp_ms = 0;
    uint32_t last_step_time = 0;
    uint32_t step_count = 0;

    float filtered = 0;
    float prev_raw = 0;

    while (1) {

        if (IMU_readAccBytes(buf) == 0) {

            int16_t raw_x = (int16_t)((buf[1] << 8) | buf[0]);
            int16_t raw_y = (int16_t)((buf[3] << 8) | buf[2]);
            int16_t raw_z = (int16_t)((buf[5] << 8) | buf[4]);

            ax = raw_x / 4096.0f;
            ay = raw_y / 4096.0f;
            az = raw_z / 4096.0f;

            // magnitude of acceleration
            float mag = sqrtf(ax*ax + ay*ay + az*az);

            // high-pass filter
            filtered = ALPHA * (filtered + mag - prev_raw);
            prev_raw = mag;

            // Step detection
            if (filtered > STEP_THRESHOLD)
            {
                if (timestamp_ms - last_step_time > DEBOUNCE_MS)
                {
                    step_count++;
                    last_step_time = timestamp_ms;

                    // 🔥 Only print when a step is detected
                    printf("STEP %lu\r\n", step_count);
                }
            }
        }

        _delay_ms(100);   // 10 Hz sampling
        timestamp_ms += 100;
    }
}
