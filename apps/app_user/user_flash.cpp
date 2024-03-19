#ifdef CUSTOM_UI_RECORD
#include <stdint.h>
#include <string.h>

#include "user_flash.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_sleep.h"
#include "pmu.h"
#include "hal_norflash.h"
#include "norflash_api.h"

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

static void app_battery_user_data_init(void)
{
	memcpy(&charging_info,&(user_flash_externsion.ui_data.battery_store),sizeof(battery_info_s));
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

void user_flash_init(void)
{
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
	if(!res)
	{
		app_battery_user_data_init();
		// app_ota_reboot_data_default();

#ifdef MOD_USER_CRASH_REBOOT
		app_reboot_user_data_init();
#endif
	}
	TRACE(1,"[USER][USER_FLASH]----->user_flash_data_printf start!!!!");
	DUMP8("%02x ",(uint8_t *)&user_flash_externsion, 100);
	TRACE(1,"[USER][USER_FLASH] ----->user_flash_data_printf end!!!!");
}

bool user_flash_get(void)
{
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

void user_flash_flush(void)
{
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

void user_flash_data_update(bool force_flash)
{
	TRACE(1,"[USER][USER_FLASH] %s force_flash[%d] ",__func__,force_flash);
	if(force_flash)
	{
		app_battery_user_data_write();
#ifdef MOD_USER_CRASH_REBOOT
		app_reboot_user_data_write();
#endif
		user_flash_flush();
	}
	else
	{
		if(user_flash_externsion_config.need_update)
		{
			app_battery_user_data_write();
#ifdef MOD_USER_CRASH_REBOOT
			app_reboot_user_data_write();
#endif
			user_flash_flush();
		}
	}
}

void app_ota_reboot_data_default(void)
{
	TRACE(0, "app_ota_reboot_data_default");
	uint32_t lock;
	lock = int_lock_global();
	user_flash_externsion.ui_data.user_ota_reboot = 0;
	int_unlock_global(lock);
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
	TRACE(1,"app_ota_reboot_set:%d",user_flash_externsion.ui_data.user_ota_reboot);
	return true;
}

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

#endif
