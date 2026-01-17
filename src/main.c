#include <zephyr/kernel.h>
#include <stdio.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/logging/log.h>
#include <zephyr/devicetree.h>
#include <math.h>

LOG_MODULE_REGISTER(lsm6dso_i2c_example, LOG_LEVEL_INF);

/* Address and Constants */
#define IMU_I2C_ADDR     0x6A
#define LSM6DSO_ACCEL_SENSITIVITY_2G    0.000598f // mg / LSB
#define LSM6DSO_GYRO_SENSITIVITY_250DPS 0.00762f // dps / LSB 
#define SAMPLING_RATE_HZ 104
#define SAMPLING_INTERVAL_MS (1000 / SAMPLING_RATE_HZ)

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
};

// I2C device
const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c30));

// I2C functions
static int lsm6dso_read_byte(const struct device *dev, uint8_t reg_addr, uint8_t *value)
{
    /* Zephyr API: i2c_reg_read_byte(dev, dev_addr, reg_addr, out_value) */
    return i2c_reg_read_byte(dev, IMU_I2C_ADDR, reg_addr, value);
}

static int lsm6dso_write_byte(const struct device *dev, uint8_t reg_addr, uint8_t value)
{
    /* Zephyr API: i2c_reg_write_byte(dev, dev_addr, reg_addr, value) */
    return i2c_reg_write_byte(dev, IMU_I2C_ADDR, reg_addr, value);
}

static int lsm6dso_read_bytes(const struct device *dev, uint8_t reg_addr, uint8_t *values, uint16_t len)
{
    return i2c_burst_read(dev, IMU_I2C_ADDR, reg_addr, values, len);
}

static int lsm6dso_setup(const struct device *dev)
{
    uint8_t who_am_i = 0;
    int ret;

    ret = lsm6dso_read_byte(dev, REG_WHO_AM_I, &who_am_i);
    if (ret < 0) {
        printf("[ERROR] I2C Read at address 0x%02X Failed: %d\n", IMU_I2C_ADDR, ret);
        return ret;
    }

    if (who_am_i != VAL_WHO_AM_I) {
        printf("[ERROR] Chip ID mismatch! Expected 0x%02X, Got 0x%02X\n", VAL_WHO_AM_I, who_am_i);
        return -1;
    }

    // Set Acceleration control register
    // CTRL1_XL Reg: 0x40: ODR = 104Hz, FS=+-2g
    ret = lsm6dso_write_byte(dev, REG_CTRL1_XL, 0x40);
    if (ret < 0) {
        printf("[ERROR] I2C Write Failed: %d\n", ret);
        return ret;
    }

    // Set the Gyroscope Control Register
    // CTRL2_G Reg: 0x40: ODR = 104Hz, FS=+-2g
    ret = lsm6dso_write_byte(dev, REG_CTRL2_G, 0x40);
    if (ret < 0){
        printf("[ERROR] I2C Write Failed: %d\n", ret);
        return ret;
    }

    printf("[INFO] LSM6DSO Initialized\n");

    return 0;
}


static int lsm6dso_fetch_raw_data(const struct device *dev, struct lsm6dso_data *data)
{
    uint8_t acc_data[6], gyro_data[6];
    int ret;

    // Fetch Accelerometer Data
    ret = lsm6dso_read_bytes(dev, REG_OUTX_L_XL, acc_data, 6);
    if (ret < 0) {
        printf("[ERROR] I2C Read at addr 0x%02X Failed: %d\n", REG_OUTX_L_XL, ret);
        return ret;
    }

    // Fetch Gyroscope Data
    ret = lsm6dso_read_bytes(dev, REG_OUTX_L_G, gyro_data, 6);
    if (ret < 0) {
        printf("[ERROR] I2C Read at addr 0x%02X Failed: %d\n", REG_OUTX_L_XL, ret);
        return ret;
    }

    // Populate the data structure -acceleration
    data->acc[0] = (int16_t)(acc_data[1] << 8 | acc_data[0]);
    data->acc[1] = (int16_t)(acc_data[3] << 8 | acc_data[2]);
    data->acc[2] = (int16_t)(acc_data[5] << 8 | acc_data[4]);

    // Populate the data structure -gyroscope
    data->gyro[0] = (int16_t)(gyro_data[1] << 8 | gyro_data[0]);
    data->gyro[1] = (int16_t)(gyro_data[3] << 8 | gyro_data[2]);
    data->gyro[2] = (int16_t)(gyro_data[5] << 8 | gyro_data[4]);

    return 0;
}

static void print_lsm6dso_data(struct lsm6dso_data *data)
{
    double acc_mg[3], gyro_dps[3];

    // Adjust the raw values
    acc_mg[0] = data->acc[0] * LSM6DSO_ACCEL_SENSITIVITY_2G;
    acc_mg[1] = data->acc[1] * LSM6DSO_ACCEL_SENSITIVITY_2G;
    acc_mg[2] = data->acc[2] * LSM6DSO_ACCEL_SENSITIVITY_2G;

    double mag_acc = sqrt(acc_mg[0] * acc_mg[0] + acc_mg[1] * acc_mg[1] + acc_mg[2] * acc_mg[2]);

    // Adjust the raw gyroscope values
    gyro_dps[0] = data->gyro[0] * LSM6DSO_GYRO_SENSITIVITY_250DPS;
    gyro_dps[1] = data->gyro[1] * LSM6DSO_GYRO_SENSITIVITY_250DPS;
    gyro_dps[2] = data->gyro[2] * LSM6DSO_GYRO_SENSITIVITY_250DPS;

    // Print the values
    printf("% 8.4f\t% 8.4f\t% 8.4f\t% 8.4f\t% 8.4f\t% 8.4f\t% 8.4f\t\n", mag_acc, acc_mg[0], acc_mg[1], acc_mg[2], gyro_dps[0], gyro_dps[1], gyro_dps[2]);
}

int main(void)
{
    k_msleep(2000); // Give the system time to settle

    if (!device_is_ready(i2c_dev)) {
        printf("[ERROR] I2C Device not ready\n");
        return -1;
    }

    lsm6dso_setup(i2c_dev);

    struct lsm6dso_data data;
    int ret;

    int64_t start_time_ms;
    int64_t processing_time_ms;
    int sleep_time_ms;

    while(1)
    {   
        // Start time of the loop
        start_time_ms = k_uptime_get();

        ret = lsm6dso_fetch_raw_data(i2c_dev, &data);
        if (ret < 0) {
            printf("[ERROR] Data Fetch Failed: %d\n", ret);
            return ret;
        }
        
        print_lsm6dso_data(&data);
        processing_time_ms = k_uptime_get() - start_time_ms;
        sleep_time_ms = SAMPLING_INTERVAL_MS - processing_time_ms;
        k_msleep(sleep_time_ms);
    }

    return 0;
}