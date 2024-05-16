#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "user_ble.h"
#include "user_ble_communicate.h"
#include "cmsis_os.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_middleware.h"
#include "ble_datapath.h"
#include "apps.h"
#include "user_flash.h"
#include "hal_bootmode.h"
#include "app_tws_ibrt_conn_api.h"
#include "app_ui_api.h"
#include "earbud_ux_api.h"
#ifdef JX29506_BLE

#define BLE_CMD_MAX_PAYLOAD_SIZE_LENGTH 4
#define BLE_CMD_DEVICE_INFORMATION_MIN_LENGTN 5
#define BLE_CMD_BATTERY_LENGTH 5
#define BLE_CMD_BATTERY_STATUS_LENGTH 5
#define BLE_CMD_BLUETOOTH_FEATURE_CONTROL_LENGTH 4
#define BLE_CMD_GRAPHIC_EQUALIZER_LENGTH 5
#define BLE_CMD_LOW_LATENCY_MODE_MIN_LENGTH 5
#define BLE_CMD_BLUETOOTH_SINK_CONTROL_MIN_LENGTH 5
#define BLE_CMD_FACTORY_RESET_LENGTH 5

void user_ble_received_data_handle(uint8_t *data, uint16_t len)
{
    TRACE(1,"%s", __func__);
    DUMP8("0x%02x ", data, len);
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
            if(len == BLE_CMD_MAX_PAYLOAD_SIZE_LENGTH)
            {
                TRACE(0, "BLE_CMD_MAX_PAYLOAD_SIZE");
                UserBleMaxPayloadSizeResponse(data);
            }
        }
        break;

        case BLE_CMD_DEVICE_INFORMATION://0x09
        {
            if(len >= BLE_CMD_DEVICE_INFORMATION_MIN_LENGTN)
            {
                TRACE(0, "BLE_CMD_DEVICE_INFORMATION");
                UserDeviceInformationResponse(data);
            }
        }
        break;

        case BLE_CMD_BATTERY://0x27
        {
            if(len == BLE_CMD_BATTERY_LENGTH)
            {
                TRACE(0, "BLE_CMD_BATTERY");
                UserBatteryResponse(data);
            }
        }
        break;

        case BLE_CMD_BATTERY_STATUS://0x28
        {
            //6a 28 01 00 xx
            if(len == BLE_CMD_BATTERY_STATUS_LENGTH)
            {
                TRACE(0, "BLE_CMD_BATTERY_STATUS");
                UserBatteryStatusResponse(data);
            }
        }
        break;

        case BLE_CMD_BLUETOOTH_FEATURE_CONTROL://0x42
        {
            //6a 42 00 00
            if(len == BLE_CMD_BLUETOOTH_FEATURE_CONTROL_LENGTH)
            {
                TRACE(0, "BLE_CMD_BLUETOOTH_FEATURE_CONTROL");
                UserBluetoothFeatureControlResponse(data);
            }
        }
        break;

        case BLE_CMD_GESTURE_CONTROL://0x43
            TRACE(0, "BLE_CMD_GESTURE_CONTROL");
            //6a 43 01 00 00
            UserGestureControlResponse(data, len);
        break;

        case BLE_CMD_GRAPHIC_EQUALIZER://0x44
        {
            //6a 44 01 00 xx
            if(len >= BLE_CMD_GRAPHIC_EQUALIZER_LENGTH)
            {
                TRACE(0, "BLE_CMD_GRAPHIC_EQUALIZER");
                UserGraphicEqualizerResponse(data, len);
            }
        }
        break;

        case BLE_CMD_LOW_LATENCY_MODE://0x46
        {
            //6a 46 01 00 00
            if(len >= BLE_CMD_LOW_LATENCY_MODE_MIN_LENGTH)
            {
                TRACE(0, "BLE_CMD_LOW_LATENCY_MODE");
                UserLowLatencyModeResponse(data);
            }
        }
        break;

        case BLE_CMD_AUDIO_PROMPT://0x48
            TRACE(0, "BLE_CMD_AUDIO_PROMPT");
            UserAudioPromptResponse(data, len);
        break;

        case BLE_CMD_BLUETOOTH_SINK_CONTROL://0x60
        {
            if(len >= BLE_CMD_BLUETOOTH_SINK_CONTROL_MIN_LENGTH)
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
            if(len == BLE_CMD_FACTORY_RESET_LENGTH)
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

typedef void (*APP_STATE_CB_T)(void);
typedef struct
{
    uint8_t timer_id;
    uint8_t timer_en;
    uint8_t timer_count;
    uint8_t timer_period;
    APP_STATE_CB_T cb;
}APP_STATE_STRUCT;
#define INIT_APP_STATE(_id, _en, _count, _period, _cb) \
    { \
        .timer_id = _id, \
        .timer_en = _en, \
        .timer_count = _count, \
        .timer_period = _period, \
        .cb = _cb, \
    }
APP_STATE_STRUCT app_state_array[] =
{
    INIT_APP_STATE(APP_STATE_BT_FEATURE_CONTROL_id, unen, 0, Cnt_time, app_state_bt_feature_control_cb),
    INIT_APP_STATE(APP_STATE_HANDLE_FACTORY_RESET_id, unen, 0, Cnt_time, app_state_factory_reset_cb),
    INIT_APP_STATE(APP_STATE_LATENCY_id, unen, 0, Cnt_time, app_state_latency_cb),
    INIT_APP_STATE(APP_STATE_HANDLE_BT_STATE_id, unen, 0, Cnt_time, app_state_Set_BT_Sink_cb),
};
void app_state_handle_stop(uint8_t timer_id)
{
    APP_STATE_STRUCT *timer = &app_state_array[timer_id];

    timer->timer_en = 0;
    timer->timer_count = 0;

}

void app_state_handle_start(uint8_t timer_id)
{
    APP_STATE_STRUCT *timer = &app_state_array[timer_id];

    timer->timer_en = 1;
    timer->timer_count = 0;

    user_state_start_time();
}

void app_state_set_handle(uint8_t timer_id, uint8_t enable, uint8_t period)
{
    APP_STATE_STRUCT *timer = &app_state_array[timer_id];

    timer->timer_en = enable;
    timer->timer_count = period;
}
void app_state_check(void)
{
    TRACE(0, "app_state_timer_check");
    APP_STATE_STRUCT *timer = app_state_array;
    unsigned int i;

    if((timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_en == 0) && \
    (timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_en == 0) && \
    (timer[APP_STATE_LATENCY_id].timer_en == 0) && \
    (timer[APP_STATE_HANDLE_BT_STATE_id].timer_en == 0))
    {
        timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_count = 0;
        timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_count = 0;
        timer[APP_STATE_LATENCY_id].timer_count = 0;
        timer[APP_STATE_HANDLE_BT_STATE_id].timer_count = 0;
        user_state_stop_time();
        return;
    }

    for(i = 0; i < ARRAY_SIZE(app_state_array); i++) {
        TRACE(0, "id:%d,en:%d,count:%d,period:%d",timer->timer_id,timer->timer_en,timer->timer_count,timer->timer_period);
        if (timer->timer_en) {
            timer->timer_count++;
            if (timer->cb)
                    timer->cb();
            if (timer->timer_count >= timer->timer_period) {
                timer->timer_en = 0;
                timer->timer_count = 0;
            }
        }
        timer++;
    }
}

static void app_state_handler_time(void const *param);
osTimerDef (APP_STATE_HANDLE, app_state_handler_time);
static osTimerId app_state_cb_timer = NULL;
#define APPS_STATE_FREFRESH_TIMER 200

static void app_state_handler_time(void const *param)
{
 
    app_state_check();
    if(app_state_cb_timer != NULL)
	{
		osTimerStop(app_state_cb_timer);
		osTimerStart(app_state_cb_timer, APPS_STATE_FREFRESH_TIMER);
	}
}
void user_state_start_time(void)
{
    TRACE(0,"user_state_start_time");
	if(app_state_cb_timer == NULL)
	{
		app_state_cb_timer = osTimerCreate(osTimer(APP_STATE_HANDLE), osTimerPeriodic, NULL);
	}
	
	if(app_state_cb_timer != NULL)
	{
		osTimerStart(app_state_cb_timer, APPS_STATE_FREFRESH_TIMER);
    }
}
void user_state_stop_time(void){
	if(app_state_cb_timer != NULL)
	{
		osTimerStop(app_state_cb_timer);
		osTimerDelete(app_state_cb_timer);
		app_state_cb_timer = NULL; 
	}

}
void app_state_bt_feature_control_cb(void)
{
    APP_STATE_STRUCT *timer = app_state_array;

    uint8_t latency_failure_data_cb[6] = {0x6A,0x42,0x01,0x00,0x00};
    uint8_t lenSend = 8;
    uint8_t sendBuff[lenSend] = {0};
    uint32_t FeatureMask = 0;

    FeatureMask |= (0x00000001);//Battery Status Query
    FeatureMask |= (0x00000001 << 1);//Gesture Control
    FeatureMask |= (0x00000001 << 2);//Graphic Equalizer
    // FeatureMask |= (0x00000001 << 3);//Noise Control
    FeatureMask |= (0x00000001 << 4);//Low Latency Mode
    // FeatureMask |= (0x00000001 << 5);//Volume Control
    FeatureMask |= (0x00000001 << 6);//OTA Firmware Upgrade

    if(app_tws_ibrt_tws_link_connected())
    {
        FeatureMask |= (0x00000001 << 7);//Left earbud
        FeatureMask |= (0x00000001 << 8);//Right earbud
    }else{
        if(true == app_ibrt_middleware_is_right_side())
        {
            FeatureMask |= (0x00000001 << 8);//Right earbud
        }else{
            FeatureMask |= (0x00000001 << 7);//Left earbud
        }
    }
    // FeatureMask |= (0x00000001 << 9);//Spatial Audio
    FeatureMask |= (0x00000001 << 10);//Audio Prompt
    // FeatureMask |= (0x00000001 << 11);//Product Color

    TRACE(3, "%s bt_feature_control_cb:%d, FeatureMask:0x%08x", __func__, ble_cmd_rsp.bt_fearure_control_cb, FeatureMask);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = 0x42;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x4;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;
    sendBuff[USER_BLE_IND_DATA0] = FeatureMask &0xff;
    sendBuff[USER_BLE_IND_DATA1] = FeatureMask >> 8;
    sendBuff[USER_BLE_IND_DATA2] = FeatureMask >> 16;
    sendBuff[USER_BLE_IND_DATA3] = FeatureMask >> 24;
    if(ble_cmd_rsp.bt_fearure_control_cb == 1)
    {
        app_datapath_server_send_data_via_notification(sendBuff, lenSend);
        ble_cmd_rsp.bt_fearure_control_cb = 0;
        timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_en = 0;
    }

    if(timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_en == 1 && \
    timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_count == timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_period)
    {
        UserAcknowledgeFromDeviceResponse(latency_failure_data_cb,7,BLE_STATUS_GENERAL_FAILURE);
        timer[APP_STATE_BT_FEATURE_CONTROL_id].timer_en = 0;
        TRACE(1,"%s bt_fearure_control_cb failfure",__func__);
    }
}


void app_state_factory_reset_cb(void)
{
    uint8_t FactorySet[5] = {0x6A,0x9B,0x01,0x00,0x01};
    uint8_t GraphicEqualizer_req[6] = {0x6A,0x44,0x02,0x00,0x02,0x00};
    uint8_t AudioPrompt_req[6] = {0x6A,0x48,0x02,0x00,0x00,0x01};
    uint8_t LowLatency_req[6] = {0x6A,0x46,0x02,0x00,0x00,0x00};
    APP_STATE_STRUCT *timer = app_state_array;

    TRACE(1,"%s",__func__);
    uint8_t lowlatency_mode = 0;
    // user_lowlatency_mode_get(&lowlatency_mode);
    lowlatency_mode = app_user_creative_low_latency_get();
    
    uint8_t app_eq_state = 0;
    uint8_t j = 0;
    UserGraphicEqualizerOnOffGet(0, &app_eq_state);
    if(app_eq_state == 0)
    {
        for(j = 0; j < 10; j++)
		{
			if(user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].param[j].gain != 0)
            {
               break; 
            }
		}
    }
    TRACE(1,"%s j:%d",__func__,j);
    if(j >= 10 && ble_cmd_rsp.GraphicEqualizerFlag == 1)
    {
        app_datapath_server_send_data_via_notification(GraphicEqualizer_req, 6);
        ble_cmd_rsp.GraphicEqualizerFlag = 0;
    }

    if(true == app_user_creative_prompt_get()/*user_ibrt_struct.user_audio_prompt*/ && ble_cmd_rsp.AudioPromptFlag == 1)
    {
        app_datapath_server_send_data_via_notification(AudioPrompt_req, 6);
        ble_cmd_rsp.AudioPromptFlag = 0;
    }
    if(MUSIC_MODE == lowlatency_mode && ble_cmd_rsp.LowLatencyFlag == 1)
    {
        app_datapath_server_send_data_via_notification(LowLatency_req, 6);
        ble_cmd_rsp.LowLatencyFlag = 0;
    }
    if(ble_cmd_rsp.GraphicEqualizerFlag == 0 && ble_cmd_rsp.AudioPromptFlag == 0 && ble_cmd_rsp.LowLatencyFlag == 0)
    {
        UserAcknowledgeFromDeviceResponse(FactorySet,7,BLE_STATUS_GENERAL_SUCCESS);
        timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_en = 0;
        app_user_creative_reboot_set(true);
        // hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_TWS_ON);
        app_reset(); 
    }

    if(timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_en == 1 && \
    timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_count == timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_period)
    {
        UserAcknowledgeFromDeviceResponse(FactorySet,7,BLE_STATUS_GENERAL_FAILURE);
        timer[APP_STATE_HANDLE_FACTORY_RESET_id].timer_en = 0;
        TRACE(1,"%s factory failture",__func__);
    }
    
}

void app_state_latency_cb(void)
{
    uint8_t latency_data_cb[6] = {0x6A,0x46,0x02,0x00,0x00,0x00};
    uint8_t latency_failure_data_cb[6] = {0x6A,0x46,0x02,0x00,0x01,0x00};
    uint8_t latency_mode = 0;
    // user_lowlatency_mode_get(&latency_mode);
    latency_mode = app_user_creative_low_latency_get();
    APP_STATE_STRUCT *timer = app_state_array;
    TRACE(1,"%s",__func__);

    if(GAME_MODE == latency_mode && ble_cmd_rsp.latency_flag == 1)
    {
        TRACE(1,"%s latency mode 0",__func__);
        latency_data_cb[5] = GAME_MODE;
        app_datapath_server_send_data_via_notification(latency_data_cb, 6);
        latency_failure_data_cb[5] = GAME_MODE;
        UserAcknowledgeFromDeviceResponse(latency_failure_data_cb,7,BLE_STATUS_GENERAL_SUCCESS);
        timer[APP_STATE_LATENCY_id].timer_en = 0;

    }else if(MUSIC_MODE == latency_mode && ble_cmd_rsp.latency_flag == 0){
        TRACE(1,"%s music mode 0",__func__);
        latency_data_cb[5] = MUSIC_MODE;
        app_datapath_server_send_data_via_notification(latency_data_cb, 6);
        latency_failure_data_cb[5] = MUSIC_MODE;
        UserAcknowledgeFromDeviceResponse(latency_failure_data_cb,7,BLE_STATUS_GENERAL_SUCCESS);
        timer[APP_STATE_LATENCY_id].timer_en = 0;
    }

    if(timer[APP_STATE_LATENCY_id].timer_en == 1 && \
    timer[APP_STATE_LATENCY_id].timer_count == timer[APP_STATE_LATENCY_id].timer_period)
    {
        latency_failure_data_cb[5] = ble_cmd_rsp.latency_flag;
        UserAcknowledgeFromDeviceResponse(latency_failure_data_cb,7,BLE_STATUS_GENERAL_FAILURE);
        timer[APP_STATE_LATENCY_id].timer_en = 0;
        TRACE(1,"%s set latency music mode failfure",__func__);
    }
}

void app_state_Set_BT_Sink_cb(void)
{
    uint8_t SetBTSinkreq[14] = {0x6A,0x02,0x0A,0x00,0x60,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    uint8_t BTStateCallBack[7] = {0x6A,0x60,0x03,0x00,0x01,0x00,0x00};
    static  uint8_t StartPairingFlag = 0; static uint8_t pair_flag = 0;
    static  uint8_t CancelPairingFlag = 0; static uint8_t cancel_pair_flag = 0;
    static  uint8_t DisconnectFlag = 0; static uint8_t disconnect_flag = 0;
    static  uint8_t ManualReconnect = 0; static uint8_t manual_reconnect = 0;
    APP_STATE_STRUCT *timer = app_state_array;
    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();

    if(ble_cmd_rsp.bt_sink_set != 0)
    {
        ble_cmd_rsp.bt_state_cb = 0;
    }
    TRACE(3,"%s bt_sink_set:%d,bt_state_cb:%d",__func__,ble_cmd_rsp.bt_sink_set,ble_cmd_rsp.bt_state_cb);
    if(ble_cmd_rsp.bt_sink_set == 1)
    {
        StartPairingFlag = 1;
    }else if(ble_cmd_rsp.bt_sink_set == 2)
    {
        CancelPairingFlag = 1;
    }else if(ble_cmd_rsp.bt_sink_set == 3)
    {
        DisconnectFlag = 1;
    }else if(ble_cmd_rsp.bt_sink_set == 4)
    {
        ManualReconnect = 1;
    }else{
        ble_cmd_rsp.bt_sink_set = 0;
        StartPairingFlag = 0;   pair_flag = 0;
        CancelPairingFlag = 0;  cancel_pair_flag = 0;
        DisconnectFlag = 0;     disconnect_flag = 0;
        ManualReconnect = 0;    manual_reconnect = 0;
    }
    if(ble_cmd_rsp.bt_state_cb == 1)
    {
        if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
        {
            ble_cmd_rsp.nt_manual = 0;
            BTStateCallBack[5] = 0x02;
            BTStateCallBack[6] = 0;//是否可以手动回连 1：可以 0：不可以
            app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
            
            TRACE(1,"%s [%d] Connected",__func__, __LINE__);
        }else{
            BTStateCallBack[5] = 0x03;
            BTStateCallBack[6] = 1;//是否可以手动回连 1：可以 0：不可以
            app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
            
            TRACE(1,"%s [%d] DisConnected",__func__, __LINE__);
        }
        ble_cmd_rsp.bt_state_cb = 0;
    }else if(ble_cmd_rsp.bt_state_cb == 2)
    {
        if(app_ui_in_pairing_mode())
        {
            BTStateCallBack[5] = 0x01;
            BTStateCallBack[6] = 1;//是否可以手动回连 1：可以 0：不可以
            app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
            
            TRACE(1,"%s Pairing",__func__);
        }else{
            TRACE(1,"%s noPairing",__func__);
        }
        ble_cmd_rsp.bt_state_cb = 0;
    }else if(ble_cmd_rsp.bt_state_cb == 3)
    {
        if(ble_cmd_rsp.nt_manual != 0)
        {
            BTStateCallBack[5] = 0x04;
            BTStateCallBack[6] = 0;//是否可以手动回连 1：可以 0：不可以
            app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
            
            TRACE(1,"%s Manual",__func__);
        }
        else
        {
           if(app_ui_in_pairing_mode())
            {
                BTStateCallBack[5] = 0x01;
                BTStateCallBack[6] = 1;//是否可以手动回连 1：可以 0：不可以
                app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
                
                TRACE(1,"%s Pairing",__func__);
            }
            else
            {
                if(app_tws_ibrt_tws_link_connected())
                {
                    if(app_ibrt_if_is_ui_master() && app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))//主耳连接手机
                    {
                        ble_cmd_rsp.nt_manual = 0;
                        BTStateCallBack[5] = 0x02;
                        BTStateCallBack[6] = 0;//是否可以手动回连 1：可以 0：不可以
                        app_datapath_server_send_data_via_notification(BTStateCallBack, 7);

                        TRACE(1,"%s [%d] Connected",__func__, __LINE__);
                    }
                    else if(app_ibrt_if_is_ui_slave() && app_tws_ibrt_slave_ibrt_link_connected(&p_mobile_info->mobile_addr))//副耳连接手机
                    {
                        ble_cmd_rsp.nt_manual = 0;
                        BTStateCallBack[5] = 0x02;
                        BTStateCallBack[6] = 0;//是否可以手动回连 1：可以 0：不可以
                        app_datapath_server_send_data_via_notification(BTStateCallBack, 7);

                        TRACE(1,"%s [%d] Connected",__func__, __LINE__);
                    }
                    else//主耳无连接手机或者副耳无连接手机
                    {
                        BTStateCallBack[5] = 0x03;
                        BTStateCallBack[6] = 1;//是否可以手动回连 1：可以 0：不可以
                        app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
                    
                        TRACE(1,"%s [%d] DisConnected",__func__, __LINE__);
                    }
                }
                else//无tws连接情况下
                {
                    if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
                    {
                        ble_cmd_rsp.nt_manual = 0;
                        BTStateCallBack[5] = 0x02;
                        BTStateCallBack[6] = 0;//是否可以手动回连 1：可以 0：不可以
                        app_datapath_server_send_data_via_notification(BTStateCallBack, 7);

                        TRACE(1,"%s [%d] Connected",__func__, __LINE__);
                    }
                    else
                    {
                        BTStateCallBack[5] = 0x03;
                        BTStateCallBack[6] = 1;//是否可以手动回连 1：可以 0：不可以
                        app_datapath_server_send_data_via_notification(BTStateCallBack, 7);
                    
                        TRACE(1,"%s [%d] DisConnected",__func__, __LINE__);
                    }
                }
            } 
        }
        ble_cmd_rsp.bt_state_cb = 0;
    }else{
        ble_cmd_rsp.bt_state_cb = 0;
    }
    TRACE(3,"%s StartPairingFlag:%d,pair_flag:%d",__func__,StartPairingFlag,pair_flag);
    TRACE(3,"%s CancelPairingFlag:%d,cancel_pair_flag:%d",__func__,CancelPairingFlag,cancel_pair_flag);
    TRACE(3,"%s DisconnectFlag:%d,disconnect_flag:%d",__func__,DisconnectFlag,disconnect_flag);
    TRACE(3,"%s ManualReconnect:%d,manual_reconnect:%d",__func__,ManualReconnect,manual_reconnect);
    if(StartPairingFlag == 1)
    {
        if(app_ui_in_pairing_mode())
        {
            SetBTSinkreq[6] = BLE_STATUS_GENERAL_SUCCESS;
            SetBTSinkreq[7] = 0x01;
            app_datapath_server_send_data_via_notification(SetBTSinkreq, 14);
            TRACE(1,"%s user_ble_send_data StartPairingFlag 0",__func__);
            ble_cmd_rsp.bt_sink_set = 0;
            StartPairingFlag = 0;
        }
    }
    if(CancelPairingFlag == 1)
    {
        if(app_ui_in_pairing_mode())
        {
        }else{
            SetBTSinkreq[5] = BLE_STATUS_GENERAL_SUCCESS;
            SetBTSinkreq[7] = 0x02;
            app_datapath_server_send_data_via_notification(SetBTSinkreq, 14);
            TRACE(1,"%s user_ble_send_data CancelPairingFlag 0",__func__);
            ble_cmd_rsp.bt_sink_set = 0;
            CancelPairingFlag = 0;
        }
    }
    if(DisconnectFlag == 1)
    {
        if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
        {
            ble_cmd_rsp.nt_manual = 0;
        }else{
            SetBTSinkreq[5] = BLE_STATUS_GENERAL_SUCCESS;
            SetBTSinkreq[7] = 0x03;
            app_datapath_server_send_data_via_notification(SetBTSinkreq, 14);
            TRACE(1,"%s user_ble_send_data DisconnectFlag 0",__func__);
            ble_cmd_rsp.bt_sink_set = 0;
            DisconnectFlag = 0;
        }
    }
    if(ManualReconnect == 1)
    {
        if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
        {
            ble_cmd_rsp.nt_manual = 0;
            SetBTSinkreq[5] = BLE_STATUS_GENERAL_SUCCESS;
            SetBTSinkreq[7] = 0x04;
            app_datapath_server_send_data_via_notification(SetBTSinkreq, 14);
            TRACE(1,"%s user_ble_send_data ManualReconnect 0",__func__);
            ble_cmd_rsp.bt_sink_set = 0;
            ManualReconnect = 0;
        }
    }
    if((ble_cmd_rsp.bt_state_cb == 0) && (ble_cmd_rsp.bt_sink_set == 0))
    {
        timer[APP_STATE_HANDLE_BT_STATE_id].timer_en = 0;
        TRACE(1,"%s BT State check over!",__func__);
    }
    if(timer[APP_STATE_HANDLE_BT_STATE_id].timer_en == 1 && \
    timer[APP_STATE_HANDLE_BT_STATE_id].timer_count == timer[APP_STATE_HANDLE_BT_STATE_id].timer_period)
    {
        if(ble_cmd_rsp.bt_sink_set != 0)
        {
            SetBTSinkreq[5] = BLE_STATUS_GENERAL_FAILURE;
            SetBTSinkreq[7] = ble_cmd_rsp.bt_sink_set;
            app_datapath_server_send_data_via_notification(SetBTSinkreq, 14);
            ble_cmd_rsp.bt_sink_set = 0;
            TRACE(1,"%s BT State Set Failure!",__func__);
        }else{
            //timer[APP_STATE_HANDLE_BT_STATE_id].timer_en = 0;
            TRACE(1,"%s Logic Error!",__func__);
        }
        ble_cmd_rsp.bt_state_cb = 0;
        timer[APP_STATE_HANDLE_BT_STATE_id].timer_en = 0;
    }
}

#endif