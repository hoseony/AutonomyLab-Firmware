#ifndef LSM6DSOX_H
#define LSM6DSOX_H

#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

// PICO 2 Pinout: https://pip-assets.raspberrypi.com/categories/1005-raspberry-pi-pico-2/documents/RP-008301-DS-1-Pico-2-Pinout.pdf

/*
    Selected IMU: LSM6DSOX
    Datasheet: https://www.st.com/resource/en/datasheet/lsm6dsox.pdf
*/

#define MISO 16 // RX
#define CSn 17
#define SCK 18
#define MOSI 19 // TX
#define SPI_CORE spi0
#define SPI_CLK_FREQ 400000

// Identification register (Should return 0x6c)
#define WHO_AM_I    0x0F

// Control Registers
#define CTRL1_X     0x10    // Accelerometer Control (ODR, Full-Scale, Bandwidth)
#define CTRL2_G     0x11    // Gyroscope Control (ODR, Full-Scale)
#define CTRL3_C     0x12    // Common Control (BDU, IF_INC, Reset, etc.)

// Gyroscope Output Registers (Low and High bytes for each axis)
#define OUTX_L_G         0x22  // Gyro X-axis low byte

// Defined in the .c file
extern uint8_t imu_raw_buf[12];
extern int16_t gyro_raw[3];
extern int16_t accel_raw[3];
extern float gyro[3];
extern float accel[3];

void spi_core_init(spi_inst_t *spi_inst, uint8_t miso, uint8_t mosi, uint8_t sck, uint8_t cs);
int reg_read(spi_inst_t *spi_inst, const uint8_t cs, uint8_t reg, uint8_t *buf, const uint8_t nbytes);
void reg_write(spi_inst_t *spi_inst, const uint8_t cs, uint8_t reg, const uint8_t data);
int imu_init(void);
void read_imu(void);

#endif // LSM6DSOX_H