#ifndef __USE_FLASH_H__
#define __USE_FLASH_H__

#ifdef CUSTOM_UI_RECORD
#include "user_battery.h"
#include "tgt_hardware.h"
#include "iir_process.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef struct
{
	uint8_t DateValid;
	//ota 重启
	uint8_t user_ota_reboot;
	//EQ
	uint8_t eq_hw_state;
	//创新app上重置设备
	uint8_t user_app_creative_reboot;
	//创新app 低延迟
	uint8_t user_app_creative_low_latency;
	//创新app 音频提示
	uint8_t user_app_creative_prompt;

	//bt addr
	uint8_t peer_tws_address[6];

	/*********保存 creative app的设置********************/
	uint32_t left_double;	//保存app设置的左耳双击
	uint32_t right_double;  //保存app设置的右耳双击

	uint32_t left_triple;	//保存app设置的左耳三击
	uint32_t right_triple;  //保存app设置的右耳三击

	uint32_t left_longpress_repeat; //保存app设置的左耳持续长按
	uint32_t right_longpress_repeat; //保存app设置的右耳持续长按
	/**********************************************/

	battery_info_s battery_store;

	IIR_CFG_T audio_eq_hw_dac_iir_cfg_list_flash_save[EQ_HW_DAC_IIR_LIST_NUM]; //EQ配置
}user_record_ui;

typedef union
{
	user_record_ui ui_data;
}user_flash_ui;

extern user_flash_ui user_flash_externsion;

void nv_userdata_init(void);
void nv_userdata_flash_flush(void);
void user_flash_data_update(bool force_flash);
// void app_game_mode_user_data_write(bool game_mode);
// void app_game_mode_user_data_init();

void app_eq_iir_cfg_user_data_set(IIR_CFG_T *cfg);
IIR_CFG_T *app_eq_iir_cfg_user_data_get(void);

uint8_t app_get_user_ota_reboot(void);
bool app_ota_reboot_set(uint8_t reboot);

void nv_userdata_set_update(bool need_update);

void nv_userdata_reset(void);

uint32_t nv_userdata_get_left_double(void);
void nv_userdata_set_left_double(uint32_t index);

uint32_t nv_userdata_get_right_double(void);
void nv_userdata_set_right_double(uint32_t index);

uint32_t nv_userdata_get_left_triple(void);
void nv_userdata_set_left_triple(uint32_t index);

uint32_t nv_userdata_get_right_triple(void);
void nv_userdata_set_right_triple(uint32_t index);

void nv_userdata_set_left_longpress_repeat(uint32_t index);
uint8_t nv_userdata_get_left_longpress_repeat(void);

void nv_userdata_set_right_longpress_repeat(uint32_t index);
uint8_t nv_userdata_get_right_longpress_repeat(void);

void app_user_flash_set_peer_tws_address(uint8_t *bt_mac_addr);
void app_user_flash_get_peer_tws_address(uint8_t *bt_mac_addr);
bool app_user_flash_if_peer_tws_address_valid(void);

extern user_flash_ui user_flash_externsion;

void app_keyinfo_user_data_default(void);
void app_eq_user_data_default(void);
void app_user_creative_prompt_default(void);
void app_user_creative_low_latency_default(void);

void app_user_creative_reboot_set(uint8_t reboot);
uint8_t app_user_creative_reboot_get(void);

void app_user_creative_low_latency_set(uint8_t game_or_music);
uint8_t app_user_creative_low_latency_get(void);

void app_user_creative_prompt_set(uint8_t onoff);
uint8_t app_user_creative_prompt_get(void);

void app_eq_user_graphic_equalizer_state_set(uint8_t onoff);
uint8_t app_eq_user_graphic_equalizer_state_get(void);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
#endif

