#include <zephyr/kernel.h>
#include <stdio.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/devicetree.h>

#include "lsm6dso.h"

/* Address and Constants */
#define SAMPLING_RATE_HZ 5
#define SAMPLING_INTERVAL_MS (1000 / SAMPLING_RATE_HZ)

// I2C device
const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c30));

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