#ifdef JX_29506_KEY_FUNC
#include <stdint.h>
#include <stdlib.h>
#include "user_key.h"
#include "hal_trace.h"
#include "app_key.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_keyboard.h"
#include "audio_policy.h"
#include "app_ibrt_internal.h"
#include "app_media_player.h"
#include "creative_app.h"
#include "user_flash.h"
#include "tgt_hardware.h"
#include "app_ibrt_customif_cmd.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "earbud_profiles_api.h"
#include "user_ble.h"
#include "user_box.h"
uint16_t keyval_first_outbox_giveup = 0;
extern int open_siri_flag;

osMutexDef(KEY_INFO_MUTEX);
void *user_key_cfg_mutex = NULL;
user_key_cfg g_user_key_cfg = {0};

void user_switch_game_mode(void)
{
    if(app_tws_ibrt_tws_link_connected())
    {
        TWS_UI_ROLE_E local_role = app_ui_get_current_role();
        if(TWS_UI_SLAVE != local_role)
        {
            media_PlayAudio(AUD_ID_BT_LOW_LATENCY_ON, 0);
        }
        user_ibrt_struct.music_or_game = GAME_MODE;
        app_user_creative_low_latency_set(GAME_MODE);
        // nv_userdata_flash_flush();//更新flash
        uint8_t status = GAME_MODE;
        app_ibrt_gamemode_cmd_send(&status, 1);
        TRACE(0, "Enter user_switch_game_mode");
        app_state_handle_start(APP_STATE_LATENCY_id);
    }
}

void user_switch_normal_mode(void)
{
    if(app_tws_ibrt_tws_link_connected())
    {
        TWS_UI_ROLE_E local_role = app_ui_get_current_role();
        if(TWS_UI_SLAVE != local_role)
        {
            media_PlayAudio(AUD_ID_BT_LOW_LATENCY_OFF, 0);
        }
        uint8_t status = MUSIC_MODE;
        user_ibrt_struct.music_or_game = MUSIC_MODE;
        app_user_creative_low_latency_set(MUSIC_MODE);
        // nv_userdata_flash_flush();//更新flash
        app_ibrt_gamemode_cmd_send(&status, 1);
        TRACE(0, "Enter user_switch_normal_mode");
        app_state_handle_start(APP_STATE_LATENCY_id);
    }
}

int user_key_common_handle(APP_KEY_STATUS *status, void *param)
{
	int ret = 0;

	if(keyval_first_outbox_giveup)
	{
		TRACE(0, "first time out box not res key");
		ret = 1;
		return ret;
	}

    if(status->event == APP_KEY_EVENT_LONGLONGPRESS)
    {
        bt_key_handle_func_longlongpress();
        ret = 1;
        return ret;
    }
	TRACE(0,"user_key_common_handle: %d", ret);
	return ret;
}

const user_key_cfg g_user_key_default_cfg = {
    /* ************** single mode************** */
    //left val, rsp
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_VOICE_ASSIST | KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // long press
    0, 0, // long long press
    KEY_VOLUME_DOWN, 1, // repeat press

    //right val, rsp
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_NEXT_MUSIC | KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // long press
    0, 0, // long long press
    KEY_VOLUME_UP, 1, // repeat press

    /* ************** tws mode************** */
    //left val, rsp
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_VOICE_ASSIST | KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // long press
    0, 0, // long long press
    KEY_VOLUME_DOWN, 1, // repeat press

    //right val, rsp
    0, 0, // click
    KEY_PLAY_PAUSE | KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER, 1, // double click
    KEY_NEXT_MUSIC | KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER, 1, // triple click
    0, 0, // ultra click
    0, 0, // five click
    KEY_RESIST_ANSWER | KEY_3WAY_INCALLING_RESERVE_HUNG_UP, 1, // long press
    0, 0, // long long press
    KEY_VOLUME_UP, 1, // repeat press
};


// void app_play_touch_tone(APP_KEY_STATUS *status, void *param)
// {
//     media_PlayAudio(AUD_ID_BT_TOUCH, 0);
// }

void app_tws_ibrt_key_search_ui(APP_KEY_STATUS *status, void *param)
{
    TRACE(0, "app_tws_ibrt_key_search_ui");
    uint8_t device_id = app_bt_audio_get_device_for_user_action();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

	status->param = app_ibrt_middleware_is_right_side();

	if(user_key_common_handle(status, param) == 1)
	{
		return;
	}

    if (IBRT_SLAVE == app_tws_get_ibrt_role(&curr_device->remote) && (status->event != HAL_KEY_EVENT_LONGLONGPRESS))
    {
        app_ibrt_if_keyboard_notify_v2(&curr_device->remote, status, param);
    }
    else
    {
        user_ibrt_struct.is_peer_key = false;
        app_ibrt_normal_ui_handle_key_v2(&curr_device->remote, status, param);
    }
}

//荣耀双击按键值做转换
static uint32_t user_key_honor_double_val_to_key_val(uint32_t val)
{
	uint32_t key_val = 0x0;
	TRACE(1,"honor_double:0x%08x", val);
	switch (val) {
		case WEARSDK_DOUBLE_NONE:
			key_val |= KEY_FUNC_INVALID;
			break;
		case WEARSDK_DOUBLE_PLAY_PAUSE:
			key_val |= KEY_PLAY_PAUSE;
			break;
		case WEARSDK_DOUBLE_BACK_SONG:
			key_val |= KEY_LAST_MUSIC;
			break;
		case WEARSDK_DOUBLE_NEXT_SONG:
			key_val |= KEY_NEXT_MUSIC;
			break;
		case WEARSDK_DOUBLE_GAME_NOMAL:
			key_val |= KEY_MUSIC_GAME;
			break;
		case WEARSDK_DOUBLE_VOICE:
			key_val |= KEY_VOICE_ASSIST;
			break;
		default:
			TRACE(1,"doublekeyvalerr");
			return 0x0;
	}
	return key_val;
}

//荣耀三击按键值做转换
static uint32_t user_key_honor_triple_val_to_key_val(uint32_t val)
{
	uint32_t key_val = 0x0;
	TRACE(1,"honor_triple:%d", val);
	switch (val) {
		case WEARSDK_TRIPLE_NONE:
			key_val |= KEY_FUNC_INVALID;
			break;
        case WEARSDK_TRIPLE_PLAY_PAUSE:
            key_val |= KEY_PLAY_PAUSE;
            break;
		case WEARSDK_TRIPLE_GAME_NOMAL:
			key_val |= KEY_MUSIC_GAME;
			break;
		case WEARSDK_TRIPLE_NEXT_SONG:
			key_val |= KEY_NEXT_MUSIC;
			break;
		case WEARSDK_TRIPLE_BACK_SONG:
			key_val |= KEY_LAST_MUSIC;
			break;
        case WEARSDK_TRIPLE_VOICE:
            key_val |= KEY_VOICE_ASSIST;
            break;
		default:
			TRACE(1,"triplekeyvalerr");
			return 0x0;
	}
	return key_val;
}

//创新持续长按按键值做转换
static uint32_t user_key_honor_longpress_repeat_val_to_key_val(uint32_t val)
{
	uint32_t key_val = 0x0;
	TRACE(1,"longpress_repeat:%d", val);
	switch (val) {
		case WEARSDK_LONGPRESS_REPEAT_NONE:
			key_val |= KEY_FUNC_INVALID;
			break;
        case WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN:
            key_val |= KEY_VOLUME_DOWN;
            break;
		case WEARSDK_LONGPRESS_REPEAT_VOLUME_UP:
			key_val |= KEY_VOLUME_UP;
			break;
		default:
			TRACE(1,"longpress_repeat keyval err");
			return 0x0;
	}
	return key_val;
}

void user_key_honor_set_left_double(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	key_val = user_key_honor_double_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_left_double 0x%08x", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
    // TRACE(0, "user_key_honor_set_left_double %d", g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val);
    // TRACE(0, "user_key_honor_set_left_double %d", g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val);
}

void user_key_honor_set_right_double(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val &= KEY_ANSWER | KEY_HUNG_UP | KEY_DIAL_HUNG_UP | KEY_3WAY_INCALLING_RESERVE_ANSWER;
	key_val = user_key_honor_double_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_right_double %d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
}

void user_key_honor_set_left_triple(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER;
	key_val = user_key_honor_triple_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_left_triple %d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
}

void user_key_honor_set_right_triple(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val &= KEY_3WAY_INCALLING_HUNGUP_ANSWER | KEY_3WAY_CALLING_SWITCH_OVER;
	key_val = user_key_honor_triple_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_right_triple %d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
}

void user_key_honor_set_left_longpress_repeat(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	key_val = user_key_honor_longpress_repeat_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_left_longpress_repeat %d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
}

void user_key_honor_set_right_longpress_repeat(uint32_t val)
{
	uint32_t key_val = 0x0;
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val &= 0x0;
	key_val = user_key_honor_longpress_repeat_val_to_key_val(val);
    TRACE(0, "user_key_honor_set_right_longpress_repeat %d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
}

static void user_key_honor_params_load(void)
{
	uint32_t key_val = 0x0;

	TRACE(0, "user_key_honor_params_load");
	
	//左耳双击按键
	key_val = user_key_honor_double_val_to_key_val(nv_userdata_get_left_double());
	TRACE(0, "user_key_honor_params_load default left double:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

	//右耳双击按键
	key_val = user_key_honor_double_val_to_key_val(nv_userdata_get_right_double());
	TRACE(0, "user_key_honor_params_load default right double:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_DOUBLECLICK_EVENT].key_val |= key_val;

	//左耳三击
	key_val = user_key_honor_triple_val_to_key_val(nv_userdata_get_left_triple());
	TRACE(0, "user_key_honor_params_load default left triple:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

	//右耳三击
	key_val = user_key_honor_triple_val_to_key_val(nv_userdata_get_right_triple());
	TRACE(0, "user_key_honor_params_load default right triple:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_TRIPLECLICK_EVENT].key_val |= key_val;

	//左耳持续长按
	key_val = user_key_honor_longpress_repeat_val_to_key_val(nv_userdata_get_left_longpress_repeat());
    TRACE(0, "user_key_honor_params_load default left longpress repeat:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[0].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;

	//右耳持续长按
	key_val = user_key_honor_longpress_repeat_val_to_key_val(nv_userdata_get_right_longpress_repeat());
    TRACE(0, "user_key_honor_params_load default right longpress repeat:%d", key_val);
	g_user_key_cfg.ear_mode[0].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
	g_user_key_cfg.ear_mode[1].ear_role[1].key_attr[KEY_EVENT_REPEAT_EVNET].key_val |= key_val;
}

static void user_key_default_func_load(void)
{
    osMutexWait((osMutexId)user_key_cfg_mutex, osWaitForever);

    g_user_key_cfg = g_user_key_default_cfg;

    osMutexRelease((osMutexId)user_key_cfg_mutex);
}

static void user_key_function_load_init(void)
{
    user_key_default_func_load();
    user_key_honor_params_load();
}

// 重置为默认按键参数
void user_key_reset_func(uint8_t tws_is_connected, uint8_t ear_side)
{
    osMutexWait((osMutexId)user_key_cfg_mutex, osWaitForever);

    if (tws_is_connected)
    {
        g_user_key_cfg.ear_mode[EAR_MODE_TWS] = g_user_key_default_cfg.ear_mode[EAR_MODE_TWS];
    }
    else
    {
        g_user_key_cfg.ear_mode[EAR_MODE_SINGLE].ear_role[ear_side] = g_user_key_default_cfg.ear_mode[EAR_MODE_SINGLE].ear_role[ear_side];
    }

    osMutexRelease((osMutexId)user_key_cfg_mutex);
}

const APP_KEY_HANDLE user_ibrt_key_cfg[] = {
    // {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOWN},"app_ibrt_service_test_key", app_play_touch_tone, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_TRIPLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGLONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_REPEAT},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},

    // {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOWN},"app_ibrt_service_test_key", app_play_touch_tone, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_TRIPLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGLONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_REPEAT},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
};

static void user_key_handle_registration(void)
{
    TRACE(0, "user_key_handle_registration");
    app_key_handle_clear();
    for (uint8_t i = 0; i < ARRAY_SIZE(user_ibrt_key_cfg); i++)
    {
        app_key_handle_registration(&user_ibrt_key_cfg[i]);
    }
}

void usr_key_func_init(void)
{
    TRACE(TR_LEVEL_DEBUG, "usr_key_func_init");
	user_key_handle_registration();
    user_key_function_load_init();
}

//app_key按键事件->user_key按键事件定义
key_event user_key_convert_event(uint8_t event)
{
    switch(event)
    {
        case APP_KEY_EVENT_CLICK:                return KEY_CLICK_EVENT;
        case APP_KEY_EVENT_DOUBLECLICK:          return KEY_DOUBLECLICK_EVENT;
        case APP_KEY_EVENT_TRIPLECLICK:          return KEY_TRIPLECLICK_EVENT;
        case APP_KEY_EVENT_ULTRACLICK:           return KEY_ULTRACLICK_EVENT;
        case APP_KEY_EVENT_RAMPAGECLICK:         return KEY_FIVECLICK_EVENT;
        case APP_KEY_EVENT_LONGPRESS:            return KEY_LONGPRESS_EVENT;
        case APP_KEY_EVENT_LONGLONGPRESS:        return KEY_LONGLONGPRESS_EVNET;
        case APP_KEY_EVENT_REPEAT:               return KEY_EVENT_REPEAT_EVNET;
        default:                                 return KEY_MAX_NUM_EVENT;
    }
}

uint32_t user_key_get_register_info(bool is_right_ear, bool is_tws_mode, key_event key_reg_event)
{
    osMutexWait((osMutexId)user_key_cfg_mutex, osWaitForever);

    user_key_funtion *user_key_event = NULL;
    u32  key_reg_info = 0;

    if (is_right_ear) {
        user_key_event = g_user_key_cfg.ear_mode[is_tws_mode].ear_role + 1;
    } else {
        user_key_event = g_user_key_cfg.ear_mode[is_tws_mode].ear_role;
    }

    for (uint8_t i = 0; i < KEY_MAX_NUM_EVENT; i++) {
        if ((uint8_t)key_reg_event == i) {
            key_reg_info = user_key_event->key_attr[i].key_val;
            break;
        }
    }

    osMutexRelease((osMutexId)user_key_cfg_mutex);

    return key_reg_info;
}

static int user_key_func_play_proc(uint32_t key_func_info)
{
    int ret = 0;
	POSSIBLY_UNUSED struct BT_DEVICE_T* a2dp_device = app_bt_get_device(app_bt_audio_get_curr_a2dp_device());
    uint8_t latency_state[1] = {0};
    uint32_t play_func = key_func_info & 0xf0ff;
    TRACE(0, "play_func:0x%08x", play_func);
    switch(play_func) {
        case KEY_PLAY_PAUSE:
        case (KEY_PLAY_PAUSE | KEY_FUNC_AVRCP_OFFSET)://0x00001002
        case (KEY_PLAY_PAUSE | KEY_FUNC_TRIPLE_AVRCP_OFFSET)://0x00006002
            if(a2dp_device && (a2dp_device->a2dp_play_pause_flag == 0)){
                a2dp_handleKey(AVRCP_KEY_PLAY);
            }else{
                a2dp_handleKey(AVRCP_KEY_PAUSE);
            }
            media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            break;
        case KEY_LAST_MUSIC://0x00000004
        case (KEY_LAST_MUSIC | KEY_FUNC_AVRCP_OFFSET)://0x00001004
        case (KEY_LAST_MUSIC | KEY_FUNC_TRIPLE_AVRCP_OFFSET)://0x00006004
            a2dp_handleKey(AVRCP_KEY_BACKWARD);
            media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            break;
        case KEY_NEXT_MUSIC:
        case (KEY_NEXT_MUSIC | KEY_FUNC_AVRCP_OFFSET):
        case (KEY_NEXT_MUSIC | KEY_FUNC_TRIPLE_AVRCP_OFFSET)://0x00000008
            a2dp_handleKey(AVRCP_KEY_FORWARD);
            media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            break;
        case KEY_VOLUME_DOWN://0x00000040
			TRACE(0, "KEY_VOLUME_DOWN!");
            user_ibrt_struct.first_down_play_prompt++;
			app_audio_control_streaming_volume_down();
            if(user_ibrt_struct.first_down_play_prompt == 1)
            {
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
			break;
        case KEY_VOLUME_UP://0x00000080
			TRACE(0, "KEY_VOLUME_UP!");
            user_ibrt_struct.first_down_play_prompt++;
			app_audio_control_streaming_volume_up();
            if(user_ibrt_struct.first_down_play_prompt == 1)
            {
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
			break;
        case KEY_MUSIC_GAME://0x00004000
		case (KEY_MUSIC_GAME | KEY_FUNC_LOW_LATENCY_OFFSET)://0x00005000
        case (KEY_MUSIC_GAME | KEY_FUNC_TRIPLE_LOW_LATENCY_OFFSET)://0x00006000
            if(app_tws_ibrt_tws_link_connected() && (!is_bt_in_box()))
            {
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
                if(user_ibrt_struct.music_or_game == MUSIC_MODE){
                    latency_state[0] = 1;
                    app_key_latency_send(latency_state, 1);
                    ble_cmd_rsp.latency_flag = 1;
                    user_switch_game_mode();
                }else if(user_ibrt_struct.music_or_game == GAME_MODE){
                    latency_state[0] = 0;
                    app_key_latency_send(latency_state, 1);
                    ble_cmd_rsp.latency_flag = 0;
                    user_switch_normal_mode();
                }
            }
            break;
        default:
            TRACE(0, "PLAY FUNC NOT FOUND!");
            ret = -1;
            break;
    }

    return ret;
}

static void user_key_func_call_change_volume(u32 key_func_info)
{
    TRACE(0, "user_key_func_call_change_volume:0x%08x", key_func_info);
    switch(key_func_info)
    {
        case KEY_VOLUME_DOWN://0x00000040
			TRACE(0, "KEY_VOLUME_DOWN!");
			app_audio_control_streaming_volume_down();
            user_ibrt_struct.first_down_play_prompt++;
            if(user_ibrt_struct.first_down_play_prompt == 1)
            {
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
			break;
        case KEY_VOLUME_UP://0x00000080
			TRACE(0, "KEY_VOLUME_UP!");
			app_audio_control_streaming_volume_up();
            user_ibrt_struct.first_down_play_prompt++;
            if(user_ibrt_struct.first_down_play_prompt == 1)
            {
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
			break;
        default: break;
    }
}

static void user_key_func_call_proc(HFCALL_MACHINE_ENUM hfcall_machine, u32 key_func_info)
{
	TRACE(0, "call play_func:0x%08x call_state[%d]", key_func_info, hfcall_machine);
    user_key_func_call_change_volume(key_func_info);
    switch(hfcall_machine)
    {
        case HFCALL_MACHINE_CURRENT_INCOMMING:
        case HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_IDLE:
            if (key_func_info & KEY_RESIST_ANSWER) {
                hfp_handle_key(HFP_KEY_HANGUP_CALL);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            } else if (key_func_info & KEY_ANSWER) {
                hfp_handle_key(HFP_KEY_ANSWER_CALL);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
            break;
        case HFCALL_MACHINE_CURRENT_OUTGOING:
        case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_IDLE:
            if (key_func_info & KEY_DIAL_HUNG_UP) {
                hfp_handle_key(HFP_KEY_HANGUP_CALL);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
            break;
        case HFCALL_MACHINE_CURRENT_CALLING:
        case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_IDLE:
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_IDLE:
        case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
			if (key_func_info & KEY_HUNG_UP) {
                hfp_handle_key(HFP_KEY_HANGUP_CALL);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            } else if (key_func_info & KEY_3WAY_CALLING_SWITCH_OVER) {
                hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
            break;
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
        case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING_ANOTHER_IDLE:
            if (key_func_info & KEY_3WAY_INCALLING_RESERVE_ANSWER) {
                hfp_handle_key(HFP_KEY_THREEWAY_HOLD_AND_ANSWER);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            } else if (key_func_info & KEY_3WAY_INCALLING_RESERVE_HUNG_UP) {
                hfp_handle_key(HFP_KEY_THREEWAY_HOLD_REL_INCOMING);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            } else if (key_func_info & KEY_3WAY_INCALLING_HUNGUP_ANSWER) {
                hfp_handle_key(HFP_KEY_THREEWAY_HANGUP_AND_ANSWER);
                media_PlayAudio(AUD_ID_BT_TOUCH, 0);
            }
            break;
        default:
            break;
    }
}

static void user_key_func_voice_proc(void)
{
    HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();

    TRACE(0, "hfcall_machine:%d---open_siri_flag:%d", hfcall_machine, open_siri_flag);

    if(hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE 
        || hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE
        || hfcall_machine == HFCALL_MACHINE_NUM)
    {
        app_ibrt_if_enable_hfp_voice_assistant(true);
        open_siri_flag = 1;
    }
}

void user_key_func_proc(bool is_right_ear, key_event key_reg_event, uint32_t key_func_info)
{
    int ret = -1;
    HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();
    TRACE(0,"%s enter...hfcall_machine %d, key_func_info 0x%08x",__func__, hfcall_machine, key_func_info);

    if(hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE || hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE || hfcall_machine == HFCALL_MACHINE_NUM)
    {
		ret = user_key_func_play_proc(key_func_info); //音乐场景
		if ((ret != 0) && (key_func_info & KEY_VOICE_ASSIST))
		{
			user_key_func_voice_proc(); //语音助手
		}
    }
    else
    {
        user_key_func_call_proc(hfcall_machine, key_func_info); //通话场景
    }
}


#endif
