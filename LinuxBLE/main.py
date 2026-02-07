import asyncio
from bleak import BleakScanner
from bleak.backends.device import BLEDevice
from bleak.backends.scanner import AdvertisementData
import struct

async def detection_callback(device: BLEDevice, advertisement_data: AdvertisementData):
    
    if device.name == "IMU":
        print(f"Device found: {device.name} ({device.address})")
        print(f"  RSSI: {device.rssi}")
        print(f"  Service UUIDs: {advertisement_data.service_uuids}")
        for key, value in advertisement_data.manufacturer_data.items():
            data = struct.unpack('<hhhhhh', value)
            print(f"Acc: {data[0]}, {data[1]}, {data[2]}")
            print(f"Gyro: {data[3]}, {data[4]}, {data[5]}")

        # print(f"  Manufacturer Data: {advertisement_data.manufacturer_data}")
        # print(f"  Service Data: {advertisement_data.service_data}")
        # You can access other properties like tx_power, local_name, etc.

async def scan_with_callback():
    print("Scanning for BLE devices with a callback...")
    # The callback will be called for each advertisement received
    async with BleakScanner(detection_callback=detection_callback):
        await asyncio.sleep(10.0) # Scan for 10 seconds

if __name__ == "__main__":
    asyncio.run(scan_with_callback())
