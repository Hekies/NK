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

#define CUSTOM_BLE_DATA_LEN (218)

user_ble_cmd_rsp_s ble_cmd_rsp;


static void UserAcknowledgeFromDeviceResponse(uint8_t *data, uint16_t len, user_ble_status ble_status)
{
    uint8_t lenSend = len;
    uint8_t sendBuff[lenSend] = {0};

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = BLE_CMD_ACKNOWLEDGE_FROM_DEVICE;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x03;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = data[USER_BLE_IND_CMD];//cmd
    sendBuff[USER_BLE_IND_DATA1] = ble_status;//status
    sendBuff[USER_BLE_IND_DATA2] = data[4];//operation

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
/*60 c2 29 d0
*01100000 11000010 00101001 11010000
*Major    Minor    Year     Month    Day      Hr     Quarter Path
*Bit31-29 Bit28-23 Bit22-19 Bit18-15 Bit14-10 Bit9-5 Bit4-0
*011      000001   1000     0100     01010    01110  10000
*3        1        8        4        10       14     20
*3.0.240401.1120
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
    sendBuff[USER_BLE_IND_DATA2] = 0xd0;//Firmware Version
    sendBuff[USER_BLE_IND_DATA3] = 0x29;
    sendBuff[USER_BLE_IND_DATA4] = 0xc2;
    sendBuff[USER_BLE_IND_DATA5] = 0x60;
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
    if(user_get_battery_currvolt() <= 3400)
    {
        sendBuff[USER_BLE_IND_DATA4] = 0x01;
    }
    else
    {
        sendBuff[USER_BLE_IND_DATA4] = 0x00;
    }   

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

static void user_lowlatency_mode_set(uint8_t onoff)
{
    TRACE(0, "%s %d", __func__, onoff);
    uint8_t status = 0;
    if(0x01 == onoff)
    {
        user_ibrt_struct.music_or_game = GAME_MODE;
        status = GAME_MODE;
        app_ibrt_gamemode_cmd_send(&status, 1);
    }
    else
    {
        user_ibrt_struct.music_or_game = MUSIC_MODE;
        status = MUSIC_MODE;
        app_ibrt_gamemode_cmd_send(&status, 1);
    }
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

static void UserLowLatencyModeOperation_1_Response(uint8_t *data)
{
    TRACE(0, "%s", __func__);
    user_lowlatency_mode_set(data[5]);
    if(user_ibrt_struct.music_or_game == GAME_MODE)
    {
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_SUCCESS;
    }
    else
    {
        ble_cmd_rsp.ble_status = BLE_STATUS_GENERAL_FAILURE;
    }
    UserAcknowledgeFromDeviceResponse(data, ACK_DATA_LEN, ble_cmd_rsp.ble_status);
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
    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();
    app_ui_need_disconnect_mob_on_pairing(&p_mobile_info->mobile_addr);
}

static void customer_disconnect_mobile(void)
{
    user_disconnected_all_mobile_link();
}

static void customer_reconnect_mobile(uint8_t onoff)
{
    // app_bt_profile_connect_manager_opening_reconnect();
    TRACE(1, "%s", __func__);

    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();

    if(app_ui_in_pairing_mode())
    {
        //在配对状态,则取消配对
        customer_cancel_pairng();
    }

    if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
    {
        //手机连接成功,则断开连接
        customer_disconnect_mobile();
    }

    if (app_tws_is_connected()) //tws已连接
    {
    }else{
        if(app_ibrt_if_is_tws_in_pairing_state())//tws在配对状态
        {
        }else{
            if(user_box_get_box_action() == OPEN_BOX_ACTION)
            {
                user_box_open_box_event(NULL,NULL);
                ble_cmd_rsp.nt_manual = onoff;
            }else{
                ble_cmd_rsp.nt_manual = 0x00;
            }
        }
    }
}

static void UserBluethoothSinkOperation_0_Response(uint8_t *data)
{
    uint8_t lenSend = 14;
    uint8_t status = 0x00;
    uint8_t sendBuff[lenSend] = {0};

    uint8_t command = 0x00;
    command = data[5];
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
            status = 0x80;
            break;
    }

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x0a;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x60;//bt sink control
    sendBuff[USER_BLE_IND_DATA1] = status;//general success
    sendBuff[USER_BLE_IND_DATA2] = 0x00;//set
    sendBuff[USER_BLE_IND_DATA4] = 0x00;
    sendBuff[USER_BLE_IND_DATA5] = 0x00;
    sendBuff[USER_BLE_IND_DATA6] = 0x00;
    sendBuff[USER_BLE_IND_DATA7] = 0x00;
    sendBuff[USER_BLE_IND_DATA8] = 0x00;
    sendBuff[USER_BLE_IND_DATA9] = 0x00;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

static uint8_t edf_connect_if_bt_status_get(void)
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
    uint8_t lenSend = 7;
    uint8_t BluethoothStatus = 0;
    uint8_t sendBuff[lenSend] = {0};

    BluethoothStatus = edf_connect_if_bt_status_get();

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x03;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0x01;
    sendBuff[USER_BLE_IND_DATA1] = BluethoothStatus;
    sendBuff[USER_BLE_IND_DATA2] = 0x01;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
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
    uint8_t lenSend = 8;
    uint8_t sendBuff[lenSend] = {0};
    uint32_t FeatureMask = 0;

    FeatureMask |= (0x00000001);//Battery Status Query
    FeatureMask |= (0x00000001 << 1);//Gesture Control
    FeatureMask |= (0x00000001 << 2);//Graphic Equalizer
    FeatureMask |= (0x00000001 << 3);//noise control
    FeatureMask |= (0x00000001 << 4);//Low Latency Mode
    FeatureMask |= (0x00000001 << 5);//Volume Control
    FeatureMask |= (0x00000001 << 6);//OTA Firmware Upgrade
    FeatureMask |= (0x00000001 << 7);//Left earbud
    FeatureMask |= (0x00000001 << 8);//Right earbud
    FeatureMask |= (0x00000001 << 9);//space audio
    FeatureMask |= (0x00000001 << 10);//Audio Prompt
    FeatureMask |= (0x00000001 << 11);//Product Color

    sendBuff[USER_BLE_IND_HEAD] = USER_BLE_HEAD;
    sendBuff[USER_BLE_IND_CMD] = data[USER_BLE_IND_CMD];
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH0] = 0x04;
    sendBuff[USER_BLE_IND_PAYLOAD_LENGTH1] = 0x00;
    sendBuff[USER_BLE_IND_DATA0] = 0xd7;//FeatureMask & 0xff;
    sendBuff[USER_BLE_IND_DATA1] = 0x05;//FeatureMask >> 8;
    sendBuff[USER_BLE_IND_DATA2] = 0x00;//FeatureMask >> 16;
    sendBuff[USER_BLE_IND_DATA3] = 0x00;//FeatureMask >> 24;

    app_datapath_server_send_data_via_notification(sendBuff, lenSend);
}

void UserGraphicEqualizerResponse(uint8_t *data)
{
    TRACE(0, "%s", __func__);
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

        //6a 46 01 00 01 xx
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

static void user_audio_prompt_set(uint8_t onoff)
{
    TRACE(0, "%s %d", __func__, onoff);
    if(0x01 == onoff)
    {
        user_ibrt_struct.user_audio_prompt = true;
        app_ibrt_customif_action_status_send(NULL, SYNC_USER_AUIO_PROMPT);
    }
    else
    {
        user_ibrt_struct.user_audio_prompt = false;
        app_ibrt_customif_action_status_send(NULL, SYNC_USER_AUIO_PROMPT);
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
    uint8_t eq_off_req[6] = {0x6A, 0x44, 0x02, 0x00, 0x02, 0x00};
    app_datapath_server_send_data_via_notification(eq_off_req, 6);
    user_box_clear_all_pair_event(NULL, NULL);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_TWS_ON);
    app_reset();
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
