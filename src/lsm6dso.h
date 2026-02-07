#ifndef __LSM6DSO_H__
#define __LSM6DSO_H__

#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <math.h>
#include <stdio.h>

/* Address and Constants */
#define IMU_I2C_ADDR     0x6A
#define LSM6DSO_ACCEL_SENSITIVITY_2G    0.000598f // mg / LSB
#define LSM6DSO_GYRO_SENSITIVITY_250DPS 0.00762f // dps / LSB 

// Registers
#define REG_WHO_AM_I     0x0F
#define REG_CTRL1_XL     0x10   // Accelerometer control register
#define REG_CTRL2_G      0x11   // Gyroscope control register

// Data output registers, we will perform burst reads to fetch all data
#define REG_OUTX_L_XL    0x28   // XL X axis output low
#define REG_OUTX_H_XL    0x29   // XL X axis output high
#define REG_OUTY_L_XL    0x2A   // XL Y axis output low
#define REG_OUTY_H_XL    0x2B   // XL Y axis output high
#define REG_OUTZ_L_XL    0x2C   // XL Z axis output low
#define REG_OUTZ_H_XL    0x2D   // XL Z axis output high

#define REG_OUTX_L_G     0x22   // G X axis output low
#define REG_OUTX_H_G     0x23   // G X axis output high
#define REG_OUTY_L_G     0x24   // G Y axis output low
#define REG_OUTY_H_G     0x25   // G Y axis output high
#define REG_OUTZ_L_G     0x26   // G Z axis output low
#define REG_OUTZ_H_G     0x27   // G Z axis output high

#define VAL_WHO_AM_I     0x6a   // Updated to match the CHIP ID

// Data structure
struct lsm6dso_data {
    int16_t acc[3];     // Acceleration values - x, y, z
    int16_t gyro[3];    // Gyroscope values    - x, y, z
} __packed;

// Functions
int lsm6dso_read_byte(const struct device *dev, uint8_t reg_addr, uint8_t *value);
int lsm6dso_write_byte(const struct device *dev, uint8_t reg_addr, uint8_t value);
int lsm6dso_read_bytes(const struct device *dev, uint8_t reg_addr, uint8_t *values, uint16_t len);
int lsm6dso_setup(const struct device *dev);
int lsm6dso_fetch_raw_data(const struct device *dev, struct lsm6dso_data *data);
void print_lsm6dso_data(struct lsm6dso_data *data);

#endif