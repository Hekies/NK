#ifndef __USER_BLE_H__
#define __USER_BLE_H__

#ifdef __cplusplus
extern "C" {
#endif

#define APP_STATE_BT_FEATURE_CONTROL_id 0
#define APP_STATE_HANDLE_FACTORY_RESET_id 1
#define APP_STATE_LATENCY_id 2
#define APP_STATE_HANDLE_BT_STATE_id 3
#define unen 0
#define Cnt_time 50


void user_ble_received_data_handle(uint8_t *data, uint16_t len);

void app_state_handle_stop(uint8_t timer_id);
void app_state_handle_start(uint8_t timer_id);
void app_state_set_handle(uint8_t timer_id, uint8_t enable, uint8_t period);
void user_state_start_time(void);
void user_state_stop_time(void);

void app_state_bt_feature_control_cb(void);
void app_state_factory_reset_cb(void);
void app_state_latency_cb(void);
void app_state_Set_BT_Sink_cb(void);

#ifdef __cplusplus
}
#endif

#endif