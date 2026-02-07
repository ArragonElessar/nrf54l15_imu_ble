#include <zephyr/kernel.h>
#include <stdio.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>
#include <zephyr/sys/printk.h>
#include <stddef.h>
#include <zephyr/types.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/hci.h>
#include <zephyr/bluetooth/uuid.h>

#include "lsm6dso.h"

/* Address and Constants */
#define SAMPLING_RATE_HZ 2
#define SAMPLING_INTERVAL_MS (1000 / SAMPLING_RATE_HZ)

// I2C device
const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c30));

// BLE Data Definitions
struct lsm6dso_data data; // This contains acceleration & gyroscope data
uint8_t ble_data[2 + sizeof(data)];

static const struct bt_data ad[] = {
    BT_DATA(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR, sizeof(uint8_t)), // Set BLE Flags
    BT_DATA(BT_DATA_NAME_COMPLETE, "IMU", 3), // Name of the service
    BT_DATA(BT_DATA_MANUFACTURER_DATA, ble_data, sizeof(ble_data))
};


int main(void)
{
    k_msleep(2000); // Give the system time to settle

    if (!device_is_ready(i2c_dev)) {
        printf("[ERROR] I2C Device not ready\n");
        return -1;
    }

    // Set up the LSM6DSO sensor. 
    lsm6dso_setup(i2c_dev);

    // Set up the BLE broadcaster
    int err;
    err = bt_enable(NULL);
    if (err) {
        printf("[ERROR] Bluetooth init failed (err %d)\n", err);
        return err;
    }

    // Start Advertising BLE Data
    err = bt_le_adv_start(BT_LE_ADV_NCONN, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        printf("[ERROR] Advertising failed to start (err %d)\n", err);
        return err;
    }

    printf("IMU & BLE Broadcaster setup!");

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
        
        // Send these bytes over as an advertising packet, of type Manufacturing data
        ble_data[0] = 0xff;
        ble_data[1] = 0xAB;
        memcpy(&ble_data[2], &data, sizeof(data)); // For now, only send out acceleration data

        // Notify the updates
        err = bt_le_adv_update_data(ad, ARRAY_SIZE(ad), NULL, 0);
        
        if(err == -11)
        {
            printf("[ERROR] Trying to update BLE Data too fast, try again later\n");
        }
        else if(err){
            printf("[ERROR] Advertising update failed (err %d)\n", err);
            return err;
        }

        processing_time_ms = k_uptime_get() - start_time_ms;
        sleep_time_ms = SAMPLING_INTERVAL_MS - processing_time_ms;
        k_msleep(sleep_time_ms);
    }

    return 0;
}