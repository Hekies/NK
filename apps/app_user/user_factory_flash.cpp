#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_sleep.h"
#include "pmu.h"
#include "hal_norflash.h"
#include "norflash_api.h"
#include "user_factory_flash.h"

USER_FACTORY_DATA_T factory_data;

extern uint32_t __user_factory_start[];
extern uint32_t __user_factory_end[];

void user_factory_data_read(USER_FACTORY_DATA_T *data)
{
    uint32_t lock;
    enum NORFLASH_API_RET_T res;
    lock = int_lock_global();

    res = norflash_api_read(NORFLASH_API_MODULE_ID_USER_FACTORY,
                            (uint32_t)__user_factory_start,
                            (uint8_t *)data,
                            sizeof(USER_FACTORY_DATA_T));
        
    int_unlock_global(lock);
    TRACE(1,"[USER][USER_FLASH] res=%d ", res);
}

void user_factory_data_write(USER_FACTORY_DATA_T *data)
{
    if (data == NULL) {
        return;
    }
    uint32_t lock;
    enum NORFLASH_API_RET_T res1;
    enum NORFLASH_API_RET_T res2; 
    lock = int_lock_global();
    res1 = norflash_api_erase(NORFLASH_API_MODULE_ID_USER_FACTORY,
                                (uint32_t)__user_factory_start,
                                USER_FACTORY_SECTION_SIZE,
                                false);
    TRACE(1,"[USER][USER_FLASH] %s res1=%d ", __func__, res1);

    res2 = norflash_api_write(NORFLASH_API_MODULE_ID_USER_FACTORY,
                                (uint32_t)__user_factory_start,
                                (const uint8_t *)data,
                                sizeof(USER_FACTORY_DATA_T),
                                false);
    TRACE(1,"[USER][USER_FLASH] %s res2=%d ", __func__, res2);
    int_unlock_global(lock);
}

void user_factory_flash_init(void)
{
    enum NORFLASH_API_RET_T result;
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;

    hal_norflash_get_size(HAL_FLASH_ID_0, NULL, &block_size, &sector_size, &page_size);

    result = norflash_api_register(NORFLASH_API_MODULE_ID_USER_FACTORY,
                                    HAL_FLASH_ID_0,
                                    ((uint32_t)__user_factory_start),
                                    (uint32_t)__user_factory_end - (uint32_t)__user_factory_start,
                                    block_size,
                                    sector_size,
                                    page_size,
                                    USER_FACTORY_SECTION_SIZE,
                                    NULL);
	
	TRACE(TR_LEVEL_DEBUG,"[USER_FACTORY_FLASH]%s result=%d, user_flash_size=0x%x",__func__,result,sizeof(factory_data));
    ASSERT(result == NORFLASH_API_OK,"[USER_FACTORY_FLASH]%s: module register failed! result = %d.",__func__,result);

    user_factory_data_read(&factory_data);

    DUMP8("%02x", factory_data.SN, SN_LENTH);
}

uint8_t* user_flash_set_sn_handle(uint8_t *payload)
{
    TRACE(0, "%s", __func__);
    user_factory_data_read(&factory_data);
    DUMP8("%02x", factory_data.SN, SN_LENTH);
    DUMP8("%02x", payload, SN_LENTH);
    if(payload != NULL)
    {
        memcpy(factory_data.SN, payload, SN_LENTH);
        user_factory_data_write(&factory_data);
    }
    user_factory_data_read(&factory_data);
    return factory_data.SN;
}

uint8_t* user_flash_get_sn_handle(void)
{
    TRACE(0, "%s", __func__);
    user_factory_data_read(&factory_data);
    DUMP8("%02x", factory_data.SN, SN_LENTH);
    return factory_data.SN;
}
