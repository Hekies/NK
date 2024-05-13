#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "ble_datapath.h"
#include "user_box.h"
#include "earbud_ux_api.h"
#include "user_ble_communicate.h"
#include "hal_trace.h"
#include "app_battery.h"
#include "user_apps.h"
#include "app_bt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_customif_cmd.h"
#include "user_factory_flash.h"
#include "hal_bootmode.h"
#include "apps.h"
#include "audio_process.h"
#include "creative_app.h"
#include "user_flash.h"
#include "app_bt_stream.h"
#include "hal_bootmode.h"
#include "apps.h"
#include "bes_gap_api.h"
#include "user_key.h"
#include "user_ble.h"
#include "app_ui_api.h"
#define CUSTOM_BLE_DATA_LEN (218)

user_ble_cmd_rsp_s ble_cmd_rsp;

extern IIR_CFG_T * audio_eq_hw_dac_iir_cfg_list[EQ_HW_DAC_IIR_LIST_NUM];
extern void bt_audio_updata_eq(uint8_t index);

user_ble_status UserGraphicEqualizerOnOffGet(uint8_t current_user_eq, uint8_t *state)
{
	if(current_user_eq == 0) {
		*state = user_flash_externsion.ui_data.eq_hw_state;
	}else{
		return BLE_STATUS_GENERAL_FAILURE;
	}
	return BLE_STATUS_GENERAL_SUCCESS;
}

user_ble_status UserGraphicEqualizerOnOffSet(uint8_t current_user_eq, uint8_t state)
{
    float fc_num[10] = {31.0, 62.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0};
	if(current_user_eq == 0) {
		user_flash_externsion.ui_data.eq_hw_state = state;
	}else{
		return BLE_STATUS_GENERAL_FAILURE;
	}
	if(state == 0)
	{
		audio_eq_hw_dac_iir_cfg_list[current_user_eq]->gain0 = 0;
		audio_eq_hw_dac_iir_cfg_list[current_user_eq]->gain1 = 0;
		audio_eq_hw_dac_iir_cfg_list[current_user_eq]->num = 10;
		for(uint8_t k = 0; k < audio_eq_hw_dac_iir_cfg_list[current_user_eq]->num; k++)
		{
			audio_eq_hw_dac_iir_cfg_list[current_user_eq]->param[k].type = IIR_TYPE_PEAK;
			audio_eq_hw_dac_iir_cfg_list[current_user_eq]->param[k].gain = 0;
			audio_eq_hw_dac_iir_cfg_list[current_user_eq]->param[k].fc = fc_num[k];
			audio_eq_hw_dac_iir_cfg_list[current_user_eq]->param[k].Q = 0;
		}
	}else{
		return BLE_STATUS_GENERAL_FAILURE;
	}
	return BLE_STATUS_GENERAL_SUCCESS;
}

void UserAcknowledgeFromDeviceResponse(uint8_t *data, uint16_t len, user_ble_status ble_status)
{
    TRACE(TR_LEVEL_DEBUG, "UserAcknowledgeFromDeviceResponse");
    uint8_t lenSend = len;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = BLE_CMD_ACKNOWLEDGE_FROM_DEVICE;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x03;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = data[USER_BLE_IND_CMD];//cmd
    sendBuff[USER_BLE_IND_DATA1] = ble_status;//status
    sendBuff[USER_BLE_IND_DATA2] = data[4];//operation
    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserDeviceInformationOperation_0_Response(uint8_t *data)
{
    uint8_t lenSend = 21;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x11;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x00;//operation
    sendBuff[USER_BLE_IND_DATA1] = 0x00;//reserved
    sendBuff[USER_BLE_IND_DATA2] = 0x00;
    sendBuff[USER_BLE_IND_DATA3] = 0x01;//hardware revision
    sendBuff[USER_BLE_IND_DATA4] = 0x03;//number of firmware L+R+charger_case
    sendBuff[USER_BLE_IND_DATA5] = 0x1E;//vendor ID
    sendBuff[USER_BLE_IND_DATA6] = 0x04;
    sendBuff[USER_BLE_IND_DATA7] = 0x00;//reserved
    sendBuff[USER_BLE_IND_DATA8] = 0x00;//reserved
    sendBuff[USER_BLE_IND_DATA9] = 0x00;
    sendBuff[USER_BLE_IND_DATA10] = 0x00;
    sendBuff[USER_BLE_IND_DATA11] = 0x00;
    sendBuff[USER_BLE_IND_DATA12] = 0x00;
    sendBuff[USER_BLE_IND_DATA13] = 0x00;
    sendBuff[USER_BLE_IND_DATA14] = 0x00;
    sendBuff[USER_BLE_IND_DATA15] = 0x00;
    sendBuff[USER_BLE_IND_DATA16] = 0x00;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

/*only device->app*/
/*64 42 ae 90
*01100100 01000010 10101110 10010000
*Major    Minor    Year     Month    Day      Hr     Quarter Path
*Bit31-29 Bit28-23 Bit22-19 Bit18-15 Bit14-10 Bit9-5 Bit4-0
*011      001000   1000     0101     01011    10100  10      000
*3        8        8        5        11       20     2       0
*3.8.240511.20.20
*/
static void UserDeviceInformationOperation_1_Response(uint8_t *data)
{
    uint8_t lenSend = 12;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x8;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x01;//operation
    sendBuff[USER_BLE_IND_DATA1] = data[5];//Index
    sendBuff[USER_BLE_IND_DATA2] = 0x90;//Firmware Version
    sendBuff[USER_BLE_IND_DATA3] = 0xae;
    sendBuff[USER_BLE_IND_DATA4] = 0x42;
    sendBuff[USER_BLE_IND_DATA5] = 0x64;
    sendBuff[USER_BLE_IND_DATA6] = 0x00;//Reserved
    sendBuff[USER_BLE_IND_DATA7] = 0x04;//Firmware Version Format ID

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserDeviceInformationOperation_3_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    uint8_t lenSend = 6;
    uint8_t SNLEN = SN_LENTH;
    lenSend = SNLEN + 6;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x14;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;
    sendBuff[USER_BLE_IND_DATA0] = 0x03;//operation
    //序列号长度18
    uint8_t* SN = user_flash_get_sn_handle();
    DUMP8("%02x", SN, SN_LENTH);

    memcpy(sendBuff+5, SN, SN_LENTH);
    sendBuff[lenSend-1] = '\0';
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserDeviceInformationOperation_8_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    uint8_t lenSend = 5;

    const char *ble_name = NULL;
    uint8_t ble_name_len = 0;
    ble_name = bt_get_ble_local_name();
    ble_name_len = strlen(ble_name);
    lenSend += ble_name_len;

    uint8_t sendBuff[lenSend] = {0};

    // TRACE(0, "%s, len:%d", ble_name, ble_name_len);
    // DUMP8("%02x ",(uint8_t *)ble_name, 10);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = ble_name_len + 1;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x08;
    memcpy(sendBuff+5, ble_name, ble_name_len);

    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserDeviceInformationOperation_9_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    uint8_t lenSend = 5;

    const char *bt_name = NULL;
    uint8_t bt_name_len = 0;
    bt_name = bt_get_local_name();
    bt_name_len = strlen(bt_name);
    lenSend += bt_name_len;

    uint8_t sendBuff[lenSend] = {0};

    // TRACE(0, "%s, len:%d", bt_name, lenSend);
    // DUMP8("%02x ",(uint8_t *)bt_name, 10);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = bt_name_len + 1;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x09;

    memcpy(sendBuff+5, bt_name, bt_name_len);
    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBatteryOperation_2_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserBatteryOperation_2_Response");
    uint8_t lenSend = 8;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x04;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x02;//operation
    sendBuff[USER_BLE_IND_DATA1] = 0x64;//Maximum Battery Level
    sendBuff[USER_BLE_IND_DATA2] = 0x00;//Minimum Battery Level
    sendBuff[USER_BLE_IND_DATA3] = 0x05;//Step value

    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBatteryOperation_3_Response(uint8_t *data)
{
    uint8_t payload_len = 0;
    uint8_t lenSend = 4;
    uint8_t dev_num = 0;
    //tws 连接，查询设备总数为2
    if(app_tws_ibrt_tws_link_connected())
    {
        payload_len = 0x0C;
        dev_num = 0x02;
    }
    else
    {
        payload_len = 0x07;
        dev_num = 0x01;

    }
    lenSend += payload_len;
    uint8_t sendBuff[lenSend] = {0};

    TRACE(0, "app_local_battery_percent/app_peer_battery_percent:%d/%d", 
            user_ibrt_struct.app_local_battery_percent, 
            user_ibrt_struct.app_peer_battery_percent);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = payload_len;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x03;
    sendBuff[USER_BLE_IND_DATA1] = dev_num;
    if(app_tws_ibrt_tws_link_connected())
    {
        sendBuff[USER_BLE_IND_DATA2] = 0x01;
        sendBuff[USER_BLE_IND_DATA3] = 0;
        sendBuff[USER_BLE_IND_DATA4] = 0;
        sendBuff[USER_BLE_IND_DATA5] = 0;
        sendBuff[USER_BLE_IND_DATA7] = 0x02;
        sendBuff[USER_BLE_IND_DATA8] = 0;
        sendBuff[USER_BLE_IND_DATA9] = 0;
        sendBuff[USER_BLE_IND_DATA10] = 0;
        if(app_ibrt_if_is_left_side())
        {
            sendBuff[USER_BLE_IND_DATA6] = user_ibrt_struct.app_local_battery_percent;
            sendBuff[USER_BLE_IND_DATA11] = user_ibrt_struct.app_peer_battery_percent;
        }
        else
        {
            sendBuff[USER_BLE_IND_DATA6] = user_ibrt_struct.app_peer_battery_percent;
            sendBuff[USER_BLE_IND_DATA11] = user_ibrt_struct.app_local_battery_percent;
        }
    }
    else
    {
        if(app_ibrt_if_is_left_side())
        {
            sendBuff[USER_BLE_IND_DATA2] = 0x01;
        }
        else
        {
            sendBuff[USER_BLE_IND_DATA2] = 0x02;
        }
        sendBuff[USER_BLE_IND_DATA3] = 0;
        sendBuff[USER_BLE_IND_DATA4] = 0;
        sendBuff[USER_BLE_IND_DATA5] = 0;
        sendBuff[USER_BLE_IND_DATA6] = user_ibrt_struct.app_local_battery_percent;
    }
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBatteryStatusOperation_2_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserBatteryStatusOperation_2_Response");
    uint8_t lenSend = 9;

    uint8_t sendBuff[lenSend] = {0};
    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x05;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x02;
    sendBuff[USER_BLE_IND_DATA1] = 0x00;
    sendBuff[USER_BLE_IND_DATA2] = 0x00;
    sendBuff[USER_BLE_IND_DATA3] = 0x00;
    if(user_get_battery_currvolt() <= DISCHARGE_VOLT_20)
    {
        sendBuff[USER_BLE_IND_DATA4] = 0x01;
    }
    else
    {
        sendBuff[USER_BLE_IND_DATA4] = 0x00;
    }
      
    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBatteryStatusOperation_3_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    uint8_t payload_len = 0;
    uint8_t lenSend = 4;
    uint8_t dev_num = 0;
    //tws 连接，查询设备总数为2
    if(app_tws_ibrt_tws_link_connected())
    {
        payload_len = 0x12;
        dev_num = 0x02;
    }
    else
    {
        payload_len = 0x0A;
        dev_num = 0x01;

    }
    lenSend += payload_len;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = payload_len;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x03;
    sendBuff[USER_BLE_IND_DATA1] = dev_num;
    if(app_tws_ibrt_tws_link_connected())
    {
        sendBuff[USER_BLE_IND_DATA2] = 0x01;
        sendBuff[USER_BLE_IND_DATA3] = 0;
        sendBuff[USER_BLE_IND_DATA4] = 0;
        sendBuff[USER_BLE_IND_DATA5] = 0;
        sendBuff[USER_BLE_IND_DATA7] = 0;
        sendBuff[USER_BLE_IND_DATA8] = 0;
        sendBuff[USER_BLE_IND_DATA9] = 0;
        sendBuff[USER_BLE_IND_DATA10] = 0x02;
        sendBuff[USER_BLE_IND_DATA11] = 0;
        sendBuff[USER_BLE_IND_DATA12] = 0;
        sendBuff[USER_BLE_IND_DATA13] = 0;
        sendBuff[USER_BLE_IND_DATA15] = 0;
        sendBuff[USER_BLE_IND_DATA16] = 0;
        sendBuff[USER_BLE_IND_DATA17] = 0;
        if(app_ibrt_if_is_left_side())
        {
            if(user_ibrt_struct.app_local_battery_percent <= 20)
            {
                sendBuff[USER_BLE_IND_DATA6] = 0x01;//low battery
            }
            else
            {
                sendBuff[USER_BLE_IND_DATA6] = 0;//normal battery
            }
            if(user_ibrt_struct.app_peer_battery_percent <= 20)
            {
                sendBuff[USER_BLE_IND_DATA14] = 0x01;//low battery
            }
            else
            {
                sendBuff[USER_BLE_IND_DATA14] = 0;//normal battery
            }
        }
        else
        {
            if(user_ibrt_struct.app_local_battery_percent <= 20)
            {
                sendBuff[USER_BLE_IND_DATA14] = 0x01;//low battery
            }
            else
            {
                sendBuff[USER_BLE_IND_DATA14] = 0;//normal battery
            }
            if(user_ibrt_struct.app_peer_battery_percent <= 20)
            {
                sendBuff[USER_BLE_IND_DATA6] = 0x01;//low battery
            }
            else
            {
                sendBuff[USER_BLE_IND_DATA6] = 0;//normal battery
            }
        }
    }
    else
    {
        if(app_ibrt_if_is_left_side())
        {
            sendBuff[USER_BLE_IND_DATA2] = 0x01;
        }
        else
        {
            sendBuff[USER_BLE_IND_DATA2] = 0x01;
        }
        sendBuff[USER_BLE_IND_DATA3] = 0;
        sendBuff[USER_BLE_IND_DATA4] = 0;
        sendBuff[USER_BLE_IND_DATA5] = 0;
        if(user_ibrt_struct.app_local_battery_percent <= 20)
        {
            sendBuff[USER_BLE_IND_DATA6] = 0x01;//low battery
        }
        else
        {
            sendBuff[USER_BLE_IND_DATA6] = 0;//normal battery
        }
        sendBuff[USER_BLE_IND_DATA7] = 0;
        sendBuff[USER_BLE_IND_DATA8] = 0;
        sendBuff[USER_BLE_IND_DATA9] = 0;
    }

    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserLowLatencyModeOperation_0_Response(uint8_t *data)
{
    uint8_t lenSend = 6;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x02;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x00;//Operation
    sendBuff[USER_BLE_IND_DATA1] = user_ibrt_struct.music_or_game;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

int user_lowlatency_mode_set(uint8_t onoff)
{
    TRACE(0, "%s %d", __func__, onoff);
    if(0x01 == onoff)
    {
        user_switch_game_mode();
    }
    else
    {
        user_switch_normal_mode();
    }
    return WEARSDK_SUCCESS;
}

int user_lowlatency_mode_get(uint8_t *valuePtr)
{
    *valuePtr = user_ibrt_struct.music_or_game;
    return WEARSDK_SUCCESS;
}

static void UserLowLatencyModeOperation_1_Response(uint8_t *data)
{
    ble_cmd_rsp.latency_flag = data[5];
    user_lowlatency_mode_set(data[5]);
    // ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_SUCCESS;
    // UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

static void customer_enter_pairing(void)
{
    if(get_bt_drv_init_status())
    {
        user_disconnected_all_mobile_link();
        user_box_enter_bt_pair_event(NULL,NULL);
    }
}

static void customer_cancel_pairng(void)
{
    TRACE(1, "%s", __func__);
    if(app_ui_in_pairing_mode())
    {
        TRACE(1, "%s in_pairing", __func__);
        if(app_tws_is_connected())
        {
            TRACE(1, "%s tws_is_connected", __func__);
            app_ui_exit_pairing_mode(true);
        }else{
            TRACE(1, "%s tws_is't_connected", __func__);
            app_ui_exit_pairing_mode(false);
        }
    }else{
        //
        TRACE(1, "%s no_pairing", __func__);
    }
}

static void customer_disconnect_mobile(void)
{
    user_disconnected_all_mobile_link();
}

static void customer_reconnect_mobile(uint8_t onoff)
{
    TRACE(1, "%s", __func__);
    btif_device_record_t record = {0};
    TWS_UI_ROLE_E local_role = app_ui_get_current_role();

    if(TWS_UI_SLAVE != local_role)
    {
        nv_record_enum_dev_records(0, &record);
        DUMP8("%02x ",record.bdAddr.address, 6);

        if (MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr(&record.bdAddr))
        {
            TRACE(0,"%s this mobile addr!!!",__func__);
        app_ibrt_conn_remote_dev_connect_request(&record.bdAddr,OUTGOING_CONNECTION_REQ, true, 0); 
        ble_cmd_rsp.nt_manual = onoff;
        }else{
            TRACE(0,"%s this not mobile addr!!!",__func__);
            ble_cmd_rsp.nt_manual = 0x00;
        } 
    }
}

static void UserBluethoothSinkOperation_0_Response(uint8_t *data)
{
    uint8_t lenSend = 14;
    // uint8_t status = 0x00;
    uint8_t sendBuff[lenSend] = {0};

    uint8_t command = 0x00;
    command = data[5];
    ble_cmd_rsp.bt_sink_set = command;
    app_state_handle_start(APP_STATE_HANDLE_BT_STATE_id);
    switch(command)
    {
        //6a 60 02 00 00 01
        case 0x01://strar pairing
            sendBuff[USER_BLE_IND_DATA3] = 0x01;
            customer_enter_pairing();
            break;
        
        //6a 60 02 00 00 02
        case 0x02://Cancel Pairing
            sendBuff[USER_BLE_IND_DATA3] = 0x02;
            customer_cancel_pairng();
            break;
        
        //6a 60 02 00 00 03
        case 0x03://disconnected
            sendBuff[USER_BLE_IND_DATA3] = 0x03;
            customer_disconnect_mobile();
            break;
        
        //6a 60 02 00 00 04
        case 0x04://reconnect
            sendBuff[USER_BLE_IND_DATA3] = 0x04;
            customer_reconnect_mobile(0x04);
            break;

        default: 
            // status = 0x80;
            break;
    }

    // sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    // sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x0a;
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    // sendBuff[USER_BLE_IND_DATA0] = 0x60;//bt sink control
    // sendBuff[USER_BLE_IND_DATA1] = status;//general success
    // sendBuff[USER_BLE_IND_DATA2] = 0x00;//set
    // sendBuff[USER_BLE_IND_DATA4] = 0x00;
    // sendBuff[USER_BLE_IND_DATA5] = 0x00;
    // sendBuff[USER_BLE_IND_DATA6] = 0x00;
    // sendBuff[USER_BLE_IND_DATA7] = 0x00;
    // sendBuff[USER_BLE_IND_DATA8] = 0x00;
    // sendBuff[USER_BLE_IND_DATA9] = 0x00;

    // app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static uint8_t POSSIBLY_UNUSED edf_connect_if_bt_status_get(void)
{
    uint8_t BTStatus = 0x00;
    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();

    if(app_ui_in_pairing_mode())
    {
        BTStatus = 0x01;//在配对状态
    }

    if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
    {
        BTStatus = 0x02;//手机连接成功
    }else{
        BTStatus = 0x03;//手机断开连接
    }

    return BTStatus;
}

static void UserBluethoothSinkOperation_1_Response(uint8_t *data)
{
    ble_cmd_rsp.bt_state_cb = 3;
    app_state_handle_start(APP_STATE_HANDLE_BT_STATE_id);

    // TRACE(TR_LEVEL_DEBUG, "UserBluethoothSinkOperation_1_Response");
    // uint8_t lenSend = 7;
    // uint8_t BluethoothStatus = 0;
    // uint8_t sendBuff[lenSend] = {0};

    // BluethoothStatus = edf_connect_if_bt_status_get();

    // sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    // sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x03;
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    // sendBuff[USER_BLE_IND_DATA0] = 0x01;
    // sendBuff[USER_BLE_IND_DATA1] = BluethoothStatus;
    // sendBuff[USER_BLE_IND_DATA2] = 0x01;

    // DUMP8("%02x ", sendBuff, lenSend);
    // app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBluethoothSinkOperation_2_Response(uint8_t *data)
{
    TRACE(0, "UserBluethoothSinkOperation_2_Response");
    uint8_t lenSend = 12;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x08;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x02;
    sendBuff[USER_BLE_IND_DATA1] = 0x06;

    uint8_t *bt_addr = 0x00;
    bt_addr = app_ibrt_if_get_bt_local_address();
    DUMP8("%02x ", app_ibrt_if_get_bt_local_address(), 6);
    sendBuff[USER_BLE_IND_DATA2] = bt_addr[0];
    sendBuff[USER_BLE_IND_DATA3] = bt_addr[1];
    sendBuff[USER_BLE_IND_DATA4] = bt_addr[2];
    sendBuff[USER_BLE_IND_DATA5] = bt_addr[3];
    sendBuff[USER_BLE_IND_DATA6] = bt_addr[4];
    sendBuff[USER_BLE_IND_DATA7] = bt_addr[5];

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBluethoothSinkOperation_3_Response(uint8_t *data)
{
    TRACE(0, "UserBluethoothSinkOperation_3_Response %d", user_ibrt_struct.mobile_rssi);

    uint8_t lenSend = 6;
    uint8_t sendBuff[lenSend] = {0};
    uint8_t customer_app_get_rssi = 0;

    customer_app_get_rssi = abs((int)user_ibrt_struct.mobile_rssi);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x02;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x03;
    sendBuff[USER_BLE_IND_DATA1] = customer_app_get_rssi;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserBluethoothSinkOperation_4_Response(uint8_t *data)
{
    TRACE(0, "UserBluethoothSinkOperation_4_Response");
}

static void UserBluethoothSinkOperation_5_Response(uint8_t *data)
{
    TRACE(0, "UserBluethoothSinkOperation_5_Response");
    uint8_t lenSend = 13;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x0a;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x60;
    sendBuff[USER_BLE_IND_DATA1] = 0x00;
    sendBuff[USER_BLE_IND_DATA2] = 0x05;
    sendBuff[USER_BLE_IND_DATA3] = 0x00;
    sendBuff[USER_BLE_IND_DATA4] = 0x00;
    sendBuff[USER_BLE_IND_DATA5] = 0x00;
    sendBuff[USER_BLE_IND_DATA6] = 0x00;
    sendBuff[USER_BLE_IND_DATA7] = 0x00;
    sendBuff[USER_BLE_IND_DATA8] = 0x00;
    sendBuff[USER_BLE_IND_DATA9] = 0x00;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
    user_box_clear_all_pair_event(NULL, NULL);
}

void UserBleMaxPayloadSizeResponse(uint8_t *data)
{
    uint8_t lenSend = 6;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x02;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = (CUSTOM_BLE_DATA_LEN -4) % 256;
    sendBuff[USER_BLE_IND_DATA1] = (CUSTOM_BLE_DATA_LEN - 4) / 256;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

void UserDeviceInformationResponse(uint8_t *data)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 09 01 00 00
        case 0x00://General
            UserDeviceInformationOperation_0_Response(data);
            break;

        //6a 09 02 00 01 00
        case 0x01://Firmware Version Query
            UserDeviceInformationOperation_1_Response(data);
            break;

        //6a 09 01 00 03
        case 0x03://Serial Number String
            UserDeviceInformationOperation_3_Response(data);
            break;

        //6a 09 01 00 08
        case 0x08://BLE DEvice Name Query
            UserDeviceInformationOperation_8_Response(data);
            break;

        //6a 09 01 00 09
        case 0x09://Classic BT Device Name
            UserDeviceInformationOperation_9_Response(data);
            break;

        default: break;
    }
}

void UserBatteryResponse(uint8_t *data)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 27 01 00 02
        case 0x02:// Battery level range query
            UserBatteryOperation_2_Response(data);
            break;

        //6a 27 01 00 03 电量查询
        case 3://Battery level query
            UserBatteryOperation_3_Response(data);
            break;

        default: break;
    }
}

void UserBatteryStatusResponse(uint8_t *data)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 28 01 00 02
        case 0x02:// Battery Status Support
            UserBatteryStatusOperation_2_Response(data);
            break;

        //6a 28 01 00 03
        case 3:// Battery Status query
            UserBatteryStatusOperation_3_Response(data);
            break;

        default: break;
    }
}

void UserBluetoothFeatureControlResponse(uint8_t *data)
{
    ble_cmd_rsp.bt_fearure_control_cb = 1;
    app_state_handle_start(APP_STATE_BT_FEATURE_CONTROL_id);
    // uint8_t lenSend = 8;
    // uint8_t sendBuff[lenSend] = {0};
    // uint32_t FeatureMask = 0;

    // FeatureMask |= (0x00000001);//Battery Status Query
    // FeatureMask |= (0x00000001 << 1);//Gesture Control
    // FeatureMask |= (0x00000001 << 2);//Graphic Equalizer
    // FeatureMask |= (0x00000001 << 3);//noise control
    // FeatureMask |= (0x00000001 << 4);//Low Latency Mode
    // FeatureMask |= (0x00000001 << 5);//Volume Control
    // FeatureMask |= (0x00000001 << 6);//OTA Firmware Upgrade
    // FeatureMask |= (0x00000001 << 7);//Left earbud
    // FeatureMask |= (0x00000001 << 8);//Right earbud
    // FeatureMask |= (0x00000001 << 9);//space audio
    // FeatureMask |= (0x00000001 << 10);//Audio Prompt
    // FeatureMask |= (0x00000001 << 11);//Product Color

    // sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    // sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x04;
    // sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    // sendBuff[USER_BLE_IND_DATA0] = 0xd7;//FeatureMask & 0xff;
    // sendBuff[USER_BLE_IND_DATA1] = 0x05;//FeatureMask >> 8;
    // sendBuff[USER_BLE_IND_DATA2] = 0x00;//FeatureMask >> 16;
    // sendBuff[USER_BLE_IND_DATA3] = 0x00;//FeatureMask >> 24;

    // app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGestureControlOperation_0_Response(uint8_t *data)
{
    TRACE(0, "UserGestureControlOperation_0_Response");
    uint8_t lenSend = 13;
    uint8_t sendBuff[lenSend] = {0};
    uint32_t GeatureControlMask = 0;
    uint32_t GeatureActionMask = 0;

    GeatureControlMask |= NOT_DEFINE;//NOT_SUPPORTED;
    GeatureControlMask |= NOT_DEFINE;//SINGLE_TAP_LEFT;
    GeatureControlMask |= NOT_DEFINE;//SINGLE_TAP_RIGHT;
    GeatureControlMask |= DOUBLE_TAP_LEFT;
    GeatureControlMask |= DOUBLE_TAP_RIGHT;
    GeatureControlMask |= TIRPLE_TAP_LEFT;
    GeatureControlMask |= TRIPLE_TAP_RIGHT;
    GeatureControlMask |= LONG_TAP_LEFT;
    GeatureControlMask |= LONG_TAP_RIGHT;
    GeatureControlMask |= NOT_DEFINE;//LONG_LONG_TAP_LEFT;
    GeatureControlMask |= NOT_DEFINE;//LONG_LONG_TAP_RIGHT;
    GeatureControlMask |= NOT_DEFINE;//PRESS_CONTINUOUSLY_LEFT;
    GeatureControlMask |= NOT_DEFINE;//PRESS_CONTINUOUSLY_RIGHT;

    GeatureActionMask |= ACTION_NONE;
    GeatureActionMask |= PLAY_PAUSE;
    GeatureActionMask |= PREVIOUS_TRACK;
    GeatureActionMask |= NEXT_TRACK;
    GeatureActionMask |= NOT_DEFINE;//NOISE_CONTROL;
    GeatureActionMask |= VOICE_ASSISTANT;
    GeatureActionMask |= VOLUME_DOWN;
    GeatureActionMask |= VOLUME_UP;
    GeatureActionMask |= NOT_DEFINE;//ENTER_EXIT_LE_BROADCAST;
    GeatureActionMask |= NOT_DEFINE;//GAMING_MODE_ON_OFF;
    GeatureActionMask |= NOT_DEFINE;//NOISE_CONTROL_GAIA;
    GeatureActionMask |= NOT_DEFINE;//ANC_ON_OFF;
    GeatureActionMask |= NOT_DEFINE;//AMBIENT_ON_OFF;
    GeatureActionMask |= NOT_DEFINE;//SXFI_ON_OFF;
    GeatureActionMask |= LOW_LATENCY;

    TRACE(0, "GeatureControlMask:%d GeatureActionMask:%d", GeatureControlMask, GeatureActionMask);
   
    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 9;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0;
    sendBuff[USER_BLE_IND_DATA1] = GeatureControlMask & 0xff;
    sendBuff[USER_BLE_IND_DATA2] = GeatureControlMask >> 8;
    sendBuff[USER_BLE_IND_DATA3] = GeatureControlMask >> 16;
    sendBuff[USER_BLE_IND_DATA4] = GeatureControlMask >> 24;
    sendBuff[USER_BLE_IND_DATA5] = GeatureActionMask & 0xff;
    sendBuff[USER_BLE_IND_DATA6] = GeatureActionMask >> 8;
    sendBuff[USER_BLE_IND_DATA7] = GeatureActionMask >> 16;
    sendBuff[USER_BLE_IND_DATA8] = GeatureActionMask >> 24;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGestureControlOperation_1_Response(uint8_t *data)
{
    TRACE(0, "UserGestureControlOperation_1_Response");
    uint8_t lenSend = 13;
    uint8_t sendBuff[lenSend] = {0};
    uint32_t Control_Mask = 0;
    uint32_t Action_Mask = 0;

    int ret = 0;

    Control_Mask = ((data[5] << 24) | (data[6] << 16) | (data[7] << 8) | data[8]);
    TRACE(0, "GeatureControlMask:0x%08x ", Control_Mask);

    //查手势对应的耳机操作
    ret = WearSdkPropertyGetUint32(Control_Mask, &Action_Mask);

    TRACE(0,"%s Control_Mask:%d Action_Mask:0x%x  ret:%d", __func__, Control_Mask, Action_Mask, ret);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 9;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 1;

    sendBuff[USER_BLE_IND_DATA1] = Control_Mask & 0xff;
    sendBuff[USER_BLE_IND_DATA2] = Control_Mask >> 8;
    sendBuff[USER_BLE_IND_DATA3] = Control_Mask >> 16;
    sendBuff[USER_BLE_IND_DATA4] = Control_Mask >> 24;

    sendBuff[USER_BLE_IND_DATA5] = Action_Mask & 0xff;
    sendBuff[USER_BLE_IND_DATA6] = Action_Mask >> 8;
    sendBuff[USER_BLE_IND_DATA7] = Action_Mask >> 16;
    sendBuff[USER_BLE_IND_DATA8] = Action_Mask >> 24;

    DUMP8("%02x", sendBuff, lenSend);

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

extern uint32_t gesture_control_mask_control[GESTURE_CONTROL_ACTION_MAX];
static void UserGestureControlOperation_2_Response(uint8_t *data)
{
    TRACE(0, "UserGestureControlOperation_2_Response");
    uint8_t lenSend = 6;
    
    uint8_t num_of_gesture_controls = 0;
    uint32_t Control_Mask = 0;
    uint32_t Action_Mask_Buff = 0;

    Control_Mask = ((data[8] << 24) | (data[7] << 16) | (data[6] << 8) | data[5]);
    TRACE(0, "GeatureControlMask:0x%08x ", Control_Mask);

    WearSdkPropertyGetAllUint32(Control_Mask, &Action_Mask_Buff, &num_of_gesture_controls);
    TRACE(0,"%s Control_Mask:0x%08x ", __func__, Control_Mask);
    TRACE(0,"%s num_of_gesture_controls:%d", __func__, num_of_gesture_controls);

    uint8_t control_action_len = num_of_gesture_controls * 8;//手势控制掩码 + 手势控制操作 需要的总长度
    lenSend += control_action_len;
    TRACE(0,"%s lenSend:%d", __func__, lenSend);
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];

    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = (control_action_len + 2);
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;

    sendBuff[USER_BLE_IND_DATA0] = 0x02;
    sendBuff[USER_BLE_IND_DATA1] = num_of_gesture_controls;

    //max 13*8
    memcpy(sendBuff + 6, gesture_control_mask_control, control_action_len);
    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGestureControlOperation_3_Response(uint8_t *data)
{
    TRACE(0, "UserGestureControlOperation_3_Response");
    uint32_t Control_Mask = 0;
    uint32_t Action_Mask = 0;
    uint8_t ret = 0;

    Control_Mask = ((data[8] << 24) | (data[7] << 16) | (data[6] << 8) | data[5]);
    Action_Mask = ((data[12] << 24) | (data[11] << 16) | (data[10] << 8) | data[9]);

    TRACE(0,"%s Control_Mask:0x%08x Action_Mask:0x%08x", __func__, Control_Mask, Action_Mask);

    ret = WearSdkPropertySetUint32(KEY_SET_SERVICE, Control_Mask, Action_Mask);
    if(ret == BLE_STATUS_GENERAL_SUCCESS)
    {
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_SUCCESS;
    }
    else
    {
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_FAILURE;
    }

    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

void UserGestureControlResponse(uint8_t *data, uint16_t length)
{
    TRACE(0, "%s", __func__);
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 43 01 00 00
        case 0x00:
            UserGestureControlOperation_0_Response(data);
            break;

        //6a 43 05 00 01 xx xx xx xx
        case 0x01:
            UserGestureControlOperation_1_Response(data);
            break;
        
        //6a 43 05 00 02 xx xx xx xx
        case 0x02:
            UserGestureControlOperation_2_Response(data);
            break;
        
        //6a 43 09 00 03 xx xx xx xx xx xx xx xx
        case 0x03:
            if(length == SET_GESTURE_CONTROL_CMD_LENGTH)
            {
                UserGestureControlOperation_3_Response(data);
            }
            break;
        
        default:
            break;
    }  
}

static void UserGraphicEqualizerOperation_2_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_2_Response");
    uint8_t lenSend = 6;
    uint8_t sendBuff[lenSend] = {0};
    uint8_t current_eq_state = 0;

    UserGraphicEqualizerOnOffGet(0, &current_eq_state);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x02;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;
    sendBuff[USER_BLE_IND_DATA0] = 2;//OPeration
    sendBuff[USER_BLE_IND_DATA1] = current_eq_state;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGraphicEqualizerOperation_3_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_3_Response");
    uint8_t lenSend = 26;
    uint8_t sendBuff[lenSend] = {0};

    float fc_num[10] = {31.0, 62.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x16;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;
    sendBuff[USER_BLE_IND_DATA0] = 3;
    sendBuff[USER_BLE_IND_DATA1] = 0x0a;

    for(uint8_t i = 0, j = 0; i < 10; i++)
    {
        sendBuff[USER_BLE_IND_DATA2 + j++] = (uint16_t)fc_num[i] & 0xff;//Band Frequency n
        sendBuff[USER_BLE_IND_DATA2 + j++] = (uint16_t)fc_num[i] >> 8;//
        TRACE(TR_LEVEL_DEBUG, "%s fc_num[%d]=%d", __func__, i, (uint16_t)fc_num[i]);
    }

    DUMP8("%02x", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGraphicEqualizerOperation_4_Response(uint8_t *data)
{
    uint8_t lenSend = 17;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x0d;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;
    sendBuff[USER_BLE_IND_DATA0] = 4;
    sendBuff[USER_BLE_IND_DATA1] = 0;
    sendBuff[USER_BLE_IND_DATA2] = 0;
    sendBuff[USER_BLE_IND_DATA3] = 0x10;
    sendBuff[USER_BLE_IND_DATA4] = 0x41;
    sendBuff[USER_BLE_IND_DATA5] = 0;
    sendBuff[USER_BLE_IND_DATA6] = 0;
    sendBuff[USER_BLE_IND_DATA7] = 0x10;
    sendBuff[USER_BLE_IND_DATA8] = 0xc1;
    sendBuff[USER_BLE_IND_DATA9] = 0;
    sendBuff[USER_BLE_IND_DATA10] = 0;
    sendBuff[USER_BLE_IND_DATA11] = 0x80;
    sendBuff[USER_BLE_IND_DATA12] = 0x3f;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGraphicEqualizerOperation_5_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_5_Response");
    IIR_CFG_T *cfg = app_eq_iir_cfg_user_data_get();
    float freq_gain = 0;
    unsigned char *ptr= NULL;
    uint8_t lenSend = 10;
    uint8_t sendBuff[lenSend] = {0};
    TRACE(TR_LEVEL_DEBUG, "cfg->num:%d", cfg->num);
    if((int)cfg->num > 10 || (int)cfg->num < 0)
    {
        TRACE(TR_LEVEL_ERROR, "cfg->num error");
        return;
    }
    if(data[5] > 0x09 || data[5] < 0)
    {
        TRACE(TR_LEVEL_ERROR, "cfg->param->gain error");
        return;
    }
    //传频点，获取该频点对应的gain
    freq_gain = Creative_App_Get_Single_Freq_Gain(data[5]);

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 6;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;

    sendBuff[USER_BLE_IND_DATA0] = 5;
    sendBuff[USER_BLE_IND_DATA1] = data[5];

    ptr = (unsigned char *)&freq_gain;

    sendBuff[USER_BLE_IND_DATA2] = *ptr;
    sendBuff[USER_BLE_IND_DATA3] = *(ptr + 1);
    sendBuff[USER_BLE_IND_DATA4] = *(ptr + 2);
    sendBuff[USER_BLE_IND_DATA5] = *(ptr + 3);

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGraphicEqualizerOperation_6_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_6_Response");
    uint8_t lenSend = 56;
    uint8_t sendBuff[lenSend] = {0};
    float all_eq_bands = 0;
    unsigned char *ptr= NULL;

    IIR_CFG_T *cfg = app_eq_iir_cfg_user_data_get();

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x34;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0;

    sendBuff[USER_BLE_IND_DATA0] = 6;
    sendBuff[USER_BLE_IND_DATA1] = 0x0a;

    for(uint8_t index = 0, tmp = 0; index < (uint8_t)cfg->num; index++)
    {
        all_eq_bands = Creative_App_Get_Single_Freq_Gain(index);
        ptr = (unsigned char *)&all_eq_bands;
        sendBuff[USER_BLE_IND_DATA2 + (tmp++)] = index;//band level N
        sendBuff[USER_BLE_IND_DATA2 + (tmp++)] = *ptr;
        sendBuff[USER_BLE_IND_DATA2 + (tmp++)] = *(ptr + 1);
        sendBuff[USER_BLE_IND_DATA2 + (tmp++)] = *(ptr + 2);
        sendBuff[USER_BLE_IND_DATA2 + (tmp++)] = *(ptr + 3);
    }
    DUMP8("%02x ", sendBuff, lenSend);
    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static void UserGraphicEqualizerOperation_7_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_7_Response");
    float *ptr = NULL;
    unsigned int gain = 0;
    float app_gain = 0;

    uint8_t band_index = data[5];
    uint8_t band_level_0 = data[6];
    uint8_t band_level_1 = data[7];
    uint8_t band_level_2 = data[8];
    uint8_t band_level_3 = data[9];
    gain = (unsigned int)band_level_3 << 24 | (unsigned int)band_level_2 << 16 | (unsigned int)band_level_1 << 8 | (unsigned int)band_level_0;
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_7_Response gain:0x%08x", gain);
    ptr = (float *)&gain;
    app_gain = *ptr;

    ble_cmd_rsp.ble_status = Creative_App_Set_Single_Freq_Gain(band_index, app_gain);
    if(data[10] == 0x01)
    {
        nv_userdata_flash_flush();
    }
    bt_audio_updata_eq(0);
    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

static void UserGraphicEqualizerOperation_8_Response(uint8_t *data, uint16_t length)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_8_Response");
    uint8_t index = 0;
    uint8_t tmp = 0;
    uint8_t total_num_bands = data[5];//total number of bands level in this payload
    uint8_t band_index = 0;//band n index
    uint8_t band_level_0 = 0;//band n level
    uint8_t band_level_1 = 0;//band n+1 level
    uint8_t band_level_2 = 0;//band n+2 level
    uint8_t band_level_3 = 0;//band n+3 level

    unsigned int gain = 0;
    float *ptr = NULL;
    float app_gain = 0;

    uint8_t need_save = 0;
    uint8_t total_length = 0;

    total_length = total_num_bands * 5 + 7;

    if(length == total_length)
    {
        need_save = data[total_length - 1];
    }
    else
    {
        TRACE(TR_LEVEL_ERROR, "length error");
        UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, BLE_STATUS_INVALID_PARAMETER);
        return;
    }
    if(need_save != 0x01)
    {
        TRACE(TR_LEVEL_ERROR, "not need save");
        UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, BLE_STATUS_INVALID_PARAMETER);
        return;
    }

    TRACE(TR_LEVEL_DEBUG, "total_length:%d", total_length);
    for(index = 0; index < total_num_bands; index++)
    {
        band_index = data[6 + (tmp++)];
        // TRACE(TR_LEVEL_DEBUG, "band_index:%d", band_index);
        band_level_0 = data[6 + (tmp++)];
        // TRACE(TR_LEVEL_DEBUG, "band_level_0:%d", band_level_0);
        band_level_1 = data[6 + (tmp++)];
        // TRACE(TR_LEVEL_DEBUG, "band_level_1:%d", band_level_1);
        band_level_2 = data[6 + (tmp++)];
        // TRACE(TR_LEVEL_DEBUG, "band_level_2:%d", band_level_2);
        band_level_3 = data[6 + (tmp++)];
        // TRACE(TR_LEVEL_DEBUG, "band_level_3:%d", band_level_3);

        gain = (unsigned int)band_level_3 << 24 | (unsigned int)band_level_2 << 16 | (unsigned int)band_level_1 << 8 | (unsigned int)band_level_0;
        ptr = (float *)&gain;
        app_gain = *ptr;
        // TRACE(TR_LEVEL_DEBUG, "band_index:%d,app_gain:%lf", band_index, (double)app_gain);
        ble_cmd_rsp.ble_status = Creative_App_Set_Single_Freq_Gain(band_index, app_gain);
    }
    nv_userdata_flash_flush();
    bt_audio_updata_eq(0);
    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

static void UserGraphicEqualizerOperation_9_Response(uint8_t *data)
{
    TRACE(TR_LEVEL_DEBUG, "UserGraphicEqualizerOperation_9_Response");
    uint8_t EQ_State = 0;

    EQ_State = data[5];//ON:1  Off:0

    audio_eq_set_onoff(EQ_State, AUDIO_EQ_TYPE_HW_DAC_IIR);

    if(audio_eq_get_onoff())
    {
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_SUCCESS;
    }else{
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_FAILURE;
    }
    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

void UserGraphicEqualizerResponse(uint8_t *data, uint16_t length)
{
    TRACE(TR_LEVEL_DEBUG, "%s", __func__);
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 44 01 00 02
        case 0x02:
            if(length == GET_GRAPHIC_EQUALIZER_QUERY_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_2_Response(data);
            }
            break;

        //6a 44 01 00 03
        case 0x03:
            if(length == GET_TOTAL_NUMBER_OFBANDS_AVAILABLE_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_3_Response(data);
            }
            break;
        
        //6a 44 01 00 04
        case 0x04:
            if(length == GET_BAND_RANG_QUERY_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_4_Response(data);
            }
            break;
        
        //6a 44 02 00 05 xx(0-9)
        case 0x05:
            if(length == GET_INDIVIDUAL_BAND_LEVEL_QUERY_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_5_Response(data);
            }
            break;
        
        //6a 44 01 00 06
        case 0x06:
            if(length == GET_ALL_BANDS_LEVEL_QUERY_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_6_Response(data);
            }
            break;
        
        //6a 44 07 00 07 xx xx xx xx xx xx
        case 0x07:
            if(length == SET_INDIVIDUAL_BAND_LEVEL_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_7_Response(data);
            }
            break;
        
        //6a 44 0d 00 
        //08 0a
        //00 xx xx xx xx
        //01 xx xx xx xx 02 xx xx xx xx 03 xx xx xx xx 
        //04 xx xx xx xx 05 xx xx xx xx 06 xx xx xx xx
        //07 xx xx xx xx 08 xx xx xx xx 09 xx xx xx xx 
        //01/00
        case 0x08:
            if(length == SET_ALL_GRAPHIC_EQUALIZER_BAND_LEVEL_CMD_LENGTH)
            {
                UserGraphicEqualizerOperation_8_Response(data, length);
            }
            break;
        
        //6a 44 02 00 09 xx
        case 0x09:
            UserGraphicEqualizerOperation_9_Response(data);
            break;

        default: break;
    } 
}

void UserLowLatencyModeResponse(uint8_t *data)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 46 01 00 00
        case 0x00://Low Latency Mode Query
            UserLowLatencyModeOperation_0_Response(data);
            break;

        //6a 46 02 00 01 xx
        case 0x01://Set Low Latency Mode
            UserLowLatencyModeOperation_1_Response(data);
            break;

        default: break;
    }
}

static void UserAudioPromptOperation_0_Response(uint8_t *data)
{
    uint8_t lenSend = 6;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x02;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x00;
    sendBuff[USER_BLE_IND_DATA1] = user_ibrt_struct.user_audio_prompt;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

void user_audio_prompt_set(uint8_t onoff)
{
    TRACE(0, "%s %d", __func__, onoff);
    if(0x01 == onoff)
    {
        user_ibrt_struct.user_audio_prompt = true;
        // app_ibrt_customif_action_status_send(NULL, SYNC_USER_AUIO_PROMPT);
    }
    else
    {
        user_ibrt_struct.user_audio_prompt = false;
        // app_ibrt_customif_action_status_send(NULL, SYNC_USER_AUIO_PROMPT);
    }
}

static void UserAudioPromptOperation_1_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    user_audio_prompt_set(data[5]);
    ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_SUCCESS;
    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
}

void UserAudioPromptResponse(uint8_t *data, uint16_t length)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        //6a 48 01 00 00
        case 0x00:
            UserAudioPromptOperation_0_Response(data);
            break;

        //6a 48 02 00 01 xx
        case 0x01:
            if(length == GET_AUDIO_PROMPT_QUERY_CMD_LENGTH)
            {
                UserAudioPromptOperation_1_Response(data);
            }
            break;

        default: break;
    }
}

void UserBluetoothSinkResponse(uint8_t *data)
{
    uint8_t operate = 0x00;
    operate = data[4];
    switch(operate)
    {
        case 0x00:
            UserBluethoothSinkOperation_0_Response(data);
            break;

        //6a 60 01 00 01
        case 0x01:
            UserBluethoothSinkOperation_1_Response(data);
            break;
        
        //6a 60 01 00 02
        case 0x02:
            UserBluethoothSinkOperation_2_Response(data);
            break;

        //6a 60 01 00 03
        case 0x03:
            UserBluethoothSinkOperation_3_Response(data);
            break;

        //6a 60 01 00 04
        case 0x04:
            UserBluethoothSinkOperation_4_Response(data);
            break;

        case 0x05:
            UserBluethoothSinkOperation_5_Response(data);
            break;
        
        default: break;
    }
}

extern int app_reset(void);
void UserFactoryResetResponse(uint8_t *data)
{
    // uint8_t eq_off_req[6] = {0x6A, 0x44, 0x02, 0x00, 0x02, 0x00};
    // app_datapath_server_send_data_via_notification(eq_off_req, 6);
    // nv_userdata_reset();
    // hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_TWS_ON);
    // app_reset();
    TRACE(1, "%s",__func__);
    ble_cmd_rsp.GraphicEqualizerFlag = 1;
    ble_cmd_rsp.AudioPromptFlag = 1;
    ble_cmd_rsp.LowLatencyFlag = 1;

   //EQ OFF
   UserGraphicEqualizerOnOffSet(0, 0);
 
    // nv_userdata_reset();
    app_keyinfo_user_data_default();
	app_eq_user_data_default();

    user_audio_prompt_set(1);
    user_lowlatency_mode_set(0);

    nv_userdata_flash_flush();
    app_state_handle_start(APP_STATE_HANDLE_FACTORY_RESET_id);
}

void UserBleSifiProtocolTunnelResponse(uint8_t *data, uint16_t len)
{
    uint8_t lenSend = 9;
    uint8_t sendBuff[lenSend] = {0};

    if(data[USER_BLE_SET_OPERATION] == 0x00)
    {
        sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
        sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
        sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x05;
        sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;

        sendBuff[USER_BLE_OPERATION_IND_DATA0] = 0x00;
        sendBuff[USER_BLE_OPERATION_IND_DATA1] = 0x00;
        sendBuff[USER_BLE_OPERATION_IND_DATA2] = 0x00;
        sendBuff[USER_BLE_OPERATION_IND_DATA3] = 0x00;
        sendBuff[USER_BLE_OPERATION_IND_DATA4] = 0x00;

        app_datapath_server_send_data_via_notification(sendBuff, lenSend);
    }
    else if(data[USER_BLE_SET_OPERATION] == 0x01)
    {
        app_datapath_server_send_data_via_notification(data, len);
    }
}
