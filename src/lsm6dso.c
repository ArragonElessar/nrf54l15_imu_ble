#include "lsm6dso.h"

// I2C functions
int lsm6dso_read_byte(const struct device *dev, uint8_t reg_addr, uint8_t *value)
{
    /* Zephyr API: i2c_reg_read_byte(dev, dev_addr, reg_addr, out_value) */
    return i2c_reg_read_byte(dev, IMU_I2C_ADDR, reg_addr, value);
}

int lsm6dso_write_byte(const struct device *dev, uint8_t reg_addr, uint8_t value)
{
    /* Zephyr API: i2c_reg_write_byte(dev, dev_addr, reg_addr, value) */
    return i2c_reg_write_byte(dev, IMU_I2C_ADDR, reg_addr, value);
}

int lsm6dso_read_bytes(const struct device *dev, uint8_t reg_addr, uint8_t *values, uint16_t len)
{
    return i2c_burst_read(dev, IMU_I2C_ADDR, reg_addr, values, len);
}

int lsm6dso_setup(const struct device *dev)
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


int lsm6dso_fetch_raw_data(const struct device *dev, struct lsm6dso_data *data)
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

void print_lsm6dso_data(struct lsm6dso_data *data)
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