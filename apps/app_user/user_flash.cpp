#ifdef CUSTOM_UI_RECORD
#include "user_flash.h"
//#include "user_apps.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include <string.h>
#include "hal_trace.h"
#include "hal_sleep.h"
#include "pmu.h"
#include "hal_norflash.h"
#include "norflash_api.h"


//#define USER_FLASH_UI_SIZE 0x400
typedef enum
{
    FLASH_STATE_IDLE,
    FLASH_STATE_ERASING,
    FLASH_STATE_ERASED,
    FLASH_STATE_WRITTING,
    FLASH_STATE_WRITTEN,
    FLASH_STATE_DONE,
}FLASH_STATE;

typedef struct
{
    bool need_update;
    FLASH_STATE state;
    uint32_t written_size;
}user_flash_struct;

user_flash_struct user_flash_externsion_config;

extern uint32_t __user_ui_start[];
extern uint32_t __user_ui_end[];

user_flash_ui user_flash_externsion;
void app_freman_flag_init();

#if CUSTOM_EDF
void app_edf_set_update_btname(uint8_t need_update_flag,char* name,uint8_t lenght)
{
	user_flash_externsion.ui_data.need_update_bt_name = need_update_flag;
	memcpy(&user_flash_externsion.ui_data.custom_bt_name[0], name, lenght);
}

void app_edf_set_sensor_ratio(uint8_t ratio)
{
	user_ibrt_struct.sensor_ratio = ratio;
	user_flash_externsion.ui_data.custom_sensor_ratio = ratio;
}

void app_edf_set_env_gain(int8_t gain)
{
	user_ibrt_struct.custom_env_gain = gain;
	user_flash_externsion.ui_data.custom_env_gain = gain;
}

void app_edf_set_promt_tone_level(uint8_t level)
{
	user_ibrt_struct.promt_voice_level = level;
	user_flash_externsion.ui_data.custom_promt_tone_level = level;
}

void app_edf_set_led_onff(uint8_t led_on_off)
{
	user_ibrt_struct.custom_led_onff = led_on_off;
	user_flash_externsion.ui_data.custom_led_onff = led_on_off;

}

void app_edf_set_wear_control(uint8_t wear_control)
{
	user_ibrt_struct.custom_in_out_ear_control = wear_control;
	user_flash_externsion.ui_data.custom_in_out_ear_control = wear_control;
}

char* app_edf_return_custom_bt_name()
{
	return &user_flash_externsion.ui_data.custom_bt_name[0];

}
void app_edf_user_data_init()
{
	if(user_flash_externsion.ui_data.need_update_bt_name == 0xff)
	{
		TRACE(0,"[edf_flash_init] no need update bt name!");
		user_flash_externsion.ui_data.need_update_bt_name = 0;
	}

	if(user_flash_externsion.ui_data.custom_env_gain >9||user_flash_externsion.ui_data.custom_env_gain <3)
	{
		TRACE(0,"[edf_flash_init] reset env gain!");
		user_flash_externsion.ui_data.custom_env_gain = 6;
	}

	if(user_flash_externsion.ui_data.custom_promt_tone_level == 0xff)
	{
		TRACE(0,"[edf_flash_init] reset custom_promt_tone_level!");
		user_flash_externsion.ui_data.custom_promt_tone_level = 8;
	}

	if(user_flash_externsion.ui_data.custom_sensor_ratio == 0xff)
	{
		TRACE(0,"[edf_flash_init] reset custom_promt_tone_level!");
		user_flash_externsion.ui_data.custom_sensor_ratio = SENSOR_RATIO_DEFAULT;
	}

	if(user_flash_externsion.ui_data.custom_led_onff == 0xff)
	{
		TRACE(0,"[edf_flash_init] reset custom_led_onff!");
		user_flash_externsion.ui_data.custom_led_onff = 1;  //default enable led on
	}

	if(user_flash_externsion.ui_data.custom_in_out_ear_control == 0xff)
	{
		TRACE(0,"[edf_flash_init] reset custom_in_out_ear_control!");
		user_flash_externsion.ui_data.custom_in_out_ear_control = 2;  //default only make music pause after wear down
	}

	if(0x00 ==user_flash_externsion.ui_data.need_update_bt_name)
	{
		memset(user_flash_externsion.ui_data.custom_bt_name, 0x00, 40);
	}

	if(0xffff==user_flash_externsion.ui_data.edf_batt_mv)
		user_flash_externsion.ui_data.edf_batt_mv = 0;

	user_ibrt_struct.need_update_bt_name_flag = (bool)user_flash_externsion.ui_data.need_update_bt_name;
	user_ibrt_struct.custom_env_gain = user_flash_externsion.ui_data.custom_env_gain;
	user_ibrt_struct.promt_voice_level = user_flash_externsion.ui_data.custom_promt_tone_level;
	user_ibrt_struct.sensor_ratio = user_flash_externsion.ui_data.custom_sensor_ratio;
	user_ibrt_struct.custom_led_onff = (bool)user_flash_externsion.ui_data.custom_led_onff;
	user_ibrt_struct.custom_in_out_ear_control = user_flash_externsion.ui_data.custom_in_out_ear_control;
	user_ibrt_struct.app_local_battery = user_flash_externsion.ui_data.edf_batt_mv;
	TRACE(2,"%s ,gain=%d,batt=%d",__func__,user_ibrt_struct.custom_env_gain,user_ibrt_struct.app_local_battery);
}
#endif

void user_flash_init(void){
    enum NORFLASH_API_RET_T result;
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;

    hal_norflash_get_size(HAL_FLASH_ID_0,
                          NULL,
                          &block_size,
                          &sector_size,
                          &page_size);
    result = norflash_api_register(NORFLASH_API_MODULE_ID_USER_UI,
                     			  HAL_FLASH_ID_0,
                     			  ((uint32_t)__user_ui_start),
                                   (uint32_t)__user_ui_end - (uint32_t)__user_ui_start,
                                   block_size,
                                   sector_size,
                                   page_size,
                                   USER_UI_SECTION_SIZE,
                                   NULL);
	
	TRACE(1,"[USER][USER_FLASH]%s result=%d ",__func__,result);
	TRACE(1,"[USER][USER_FLASH]%s user_flash_externsion_size = 0x%X ",__func__,sizeof(user_flash_ui));
	user_flash_externsion_config.need_update = false;
    ASSERT(result == NORFLASH_API_OK,"[USER][USER_FLASH]user_flash_init: module register failed! result = %d.",result);

	bool res = user_flash_get();
	if(!res){
#ifdef SOUNDCORE_APP
		app_soundcore_user_data_init();
#endif

#ifdef MOD_USER_CRASH_REBOOT
		app_reboot_user_data_init();
#endif

#if CUSTOM_EDF
		app_edf_user_data_init();
#endif
		app_freman_flag_init();
	}
	TRACE(1,"[USER][USER_FLASH]----->user_flash_data_printf start!!!!");
	DUMP8("%02x ",(uint8_t *)&user_flash_externsion, 100);
	TRACE(1,"[USER][USER_FLASH] ----->user_flash_data_printf end!!!!");
}
 
bool user_flash_get(void){
	uint32_t lock;		
	enum NORFLASH_API_RET_T res;
	
	lock = int_lock_global();

	res = norflash_api_read(NORFLASH_API_MODULE_ID_USER_UI,
	 						(uint32_t)__user_ui_start,
	 						(uint8_t *)&user_flash_externsion,sizeof(user_flash_ui));
	 
	 int_unlock_global(lock);
	 
	 TRACE(1,"[USER][USER_FLASH]%s res=%d ",__func__,res);

	 return res;
}


void user_flash_flush(void){
	uint32_t lock;
	enum NORFLASH_API_RET_T res1;
	enum NORFLASH_API_RET_T res2;
	
	lock = int_lock_global();
	pmu_flash_write_config();

	res1 = norflash_api_erase(NORFLASH_API_MODULE_ID_USER_UI,
							 (uint32_t)__user_ui_start,
							 USER_UI_SECTION_SIZE, false);
	
	TRACE(1,"[USER][USER_FLASH] %s res1=%d ",__func__,res1);
	res2 = norflash_api_write(NORFLASH_API_MODULE_ID_USER_UI,
							 (uint32_t)__user_ui_start,
							 (const uint8_t *)&user_flash_externsion,sizeof(user_flash_ui), false);
	
	TRACE(1,"[USER][USER_FLASH] %s res2=%d ",__func__,res2);
	pmu_flash_read_config();
	user_flash_externsion_config.need_update = false;
	int_unlock_global(lock);
}


void user_flash_data_update(bool force_flash){
	TRACE(1,"[USER][USER_FLASH] %s force_flash[%d] ",__func__,force_flash);
	if(force_flash){
#ifdef SOUNDCORE_APP
		app_soundcore_user_data_write(&g_appUserData);
#endif
#if 0//def MOD_USER_FACTORY
		app_factory_user_data_write();
#endif
#if 1//def MOD_USER_BATTERY
		app_battery_user_data_write();
#endif
#ifdef MOD_USER_CRASH_REBOOT
		app_reboot_user_data_write();
#endif
		user_flash_flush();
	}
	else{
		if(user_flash_externsion_config.need_update){
#ifdef SOUNDCORE_APP
			app_soundcore_user_data_write(&g_appUserData);
#endif
#if 0//def MOD_USER_FACTORY
			app_factory_user_data_write();
#endif
#if 1//def MOD_USER_BATTERY
			app_battery_user_data_write();
#endif
#ifdef MOD_USER_CRASH_REBOOT
			app_reboot_user_data_write();
#endif
			user_flash_flush();
		}
	}
}

#ifdef SOUNDCORE_APP
bool app_soundcore_user_data_write(appUserData_s *app_data_p){
	uint32_t lock;
	if(app_data_p == NULL){
		return false;
	}
	lock = int_lock_global();
	memcpy(&(user_flash_externsion.ui_data.app_data) ,app_data_p ,sizeof(appUserData_s));
	user_flash_externsion_config.need_update = true;
	int_unlock_global(lock);
	return true;
}

appUserData_s *app_soundcore_user_data_read(){
	return &(user_flash_externsion.ui_data.app_data);
}

void app_soundcore_user_data_init(void){
	memcpy(&g_appUserData,&(user_flash_externsion.ui_data.app_data),sizeof(appUserData_s));
}
#endif


#ifdef MOD_USER_CRASH_REBOOT
bool app_reboot_user_data_write(void)
{
	uint32_t lock;
	lock = int_lock_global();
	memcpy(&(user_flash_externsion.ui_data.reboot_params),&g_user_reboot_status ,sizeof(user_reboot_status_s));
	user_flash_externsion_config.need_update = true;
	int_unlock_global(lock);
	return true;
}

void app_reboot_user_data_init(void)
{
	memcpy(&g_user_reboot_status,&(user_flash_externsion.ui_data.reboot_params),sizeof(user_reboot_status_s));	
}
#endif

void app_freman_flag_init()
{
	if(0x01 != user_flash_externsion.ui_data.free_man_flag )
	{
		user_flash_externsion.ui_data.free_man_flag = 0;
	}
}
void app_freeman_flag_set(uint8_t flag)
{
	user_flash_externsion.ui_data.free_man_flag = flag;
}
uint8_t app_freeman_flag_get()
{
	TRACE(0,"app_freeman_flag_get %d",user_flash_externsion.ui_data.free_man_flag);
	return user_flash_externsion.ui_data.free_man_flag;
}

#endif
