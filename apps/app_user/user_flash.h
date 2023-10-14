#ifndef __USE_FLASH_H__
#define __USE_FLASH_H__
#ifdef CUSTOM_UI_RECORD
//#include "user_battery.h"

typedef struct
{
	unsigned char need_update_bt_name;
	char custom_bt_name[40];
	unsigned char custom_sensor_ratio;
	unsigned char custom_promt_tone_level;
	unsigned char custom_led_onff;
	unsigned char free_man_flag;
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


#ifdef SOUNDCORE_APP
#include "soundcore.h"
bool app_soundcore_user_data_write(appUserData_s *app_data_p);
appUserData_s *app_soundcore_user_data_read();
void app_soundcore_user_data_init(void);
#endif

#ifdef MOD_USER_FACTORY

#ifdef MOD_PAIR_IN_BOX
void app_factory_user_left_bt_addr_write(uint8_t* buffer,uint8_t length);
uint8_t* app_factory_user_left_bt_addr_read(void);
#endif

bool app_factory_user_data_write(void);
void app_factory_user_data_init(void);
#endif

#if 1//def MOD_USER_BATTERY
bool app_battery_user_data_write();
void app_battery_user_data_init(void);
#endif

#ifdef MOD_USER_CRASH_REBOOT
bool app_reboot_user_data_write(void);
void app_reboot_user_data_init(void);
#endif
#if CUSTOM_EDF
void app_edf_set_update_btname(uint8_t need_update_flag,char* name,uint8_t lenght);
void app_edf_set_sensor_ratio(uint8_t ratio);
void app_edf_set_env_gain(int8_t gain);
void app_edf_set_promt_tone_level(uint8_t level);
void app_edf_set_led_onff(uint8_t led_on_off);
void app_edf_set_wear_control(uint8_t wear_control);
char* app_edf_return_custom_bt_name();
void app_edf_user_data_init();

#endif
extern user_flash_ui user_flash_externsion;

void app_freeman_flag_set(uint8_t flag);
uint8_t app_freeman_flag_get();

#endif
#endif

