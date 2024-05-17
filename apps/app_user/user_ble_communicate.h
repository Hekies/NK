#ifndef USER_BLE_COMMUNICATE_H
#define USER_BLE_COMMUNICATE_H

#ifdef __cplusplus
extern "C" {
#endif

#define ACK_DATA_LEN 7
#define USER_BLE_HEAD 0x6A

#define USER_BLE_SET_OPERATION          0x04
#define USER_BLE_OPERATION_IND_DATA0              0x05
#define USER_BLE_OPERATION_IND_DATA1              0x06
#define USER_BLE_OPERATION_IND_DATA2              0x07
#define USER_BLE_OPERATION_IND_DATA3              0x08
#define USER_BLE_OPERATION_IND_DATA4              0x09
#define USER_BLE_OPERATION_IND_DATA5              0x0A
#define USER_BLE_OPERATION_IND_DATA6              0x0B

#define USER_BLE_IND_HEAD               0x00
#define USER_BLE_IND_CMD                0x01
#define USER_BLE_IND_PAYLOAD_LENGTH0    0x02
#define USER_BLE_IND_PAYLOAD_LENGTH1    0x03
#define USER_BLE_IND_DATA0              0x04
#define USER_BLE_IND_DATA1              0x05
#define USER_BLE_IND_DATA2              0x06
#define USER_BLE_IND_DATA3              0x07
#define USER_BLE_IND_DATA4              0x08
#define USER_BLE_IND_DATA5              0x09
#define USER_BLE_IND_DATA6              0x0A
#define USER_BLE_IND_DATA7              0x0B
#define USER_BLE_IND_DATA8              0x0C
#define USER_BLE_IND_DATA9              0x0D
#define USER_BLE_IND_DATA10             0x0E
#define USER_BLE_IND_DATA11             0x0F
#define USER_BLE_IND_DATA12             0x10
#define USER_BLE_IND_DATA13             0x11
#define USER_BLE_IND_DATA14             0x12
#define USER_BLE_IND_DATA15             0x13
#define USER_BLE_IND_DATA16             0x14
#define USER_BLE_IND_DATA17             0x15
#define USER_BLE_IND_DATA18             0x16
#define USER_BLE_IND_DATA19             0x17
#define USER_BLE_IND_DATA20             0x18
#define USER_BLE_IND_DATA21             0x19
#define USER_BLE_IND_DATA22             0x1A
#define USER_BLE_IND_DATA23             0x1B
#define USER_BLE_IND_DATA24             0x1C
#define USER_BLE_IND_DATA25             0x1D

#define STATE_TAB   \
    X_MACRO(BLE_CMD_ACKNOWLEDGE_FROM_DEVICE , 0x02) \
    X_MACRO(BLE_CMD_MAX_PAYLOAD_SIZE , 0x03) \
    X_MACRO(BLE_CMD_DEVICE_INFORMATION , 0x09) \
    X_MACRO(BLE_CMD_BATTERY , 0x27) \
    X_MACRO(BLE_CMD_BATTERY_STATUS , 0x28) \
    X_MACRO(BLE_CMD_BLUETOOTH_FEATURE_CONTROL , 0x42) \
    X_MACRO(BLE_CMD_GESTURE_CONTROL , 0x43) \
    X_MACRO(BLE_CMD_GRAPHIC_EQUALIZER , 0x44) \
    X_MACRO(BLE_CMD_LOW_LATENCY_MODE , 0x46) \
    X_MACRO(BLE_CMD_AUDIO_PROMPT , 0x48) \
    X_MACRO(BLE_CMD_BLUETOOTH_SINK_CONTROL ,0x60) \
    X_MACRO(BLE_CMD_FACTORY_RESET , 0x9B) \
    X_MACRO(BLE_CMD_SXFI_PROTOCOL_TUNNEL , 0xAA)

typedef enum
{
    #define X_MACRO(a, b) a = b,
    STATE_TAB
    #undef X_MACRO
}user_ble_cmd;

typedef enum
{
    BLE_STATUS_GENERAL_SUCCESS = 0x00,
    BLE_STATUS_GENERAL_FAILURE = 0x80,
    BLE_STATUS_NOT_SUPPORTED = 0x81,
    BLE_STATUS_INVALID_PARAMETER = 0x83,
    BLE_STATUS_NUM,
}user_ble_status;

typedef enum
{
    GET_AUDIO_PROMPT_QUERY_CMD_LENGTH = 0x06,
}Audio_Prompt_Length;

typedef enum
{
    SET_GESTURE_CONTROL_CMD_LENGTH = 0x0d,
}Gesture_Control_Length;

typedef enum
{
    GET_GRAPHIC_EQUALIZER_QUERY_CMD_LENGTH = 0x05,
    GET_TOTAL_NUMBER_OFBANDS_AVAILABLE_CMD_LENGTH = 0x05,
    GET_BAND_RANG_QUERY_CMD_LENGTH = 0x05,
    GET_INDIVIDUAL_BAND_LEVEL_QUERY_CMD_LENGTH = 0x06,
    GET_ALL_BANDS_LEVEL_QUERY_CMD_LENGTH = 0x05,
    SET_INDIVIDUAL_BAND_LEVEL_CMD_LENGTH = 0x0b,
    SET_ALL_GRAPHIC_EQUALIZER_BAND_LEVEL_CMD_LENGTH = 0x39,
}Graphic_Equalizer_Length;

typedef struct
{
    uint8_t bt_fearure_control_cb;
    uint8_t GraphicEqualizerFlag;
    uint8_t AudioPromptFlag;
    uint8_t LowLatencyFlag;
    uint8_t latency_flag;
    uint8_t bt_sink_set;
    uint8_t bt_state_cb;
    user_ble_status ble_status;
    uint8_t nt_manual;
}user_ble_cmd_rsp_s;
extern user_ble_cmd_rsp_s ble_cmd_rsp;

void UserBleMaxPayloadSizeResponse(uint8_t *data);
void UserDeviceInformationResponse(uint8_t *data);
void UserBatteryResponse(uint8_t *data);
void UserBatteryStatusResponse(uint8_t *data);
void UserBluetoothFeatureControlResponse(uint8_t *data);
void UserGestureControlResponse(uint8_t *data, uint16_t length);
void UserGraphicEqualizerResponse(uint8_t *data, uint16_t length);
void UserLowLatencyModeResponse(uint8_t *data);
void UserAudioPromptResponse(uint8_t *data, uint16_t length);
void UserBluetoothSinkResponse(uint8_t *data);
void UserFactoryResetResponse(uint8_t *data);
void UserBleSifiProtocolTunnelResponse(uint8_t *data, uint16_t len);

int user_lowlatency_mode_set(uint8_t onoff);
int user_lowlatency_mode_get(uint8_t *valuePtr);

void UserAcknowledgeFromDeviceResponse(uint8_t *data, uint16_t len, user_ble_status ble_status);

void user_audio_prompt_set(uint8_t onoff);

user_ble_status UserGraphicEqualizerOnOffGet(uint8_t current_user_eq, uint8_t *state);
user_ble_status UserGraphicEqualizerOnOffSet(uint8_t current_user_eq, uint8_t state);
void setEQ(void);

void UserBatteryOperation_3_Response(uint8_t *data);
#ifdef __cplusplus
}
#endif

#endif