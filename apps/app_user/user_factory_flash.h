#ifndef __USE_FACTORY_FLASH_H__
#define __USE_FACTORY_FLASH_H__

#define SN_LENTH 18

typedef struct
{
	uint8_t SN[SN_LENTH];
}USER_FACTORY_DATA_T;

uint8_t* user_flash_set_sn_handle(uint8_t *payload);
uint8_t* user_flash_get_sn_handle(void);

#endif