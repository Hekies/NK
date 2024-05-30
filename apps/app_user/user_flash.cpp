#ifdef CUSTOM_UI_RECORD
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "user_flash.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_sleep.h"
#include "pmu.h"
#include "hal_norflash.h"
#include "norflash_api.h"
#include "creative_app.h"
#include "iir_process.h"
#include "crc16_c.h"

#define APP_USER_FLASH_TRACE(s,...) TRACE(s, ##__VA_ARGS__)

typedef struct
{
    bool need_update;
}user_flash_struct;

user_flash_struct user_flash_externsion_config;

extern uint32_t __user_ui_start[];
extern uint32_t __user_ui_end[];

extern IIR_CFG_T audio_eq_hw_dac_iir_cfg;

user_flash_ui user_flash_externsion;

void app_ota_reboot_data_default(void)
{
	// APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_ota_reboot_data_default");
	user_flash_externsion.ui_data.user_ota_reboot = false;
}

uint8_t app_get_user_ota_reboot(void)
{
	return user_flash_externsion.ui_data.user_ota_reboot;
}

bool app_ota_reboot_set(uint8_t reboot)
{
	uint32_t lock;
	lock = int_lock_global();
	user_flash_externsion.ui_data.user_ota_reboot = reboot;
	int_unlock_global(lock);
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG,"app_ota_reboot_set:%d",user_flash_externsion.ui_data.user_ota_reboot);
	return true;
}

void app_user_creative_low_latency_set(uint8_t game_or_music)
{
	user_flash_externsion.ui_data.user_app_creative_low_latency = game_or_music;
}

uint8_t app_user_creative_low_latency_get(void)
{
	return user_flash_externsion.ui_data.user_app_creative_low_latency;
}

void app_user_creative_low_latency_default(void)
{
	user_flash_externsion.ui_data.user_app_creative_low_latency = MUSIC_MODE;
}

void app_user_creative_prompt_set(uint8_t onoff)
{
	user_flash_externsion.ui_data.user_app_creative_prompt = onoff;
}

uint8_t app_user_creative_prompt_get(void)
{
	return user_flash_externsion.ui_data.user_app_creative_prompt;
}

void app_user_creative_prompt_default(void)
{
	user_flash_externsion.ui_data.user_app_creative_prompt = true;
}

void app_user_flash_set_peer_tws_address(uint8_t *bt_mac_addr)
{
    memcpy(user_flash_externsion.ui_data.peer_tws_address, bt_mac_addr, 6);
	DUMP8("%02x ", user_flash_externsion.ui_data.peer_tws_address, 6);
}

void app_user_flash_get_peer_tws_address(uint8_t *bt_mac_addr)
{
	memcpy(bt_mac_addr, user_flash_externsion.ui_data.peer_tws_address, 6);
}

bool app_user_flash_if_peer_tws_address_valid(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_user_flash_if_peer_tws_address_valid");
    uint8_t btAddr[6] = {0};
    app_user_flash_get_peer_tws_address(btAddr);
	DUMP8("%02x ",(uint8_t *)&btAddr, 6);
    if(0x00 == btAddr[0] && 0x00 == btAddr[1] && 0x00 == btAddr[2] &&
		0x00 == btAddr[3] && 0x00 == btAddr[4] && 0x00 == btAddr[5])
    {
		APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_user_flash_if_peer_tws_address_invalid 0xff");
		return false;
    }
       
    if(0xff == btAddr[0] && 0xff == btAddr[1] && 0xff == btAddr[2] &&
		0xff == btAddr[3] && 0xff == btAddr[4] && 0xff == btAddr[5])
    {
		APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_user_flash_if_peer_tws_address_invalid 0x00");
		return false;
    }

    return true;
}

void app_user_creative_reboot_set(uint8_t reboot)
{
	user_flash_externsion.ui_data.user_app_creative_reboot = reboot;
}

uint8_t app_user_creative_reboot_get(void)
{
	return user_flash_externsion.ui_data.user_app_creative_reboot;
}

void app_user_creative_reboot_default(void)
{
	user_flash_externsion.ui_data.user_app_creative_reboot = false;
}

static void app_battery_user_data_default(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_battery_user_data_default");
	user_flash_externsion.ui_data.battery_store.charge_level_run = 0xff;
	user_flash_externsion.ui_data.battery_store.battery_report_level = 0x0a;
	user_flash_externsion.ui_data.battery_store.discharging_level = 0x0a;
	user_flash_externsion.ui_data.battery_store.charging_level = 0x0a;
	memcpy(&charging_info, &(user_flash_externsion.ui_data.battery_store), sizeof(battery_info_s));
	DUMP8("%02x ", &(user_flash_externsion.ui_data.battery_store), sizeof(battery_info_s));
}

static bool app_battery_user_data_write(void)
{
	uint32_t lock;
	lock = int_lock_global();
	memcpy(&(user_flash_externsion.ui_data.battery_store), &charging_info ,sizeof(battery_info_s));
	user_flash_externsion_config.need_update = true;
	int_unlock_global(lock);
	return true;
}

void app_keyinfo_user_data_default(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "rewrite default key data");
	//创新app默认数据DateValid
	user_flash_externsion.ui_data.left_double = WEARSDK_DOUBLE_PLAY_PAUSE;
	user_flash_externsion.ui_data.right_double = WEARSDK_DOUBLE_PLAY_PAUSE;
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s LB=%d RB=%d", __func__, user_flash_externsion.ui_data.left_double, user_flash_externsion.ui_data.right_double);

	user_flash_externsion.ui_data.left_triple = WEARSDK_TRIPLE_VOICE;
	user_flash_externsion.ui_data.right_triple = WEARSDK_TRIPLE_NEXT_SONG;
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s LT=%d RT=%d", __func__, user_flash_externsion.ui_data.left_triple, user_flash_externsion.ui_data.right_triple);

	user_flash_externsion.ui_data.left_longpress_repeat = WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN;
	user_flash_externsion.ui_data.right_longpress_repeat = WEARSDK_LONGPRESS_REPEAT_VOLUME_UP;
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s LL=%d RL=%d", __func__, user_flash_externsion.ui_data.left_longpress_repeat, user_flash_externsion.ui_data.right_longpress_repeat);

	if(user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_PLAY_PAUSE 
		&& user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_VOICE 
		&& user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_NEXT_SONG 
		&& user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_BACK_SONG
		&& user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_GAME_NOMAL
		&& user_flash_externsion.ui_data.left_double != WEARSDK_DOUBLE_NONE)
	{
		user_flash_externsion.ui_data.left_double = WEARSDK_DOUBLE_PLAY_PAUSE;
	}

	if(user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_PLAY_PAUSE 
		&& user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_VOICE 
		&& user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_NEXT_SONG 
		&& user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_BACK_SONG
		&& user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_GAME_NOMAL
		&& user_flash_externsion.ui_data.right_double != WEARSDK_DOUBLE_NONE)
	{
		user_flash_externsion.ui_data.right_double = WEARSDK_DOUBLE_PLAY_PAUSE;
	}

	if(user_flash_externsion.ui_data.left_triple != WEARSDK_TRIPLE_GAME_NOMAL 
		&& user_flash_externsion.ui_data.left_triple != WEARSDK_TRIPLE_NONE 
		&& user_flash_externsion.ui_data.left_triple != WEARSDK_TRIPLE_NEXT_SONG 
		&& user_flash_externsion.ui_data.left_triple != WEARSDK_TRIPLE_BACK_SONG
		&& user_flash_externsion.ui_data.left_triple != WEARSDK_TRIPLE_VOICE)
	{
		user_flash_externsion.ui_data.left_triple = WEARSDK_TRIPLE_VOICE;
	}

	if(user_flash_externsion.ui_data.right_triple != WEARSDK_TRIPLE_GAME_NOMAL 
		&& user_flash_externsion.ui_data.right_triple != WEARSDK_TRIPLE_NONE 
		&& user_flash_externsion.ui_data.right_triple != WEARSDK_TRIPLE_BACK_SONG 
		&& user_flash_externsion.ui_data.right_triple != WEARSDK_TRIPLE_NEXT_SONG
		&& user_flash_externsion.ui_data.right_triple != WEARSDK_TRIPLE_VOICE)
	{
		user_flash_externsion.ui_data.right_triple = WEARSDK_TRIPLE_NEXT_SONG;
	}

	if(user_flash_externsion.ui_data.left_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN 
		&& user_flash_externsion.ui_data.left_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_VOLUME_UP 
		&& user_flash_externsion.ui_data.left_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_NONE)
	{
		user_flash_externsion.ui_data.left_longpress_repeat = WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN;	//默认调低音量
	}

	if(user_flash_externsion.ui_data.right_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_VOLUME_DOWN 
		&& user_flash_externsion.ui_data.right_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_VOLUME_UP 
		&& user_flash_externsion.ui_data.right_longpress_repeat != WEARSDK_LONGPRESS_REPEAT_NONE)
	{
		user_flash_externsion.ui_data.right_longpress_repeat = WEARSDK_LONGPRESS_REPEAT_VOLUME_UP; //默认调高音量
	}
}

void app_eq_user_data_default(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_eq_user_data_default");
	float fc_num[10] = {31.0, 62.0, 125.0, 250.0, 500.0, 1000.0, 2000.0, 4000.0, 8000.0, 16000.0};
	user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].gain0 = 0;
	user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].gain1 = 0;
	user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].num = 10;
	for(uint8_t i = 0; i < 10; i++)
	{
		user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].param[i].fc = fc_num[i];
		user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].param[i].gain = 0;
		user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].param[i].Q = 0;
		user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save[0].param[i].type = IIR_TYPE_PEAK;
	}
}

void app_eq_user_graphic_equalizer_state_set(uint8_t onoff)
{
	user_flash_externsion.ui_data.eq_hw_state = onoff;
}

uint8_t app_eq_user_graphic_equalizer_state_get(void)
{
	return user_flash_externsion.ui_data.eq_hw_state;
}

static void app_eq_user_graphic_equalizer_state_default(void)
{
	TRACE(TR_LEVEL_DEBUG, "app_eq_user_graphic_equalizer_state_init");
	user_flash_externsion.ui_data.eq_hw_state = 0;
}

void app_eq_iir_cfg_user_data_set(IIR_CFG_T *cfg)
{
	// APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "app_eq_iir_cfg_user_data_set");
	memcpy(user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save, cfg, sizeof(IIR_CFG_T));
}

IIR_CFG_T *app_eq_iir_cfg_user_data_get(void)
{
	return user_flash_externsion.ui_data.audio_eq_hw_dac_iir_cfg_list_flash_save;
}

static void nv_userdata_flash_get(void)
{
	uint32_t lock;		
	enum NORFLASH_API_RET_T res;
	lock = int_lock_global();

	res = norflash_api_read(NORFLASH_API_MODULE_ID_USER_UI,
							(uint32_t)__user_ui_start,
							(uint8_t *)&user_flash_externsion,
							sizeof(user_flash_ui));
	int_unlock_global(lock);
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s res=%d DateValid=%d", __func__, res, user_flash_externsion.ui_data.DateValid);
	if(res == NORFLASH_API_OK)
	{
		if(user_flash_externsion.ui_data.DateValid != 0x01)
		{
			user_flash_externsion.ui_data.DateValid = 0x01;
			app_ota_reboot_data_default();
			app_user_creative_low_latency_default();
			app_user_creative_prompt_default();
			app_user_flash_if_peer_tws_address_valid();
			app_keyinfo_user_data_default();
			app_user_creative_reboot_default();
			app_eq_user_graphic_equalizer_state_default();
			app_eq_user_data_default();
			app_battery_user_data_default();
		}
	}
	DUMP8("%02x ", &user_flash_externsion, sizeof(user_flash_externsion));
}

void nv_userdata_init(void)
{
    enum NORFLASH_API_RET_T result;

    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;

    hal_norflash_get_size(HAL_FLASH_ID_0, NULL, &block_size, &sector_size, &page_size);

    result = norflash_api_register(NORFLASH_API_MODULE_ID_USER_UI,
									HAL_FLASH_ID_0,
									((uint32_t)__user_ui_start),
									(uint32_t)__user_ui_end - (uint32_t)__user_ui_start,
									block_size,
									sector_size,
									page_size,
									USER_UI_SECTION_SIZE,
									NULL);
	
	user_flash_externsion_config.need_update = false;
    ASSERT(result == NORFLASH_API_OK,"[USER][USER_FLASH]nv_userdata_init: module register failed! result = %d.",result);

	nv_userdata_flash_get();

	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG,"[USER][USER_FLASH]----->user_flash_data_printf start!!!!");
	DUMP8("%02x ", (uint8_t *)&user_flash_externsion, 100);
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG,"[USER][USER_FLASH] ----->user_flash_data_printf end!!!!");
}

void nv_userdata_flash_flush(void)
{
	uint32_t lock;
	enum NORFLASH_API_RET_T res1;
	enum NORFLASH_API_RET_T res2;
	
	lock = int_lock_global();
	pmu_flash_write_config();

	res1 = norflash_api_erase(NORFLASH_API_MODULE_ID_USER_UI, (uint32_t)__user_ui_start, USER_UI_SECTION_SIZE, false);
	res2 = norflash_api_write(NORFLASH_API_MODULE_ID_USER_UI, (uint32_t)__user_ui_start, (const uint8_t *)&user_flash_externsion, sizeof(user_flash_ui), false);
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "[USER][USER_FLASH] %s res1=%d ", __func__, res1);
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "[USER][USER_FLASH] %s res2=%d ", __func__, res2);

	DUMP8("%02x ", (uint8_t *)&user_flash_externsion, 100);

	pmu_flash_read_config();
	user_flash_externsion_config.need_update = false;
	int_unlock_global(lock);
}

void user_flash_data_update(bool force_flash)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "[USER][USER_FLASH] %s force_flash[%d] ", __func__, force_flash);
	if(force_flash)
	{
		app_battery_user_data_write();
		nv_userdata_flash_flush();
	}
	else
	{
		if(user_flash_externsion_config.need_update)
		{
			app_battery_user_data_write();
			nv_userdata_flash_flush();
		}
	}
}

void nv_userdata_reset(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "nv_userdata_reset");
	user_flash_externsion.ui_data.DateValid = 0x00;
}

void nv_userdata_set_update(bool need_update)
{
	user_flash_externsion_config.need_update = need_update;
}

uint32_t nv_userdata_get_left_double(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s 0x%08x", __func__, user_flash_externsion.ui_data.left_double);
	return user_flash_externsion.ui_data.left_double;
}

void nv_userdata_set_left_double(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s, key_val:0x%08x", __func__, index);
	user_flash_externsion.ui_data.left_double = index;
}

uint32_t nv_userdata_get_right_double(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s 0x%08x", __func__, user_flash_externsion.ui_data.right_double);
	return user_flash_externsion.ui_data.right_double;
}

void nv_userdata_set_right_double(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s, key_val:0x%08x", __func__, index);
	user_flash_externsion.ui_data.right_double = index;
}

uint32_t nv_userdata_get_left_triple(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s %d", __func__, user_flash_externsion.ui_data.left_triple);
	return user_flash_externsion.ui_data.left_triple;
}

void nv_userdata_set_left_triple(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s, mode: %d", __func__, index);
	user_flash_externsion.ui_data.left_triple = index;
}

uint32_t nv_userdata_get_right_triple(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s %d", __func__, user_flash_externsion.ui_data.right_triple);
	return user_flash_externsion.ui_data.right_triple;
}

void nv_userdata_set_right_triple(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "%s, mode: %d", __func__, index);
	user_flash_externsion.ui_data.right_triple = index;
}

void nv_userdata_set_left_longpress_repeat(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "nv_userdata_set_left_longpress_repeat index: %d", index);
	user_flash_externsion.ui_data.left_longpress_repeat = index;
}

uint8_t nv_userdata_get_left_longpress_repeat(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "nv_userdata_get_left_longpress_repeat index:0x%08x", user_flash_externsion.ui_data.left_longpress_repeat);
	return user_flash_externsion.ui_data.left_longpress_repeat;
}

void nv_userdata_set_right_longpress_repeat(uint32_t index)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "nv_userdata_set_right_longpress_repeat index: %d", index);
	user_flash_externsion.ui_data.right_longpress_repeat = index;
}

uint8_t nv_userdata_get_right_longpress_repeat(void)
{
	APP_USER_FLASH_TRACE(TR_LEVEL_DEBUG, "nv_userdata_get_right_longpress_repeat index:0x%08x", user_flash_externsion.ui_data.right_longpress_repeat);
	return user_flash_externsion.ui_data.right_longpress_repeat;
}
#endif
