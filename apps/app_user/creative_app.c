#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "earbud_ux_api.h"
#include "hal_trace.h"
#include "user_apps.h"
#include "user_flash.h"
#include "user_key.h"
#include "creative_app.h"
#include "user_ble_communicate.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_custom_cmd.h"
#include "earbud_ux_api.h"
#include "user_ble_communicate.h"
#include "hal_trace.h"
#include "app_battery.h"
#include "user_apps.h"
#include "app_bt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_customif_cmd.h"
#include "user_factory_flash.h"
#include "audio_process.h"
#include "creative_app.h"

extern IIR_CFG_T * audio_eq_hw_dac_iir_cfg_list[EQ_HW_DAC_IIR_LIST_NUM];

// static uint32_t g_left_double_click = 0; // 固件的左边双击键值
int Honor_set_left_double_click(uint32_t value)
{
    nv_userdata_set_left_double(value);
    user_key_honor_set_left_double(value);
    // g_left_double_click = value;
    return WEARSDK_SUCCESS;
}

int Honor_get_left_double_click(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_left_double();
    return WEARSDK_SUCCESS;
}

// static uint32_t g_right_double_click = 0; // 固件的右边双击键值
int Honor_set_right_double_click(uint32_t value)
{
    nv_userdata_set_right_double(value);
    user_key_honor_set_right_double(value);
    // g_right_double_click = value;
    return WEARSDK_SUCCESS;
}

int Honor_get_right_double_click(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_right_double();
    return WEARSDK_SUCCESS;
}

// static uint32_t g_left_triple_click = 0; // 固件的左边三击键值
int Honor_set_left_triple_click(uint32_t value)
{
	nv_userdata_set_left_triple(value);
	user_key_honor_set_left_triple(value);
    // g_left_triple_click = value;
    return WEARSDK_SUCCESS;
}

int Honor_get_left_triple_click(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_left_triple();
    return WEARSDK_SUCCESS;
}

// static uint32_t g_right_triple_click = 0; // 固件的右边三击键值
int Honor_set_right_triple_click(uint32_t value)
{
	nv_userdata_set_right_triple(value);
	user_key_honor_set_right_triple(value);
    // g_right_triple_click = value;
    return WEARSDK_SUCCESS;
}

static int Honor_get_right_triple_click(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_right_triple();
    return WEARSDK_SUCCESS;
}

static int Honor_set_left_longpress_repeat(uint32_t value)
{
    nv_userdata_set_left_longpress_repeat(value);
	user_key_honor_set_left_longpress_repeat(value);
    return WEARSDK_SUCCESS;
}

static int Honor_get_left_longpress_repeat(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_left_longpress_repeat();
    return WEARSDK_SUCCESS;
}

static int Honor_set_right_longpress_repeat(uint32_t value)
{
    nv_userdata_set_right_longpress_repeat(value);
	user_key_honor_set_right_longpress_repeat(value);
    return WEARSDK_SUCCESS;
}

static int Honor_get_right_longpress_repeat(uint32_t *valuePtr)
{
    *valuePtr = nv_userdata_get_right_longpress_repeat();
    return WEARSDK_SUCCESS;
}

int Creative_get_none_key_setting(uint32_t *valuePtr)
{
    *valuePtr = CONTROL_ACTION_NOT_DEFINE;//ACTION_NONE;
    return WEARSDK_SUCCESS;
}

DevCtrlNumberType g_devCtrlNumberTypeArrayAll[] = {
    { KEY_SET_SERVICE, NOT_SUPPORTED,  NULL,  Creative_get_none_key_setting },//0x01

    { KEY_SET_SERVICE, SINGLE_TAP_LEFT,  NULL,  Creative_get_none_key_setting },//0x02
    { KEY_SET_SERVICE, SINGLE_TAP_RIGHT,  NULL,  Creative_get_none_key_setting },//0x04

    { KEY_SET_SERVICE, DOUBLE_TAP_LEFT,  Honor_set_left_double_click,  Honor_get_left_double_click },	//左边双击 //0x08
    { KEY_SET_SERVICE, DOUBLE_TAP_RIGHT, Honor_set_right_double_click, Honor_get_right_double_click },//右边双击 /0x10

    { KEY_SET_SERVICE, TIRPLE_TAP_LEFT,  Honor_set_left_triple_click,  Honor_get_left_triple_click },	//左边三击 //0x20
    { KEY_SET_SERVICE, TRIPLE_TAP_RIGHT, Honor_set_right_triple_click, Honor_get_right_triple_click },//右边三击 //0x40

    { KEY_SET_SERVICE, LONG_TAP_LEFT,  Honor_set_left_longpress_repeat,  Honor_get_left_longpress_repeat },	//左边持续长按 0x80
    { KEY_SET_SERVICE, LONG_TAP_RIGHT, Honor_set_right_longpress_repeat, Honor_get_right_longpress_repeat },//右边持续长按 0x0100

    { KEY_SET_SERVICE, LONG_LONG_TAP_LEFT,  NULL,  Creative_get_none_key_setting }, //0x0200
    { KEY_SET_SERVICE, LONG_LONG_TAP_RIGHT,  NULL,  Creative_get_none_key_setting }, //0x0400

    { KEY_SET_SERVICE, PRESS_CONTINUOUSLY_LEFT,  NULL,  Creative_get_none_key_setting }, //0x0800
    { KEY_SET_SERVICE, PRESS_CONTINUOUSLY_RIGHT,  NULL,  Creative_get_none_key_setting }, //0x010000
};

DevCtrlNumberType g_devCtrlNumberTypeArray[] = {
    { KEY_SET_SERVICE, DOUBLE_TAP_LEFT,  Honor_set_left_double_click,  Honor_get_left_double_click },	//左边双击
    { KEY_SET_SERVICE, DOUBLE_TAP_RIGHT, Honor_set_right_double_click, Honor_get_right_double_click },//右边双击

    { KEY_SET_SERVICE, TIRPLE_TAP_LEFT,  Honor_set_left_triple_click,  Honor_get_left_triple_click },	//左边三击
    { KEY_SET_SERVICE, TRIPLE_TAP_RIGHT, Honor_set_right_triple_click, Honor_get_right_triple_click },//右边三击

    { KEY_SET_SERVICE, LONG_TAP_LEFT,  Honor_set_left_longpress_repeat,  Honor_get_left_longpress_repeat },	//左边持续长按
    { KEY_SET_SERVICE, LONG_TAP_RIGHT, Honor_set_right_longpress_repeat, Honor_get_right_longpress_repeat },//右边持续长按
};

int WearSdkPropertyGetUint32(uint32_t propertyIndex, uint32_t *valueUint32)
{
    TRACE(0, "WearSdkPropertyGetUint32");
    unsigned int total = sizeof(g_devCtrlNumberTypeArray) / sizeof(DevCtrlNumberType);
    TRACE(0, "---- %d / %u", total, propertyIndex);
    for(unsigned int index = 0; index < total; index++)
    {
        TRACE(0, "index:%d / %d", index, g_devCtrlNumberTypeArray[index].propertyIndex);
        if(propertyIndex != g_devCtrlNumberTypeArray[index].propertyIndex)
        {
            // TRACE(0, "%s  %d", __func__, __LINE__);
            continue;
        }

        if(g_devCtrlNumberTypeArray[index].getPropFunc == NULL) 
        {
            TRACE(0, "exit for while");
            break;
        }
        return g_devCtrlNumberTypeArray[index].getPropFunc(valueUint32);
    }
    TRACE(0, "|%u] unsupport!!!", propertyIndex);
    return ACTION_NONE;
}

uint32_t gesture_control_mask_control[GESTURE_CONTROL_ACTION_MAX] = {0};
void WearSdkPropertyGetAllUint32(uint32_t propertyIndex, uint32_t *valueUint32_buff, uint8_t *number_gesture)
{
    // TRACE(0, "%s", __func__);
    uint32_t gesture_control_mask = 0;
    unsigned int total = sizeof(g_devCtrlNumberTypeArray) / sizeof(DevCtrlNumberType);
    for(unsigned int index = 0; index < total; index++)
    {
        gesture_control_mask = propertyIndex & (DOUBLE_TAP_LEFT << index);

        if(gesture_control_mask == g_devCtrlNumberTypeArray[index].propertyIndex)
        {
            TRACE(0, "WearSdkPropertyGetAllUint32 %d  0x%08x", __LINE__, gesture_control_mask);
            gesture_control_mask_control[index * 2] = gesture_control_mask;

            (*number_gesture)++;

            g_devCtrlNumberTypeArray[index].getPropFunc(valueUint32_buff);
            TRACE(0, "WearSdkPropertyGetAllUint32 %d  0x%08x", __LINE__, (*valueUint32_buff));
            gesture_control_mask_control[(index * 2) + 1] = (*valueUint32_buff);
            TRACE(0, "WearSdkPropertyGetAllUint32 %d  0x%08x", __LINE__, (gesture_control_mask_control[(index * 2) + 1]));
        }
    }
    DUMP32("%08x ", gesture_control_mask_control, GESTURE_CONTROL_ACTION_MAX);
}

uint8_t WearSdkPropertySetUint32(unsigned int serviceIndex, uint32_t propertyIndex, uint32_t valueUint32)
{
    TRACE(0, "WearSdkPropertySetUint32 svc[%u], prop[%u], value:0x%08x", serviceIndex, propertyIndex, valueUint32);
    // uint8_t device_id = app_bt_audio_get_device_for_user_action();
    // struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    unsigned int total = sizeof(g_devCtrlNumberTypeArrayAll) / sizeof(DevCtrlNumberType);
    for (unsigned int index = 0; index < total; index++)
    {
        if (serviceIndex != g_devCtrlNumberTypeArrayAll[index].serviceIndex) {
            continue;
        }

        if (propertyIndex != g_devCtrlNumberTypeArrayAll[index].propertyIndex) {
            continue;
        }

        if (g_devCtrlNumberTypeArrayAll[index].setPropFunc == NULL) {
            TRACE(0, "WearSdkPropertySetUint32 NULL key_setting");
            break;
        }
		// nv_userdata_set_update(true);
        // TRACE(0, "[%s][%d|0x%02x]", __func__, __LINE__, app_tws_get_ibrt_role(&curr_device->remote));
        // if(IBRT_MASTER == app_tws_get_ibrt_role(&curr_device->remote))
		{
			// unsigned int buff[3] = {0};
			// buff[0] = serviceIndex;
			// buff[1] = propertyIndex;
			// buff[2] = valueUint32;
			// app_ibrt_customif_action_status_send((uint8_t *)buff, SYNC_WEARSDK_PROPERTY);
		}
		
        g_devCtrlNumberTypeArrayAll[index].setPropFunc(valueUint32);

        return BLE_STATUS_GENERAL_SUCCESS;
    }
    TRACE(0, "[%u|%u] unsupport!!!", serviceIndex, propertyIndex);
    return BLE_STATUS_GENERAL_FAILURE;
}

float Creative_App_Get_Single_Freq_Gain(uint8_t freq_point)
{
    IIR_CFG_T *cfg = app_eq_iir_cfg_user_data_get();
    for(int index = 0; index < (uint8_t)cfg->num; index++)
    {
        if(index != freq_point)
        {
            continue;
        }
        return cfg->param[index].gain;
    }
    return WEARSDK_ERR_COMMON_END;
}

user_ble_status Creative_App_Set_Single_Freq_Gain(uint8_t freq_point, float gain)
{
    IIR_CFG_T *cfg = app_eq_iir_cfg_user_data_get();
    cfg->param[freq_point].gain = gain;
    app_eq_iir_cfg_user_data_set(cfg);

    if(audio_eq_hw_dac_iir_cfg_list[0]->num != 10)
    {
        TRACE(TR_LEVEL_DEBUG, "audio_eq_hw_dac_iir_cfg_list[0]->num ERROR");
        return BLE_STATUS_GENERAL_FAILURE;
    }

    for(uint8_t i = 0; i < audio_eq_hw_dac_iir_cfg_list[0]->num; i++)
    {
        audio_eq_hw_dac_iir_cfg_list[0]->param[i].fc = user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save->param[i].fc;
        audio_eq_hw_dac_iir_cfg_list[0]->param[i].gain = user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save->param[i].gain;
    }
    return BLE_STATUS_GENERAL_SUCCESS;
}