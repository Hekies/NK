#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "user_ble.h"
#include "user_ble_communicate.h"

#ifdef JX29506_BLE

void user_ble_received_data_handle(uint8_t *data, uint16_t len)
{
    if(data[0] != 0x6A)
    {
        TRACE(0, "ble head is error");
        return;
    }

    switch(data[1])
    {
        case BLE_CMD_MAX_PAYLOAD_SIZE://0x03
        {
            //6a 03 00 00
            if(len == 4)
            {
                TRACE(0, "BLE_CMD_MAX_PAYLOAD_SIZE");
                UserBleMaxPayloadSizeResponse(data);
            }
        }
        break;

        case BLE_CMD_DEVICE_INFORMATION://0x09
        {
            if(len >= 5)
            {
                TRACE(0, "BLE_CMD_DEVICE_INFORMATION");
                UserDeviceInformationResponse(data);
            }
        }
        break;

        case BLE_CMD_BATTERY://0x27
        {
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_BATTERY");
                UserBatteryResponse(data);
            }
        }
        break;

        case BLE_CMD_BATTERY_STATUS://0x28
        {
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_BATTERY_STATUS");
                UserBatteryStatusResponse(data);
            }
        }
        break;

        case BLE_CMD_BLUETOOTH_FEATURE_CONTROL://0x42
        {
            //6a 42 00 00 00
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_BLUETOOTH_FEATURE_CONTROL");
                UserBluetoothFeatureControlResponse(data);
            }
        }
        break;

        case BLE_CMD_GRAPHIC_EQUALIZER://0x44
        {
            //6a 44 01 00 02
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_GRAPHIC_EQUALIZER");
                UserGraphicEqualizerResponse(data);
            }
        }
        break;

        case BLE_CMD_LOW_LATENCY_MODE://0x46
        {
            //6a 46 01 00 00
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_LOW_LATENCY_MODE");
                UserLowLatencyModeResponse(data);
            }
        }
        break;

        case BLE_CMD_BLUETOOTH_SINK_CONTROL://0x60
        {
            if(len >= 5)
            {
                TRACE(0, "BLE_CMD_BLUETOOTH_SINK_CONTROL");
                UserBluetoothSinkResponse(data);
            }
        }
        break;

        //pass
        case BLE_CMD_FACTORY_RESET://0x9b
        {
            //6a 9b 01 00 01
            if(len == 5)
            {
                TRACE(0, "BLE_CMD_FACTORY_RESET");
                UserFactoryResetResponse(data);
            }
        }
        break;

        //pass
        case BLE_CMD_SXFI_PROTOCOL_TUNNEL://0xaa
        {
            TRACE(0,"BLE_CMD_SXFI_PROTOCOL_TUNNEL");
            UserBleSifiProtocolTunnelResponse(data, len);
        }
        break;

        default: break;
    }
}
#endif