#ifndef __USER_APPS_H__
#define __USER_APPS_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/******************************************************************************/

/******************************************************************************/
void user_app_init(void);
void user_app_exit(void);

void user_app_left_right_recog_init(void);
void app_ship_mode_timer_init(void);
void user_app_enter_shipmode(void);
void user_apps_process_timer_start(void);
void user_apps_process_timer_close(void);
void set_bt_drv_init_status(bool status);
bool get_bt_drv_init_status(void);
int app_ibrt_nvrecord_get_mobile_record(void);
void user_disconnected_all_mobile_link(void);
void user_clear_all_device_record(void);
void user_set_poweroff_led_indication(void);
void user_tws_connect_event(void);
void user_tws_sync_game_mode(void);
void user_shutdown_timer_init(void);
void user_set_ble_adv(bool enable);
/******************************************************************************/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif //_USER_APPS_H_

