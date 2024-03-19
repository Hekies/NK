#ifndef __USE_FLASH_H__
#define __USE_FLASH_H__
#ifdef CUSTOM_UI_RECORD
#include "user_battery.h"

typedef struct
{
	// unsigned char need_update_bt_name;
	// char custom_bt_name[40];
	// unsigned char custom_sensor_ratio;
	// unsigned char custom_promt_tone_level;
	// unsigned char custom_led_onff;
	// unsigned char free_man_flag;
	uint8_t user_ota_reboot;
	battery_info_s battery_store;
}user_record_ui;

typedef union
{
	user_record_ui ui_data;
}user_flash_ui ;

#include "stdio.h"
void user_flash_init(void);
bool user_flash_get(void);
void user_flash_flush(void);
void user_flash_data_flush(uint8_t *write,uint8_t offset,int len);
void user_flash_data_printf(uint8_t offset,int len);
void user_flash_data_update(bool force_flash);
void app_game_mode_user_data_write(bool game_mode);
void app_game_mode_user_data_init();
uint8_t app_get_user_ota_reboot(void);
bool app_ota_reboot_set(uint8_t reboot);

#ifdef MOD_USER_CRASH_REBOOT
bool app_reboot_user_data_write(void);
void app_reboot_user_data_init(void);
#endif
extern user_flash_ui user_flash_externsion;

#endif
#endif

