#include "stdio.h"
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "list.h"
#include "string.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_bootmode.h"
#include "hal_sleep.h"
#include "audioflinger.h"
#include "apps.h"
#include "app_thread.h"
#include "app_key.h"
#include "app_pwl.h"
#include "app_audio.h"
#include "app_utils.h"
#include "app_status_ind.h"
#include "btapp.h"
#include "app_bt.h"
#include "bt_if.h"
#include "app_battery.h"
#include "string.h"
#include "app_media_player.h"
#include "user_apps.h"
//#include "user_battery.h"
#include "app_ibrt_middleware.h"
//#include "ibrt_mgr.h"
#include "hal_norflash.h"
#include "cmsis.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "btapp.h"
#include "earbud_ux_api.h"
#include "app_ibrt_nvrecord.h"
#include "app_ibrt_customif_cmd.h"
#include "app_ble.h"
#ifdef JX_29506_BOX_FUNC
#include "user_box.h"
#endif

#ifdef CUSTOM_UI_RECORD
#include "user_flash.h"
#endif
#include "norflash_api.h"
#define LED_REFRESH_TIME_MS		(198)
#define APP_BATTERY_LOW_VOLTAGE_MV (3400)

#ifdef JX_29506_USER_APP_FUNC

#define ADDR_GPIO_CTRL_SIDE 1
#define FIRMWARE_REV		1

static void app_shipmode_handler(void const *param);
osTimerDef(APP_SHIP_MODE, app_shipmode_handler);
static osTimerId app_ship_mode_timer = NULL;

static void app_user_shutdown_handler(void const *param);
osTimerDef(APP_USER_SHUTDOWN, app_user_shutdown_handler);
static osTimerId app_shutdown_timer = NULL;

const struct HAL_IOMUX_PIN_FUNCTION_MAP app_left_right_recog = {
	HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};

const struct HAL_IOMUX_PIN_FUNCTION_MAP shipmode_ctrl_gpio = {
	HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE
};


#if FIRMWARE_REV
extern "C" void system_get_info(uint8_t *fw_rev_0, uint8_t *fw_rev_1,
    uint8_t *fw_rev_2, uint8_t *fw_rev_3);
#endif

static bool bt_drv_has_inited;
void set_bt_drv_init_status(bool status)
{
	bt_drv_has_inited = status;
}

bool get_bt_drv_init_status(void)
{
	return bt_drv_has_inited;
}


void user_app_left_right_recog_init(void)
{
	if (app_left_right_recog.pin != HAL_IOMUX_PIN_NUM)
    {	
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_left_right_recog, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_left_right_recog.pin, HAL_GPIO_DIR_IN, 1);
    }

#if ADDR_GPIO_CTRL_SIDE
    if(hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)app_left_right_recog.pin) == 1) {
		app_ibrt_middleware_set_side(EAR_SIDE_RIGHT);
		TRACE(0,"power_on_is_right!");
    }
    else{
		app_ibrt_middleware_set_side(EAR_SIDE_LEFT);
		TRACE(0,"power_on_is_left!");
    }
#else 
	if((bt_addr[0] % 2) == 0) {
		app_ibrt_middleware_set_side(EAR_SIDE_RIGHT);
        user_ibrt_struct.power_on_is_right = true;
		TRACE(0,"power_on_is_right!");
	}
	else if((bt_addr[0] % 2) == 1) {
		app_ibrt_middleware_set_side(EAR_SIDE_LEFT);
        user_ibrt_struct.power_on_is_right = false;
		TRACE(0,"power_on_is_left!");
	}
#endif
}


void user_app_init(void)
{
	memset(&user_ibrt_struct, 0, sizeof(user_ibrt_struct));
    user_ibrt_struct.is_peer_key = false;
	user_ibrt_struct.full_charger_flag = false;
	user_ibrt_struct.secp_license_check_flag = false;
	user_ibrt_struct.box_check_bt_status = INING_CHECKING;
	user_ibrt_struct.factory_set_NS9_flag = false;//default open NS9
	user_ibrt_struct.freeman_flag = false;
	user_ibrt_struct.earbud_need_enter_shipmode_flag = false;
	user_ibrt_struct.earbud_battery_pd_flag = false;
	user_ibrt_struct.music_or_game = MUSIC_MODE;
	user_ibrt_struct.datapath_link_flag = 0;
	user_ibrt_struct.manual_power_on_flag = false;
	user_ibrt_struct.first_down_play_prompt = 0;
	user_ibrt_struct.user_ntc_voltage_value = 0;
	//user_battery_charge_init();
	
	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_0 = {
		HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_0, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_0.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_1 = {
		HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_1, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_1.pin, HAL_GPIO_DIR_OUT, 0);

	
	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_2 = {
		HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_2, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_2.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_3 = {
		HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_3, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_3.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_4 = {
		HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_4, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_4.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_05 = {
		HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_05, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_05.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_5 = {
		HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_5, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_5.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_7 = {
		HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_7, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_7.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_77 = {
		HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_77, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_77.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_8 = {
		HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_8, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_8.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_9 = {
		HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_9, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_9.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_10 = {
		HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_10, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_10.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_15d = {
		HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_15d, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_15d.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_11 = {
		HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_11, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_11.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_12 = {
		HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_12, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_12.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_14 = {
		HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_14, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_14.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_15 = {
		HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_15, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_15.pin, HAL_GPIO_DIR_OUT, 0);

	const struct HAL_IOMUX_PIN_FUNCTION_MAP PGIO_OUT_16 = {
		HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
	};
	hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&PGIO_OUT_16, 1);
	hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)PGIO_OUT_16.pin, HAL_GPIO_DIR_OUT, 0);

#ifdef CUSTOM_UI_RECORD
	nv_userdata_init();
#endif
    set_bt_drv_init_status(false);
}

void user_app_exit(void)
{
}

/******************************************************************/
void user_app_enter_shipmode(void)
{
	TRACE(0,"user_app_enter_shipmode ---->enter...");
    if (shipmode_ctrl_gpio.pin != HAL_IOMUX_PIN_NUM)
    {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&shipmode_ctrl_gpio, 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)shipmode_ctrl_gpio.pin, HAL_GPIO_DIR_OUT, 1);
		osDelay(250);
	}
}

void user_app_sync_enter_shipmode(void)
{
	if(app_tws_ibrt_tws_link_connected())
	{
		TRACE(0, "user_app_sync_enter_shipmode");
		uint8_t p_buff[1] = {0x0};
		p_buff[0] = 0x01;
		app_ibrt_customif_action_status_send(p_buff, SYNC_ENTER_SHIP_MODE);
	}
}

static void app_shipmode_handler(void const *param)
{
	user_app_enter_shipmode();
}

void app_ship_mode_timer_init(void)
{
	if(app_ship_mode_timer == NULL)
	{
		app_ship_mode_timer = osTimerCreate(osTimer(APP_SHIP_MODE), osTimerOnce, NULL);
		if(app_ship_mode_timer != NULL)
		{
			user_ibrt_struct.earbud_need_enter_shipmode_flag = true;
			TRACE(0, "[app_ship_mode_timer_init]:%d", user_get_battery_currvolt());
			if(user_get_battery_currvolt() <= 3200)//低电关机，船运定时器3s
			{
				osTimerStop(app_ship_mode_timer);
				osTimerStart(app_ship_mode_timer, 3000);
			}
			else
			{
				osTimerStop(app_ship_mode_timer);
				osTimerStart(app_ship_mode_timer, 1500);
			}
		}
	}
}

static void app_user_shutdown_handler(void const *param)
{
	app_shutdown();
}

void user_shutdown_timer_init(void)
{
	if(app_shutdown_timer == NULL)
	{
		app_shutdown_timer = osTimerCreate(osTimer(APP_USER_SHUTDOWN), osTimerOnce, NULL);
		{
			if(app_shutdown_timer != NULL)
			{
				user_ibrt_struct.earbud_need_enter_shipmode_flag = true;
				osTimerStop(app_shutdown_timer);
				osTimerStart(app_shutdown_timer, 1500);
			}
		}
	}
}
/******************************************************************/

void user_play_battery_low_tone(void)
{
	static uint32_t T300s_count = 0;
	uint16_t currvolt = user_get_battery_currvolt();
	T300s_count++;
	if(currvolt < 3730 && T300s_count % 3000 == 0)
	{
		media_PlayAudio(AUD_ID_BT_BAT_LOW, 0);
		T300s_count = 0;
	}
}

void user_set_poweroff_led_indication(void)
{
	if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
	{
		app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
	}
}

int app_ibrt_nvrecord_get_mobile_record(void)
{
	btif_device_record_t record = {0};
    int paired_dev_count = nv_record_get_paired_dev_count();
	int mobile_record_cnt = 0;
	
	TRACE(0,"%s-->paired_dev_count[%d]!!!", __func__, paired_dev_count);
    for(int i = paired_dev_count - 1; i >= 0; --i)
    {
        nv_record_enum_dev_records(i, &record);
		DUMP8("%02x ",record.bdAddr.address, 6);
        if(MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr(&record.bdAddr))
        {
        	mobile_record_cnt++;
        }
    }
	return mobile_record_cnt;
}

void user_disconnected_all_mobile_link(void)
{
	struct BT_DEVICE_T *curr_device = NULL;
	for (int i = 0; i < BT_DEVICE_NUM; ++i)
	{
		curr_device = app_bt_get_device(i);
		if (curr_device->acl_is_connected)
		{
			app_tws_ibrt_disconnect_connection(btif_me_get_remote_device_by_handle(curr_device->acl_conn_hdl));
		}
	}
}

void user_clear_all_device_record(void)
{
	user_disconnected_all_mobile_link();
	nv_record_flash_flush();
	app_ibrt_nvrecord_delete_all_bt_pairing_record();
}

void user_check_led_status(void)
{
	ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();
	ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
	HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();
	enum APP_BATTERY_STATUS_T app_battery_measure_status;

	// TRACE(0, "user_check_led_status TWS IS:%d", app_tws_ibrt_tws_link_connected());
	// TRACE(0, "user_check_led_status role:%d", app_ibrt_if_is_ui_master());
	// TRACE(0, "user_check_led_status app_tws_ibrt_mobile_link_connected:%d", app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr));
	// TRACE(0, "user_check_led_status [access_mode]:%d", p_ibrt_ctrl->access_mode);
	// TRACE(0, "user_check_led_status %d", app_status_indication_get());
	// TRACE(0, "user_check_led_status [open_box_recconnect_flag]%d", user_ibrt_struct.open_box_recconnect_flag);

	app_battery_get_info(NULL, NULL, &app_battery_measure_status);

	// TRACE(0, "user_check_led_status [user_box_get_box_action]:%d", user_box_get_box_action());

	//低电且放电状态
	// if(user_get_battery_currvolt() < APP_BATTERY_LOW_VOLTAGE_MV && app_battery_measure_status == APP_BATTERY_STATUS_NORMAL)
	// {
	// 	if(user_box_get_box_action() != CLOSE_BOX_ACTION)
	// 	{
	// 		TRACE(0, "box not closed");
	// 		if(app_status_indication_get() != APP_STATUS_INDICATION_CHARGENEED)
	// 		{
	// 			TRACE(0, "[bat_low]led_blink");
	// 			app_status_indication_set(APP_STATUS_INDICATION_CHARGENEED);
	// 			goto exit;
	// 		}
	// 	}
	// }

	if(app_tws_ibrt_tws_link_connected())
	{
		if(app_ibrt_if_is_ui_master())
		{
			//连接手机
			if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
			{
				// if(hfcall_machine == HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_IDLE
				// 	|| hfcall_machine == HFCALL_MACHINE_CURRENT_3WAY_INCOMMING_ANOTHER_IDLE)
				// {
				// 	if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
				// 	{
				// 		TRACE(0, "handle_incoming_call led_status");
				// 		if(app_status_indication_get() != APP_STATUS_INDICATION_INCOMINGCALL)
				// 		{
				// 			user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_INCOMINGCALL;
				// 			app_ibrt_customif_led_status_send(NULL, 0);
				// 			app_status_indication_set(APP_STATUS_INDICATION_INCOMINGCALL);
				// 		}
				// 	}
				// }
				// else
				// {
				// 	if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
				// 	{
				// 		if(hfcall_machine == HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_IDLE
				// 			|| hfcall_machine == HFCALL_MACHINE_NUM
				// 			|| hfcall_machine == HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_IDLE
				// 			|| hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
				// 		{
				// 			TRACE(0, "handle_not_incoming_call");
				// 			if(app_status_indication_get() != APP_STATUS_INDICATION_CONNECTED)
				// 			{
				// 				user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_CONNECTED;
				// 				app_ibrt_customif_led_status_send(NULL, 0);
				// 				app_status_indication_set(APP_STATUS_INDICATION_CONNECTED);
				// 			}
				// 		}
				// 	}
				// }
			}
			//未连接手机
			else
			{
				TRACE(0, "not connected phone [access_mode]:%d", p_ibrt_ctrl->access_mode);
				if(p_ibrt_ctrl->access_mode == BTIF_BAM_GENERAL_ACCESSIBLE)
				{
					TRACE(0, "[master]tws con, ag pairing");
					user_ibrt_struct.open_box_recconnect_flag = false;
					if(user_ibrt_struct.earbud_need_enter_shipmode_flag == true)
					{
						goto exit;
					}
					if(user_box_get_box_action() == CLOSE_BOX_ACTION)
					{
						TRACE(0, "box closed, led off");
						if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
						{
							user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_POWEROFF;
							app_ibrt_customif_led_status_send(NULL, 0);
							app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
						}
					}
					else
					{
						TRACE(0, "box not closed!!!");
						if(app_status_indication_get() != APP_STATUS_INDICATION_BOTHSCAN)
						{
							user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_BOTHSCAN;
							app_ibrt_customif_led_status_send(NULL, 0);
							app_status_indication_set(APP_STATUS_INDICATION_BOTHSCAN);
						}
					}
				}
				else
				{
					//前提条件：正常电量；耳机已经在配对状态，灯效为配对灯，入盒关盖
					// if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
					{
						if(user_box_get_box_action() == CLOSE_BOX_ACTION)
						{
							// TRACE(0, "box close, bat not low");
							if(p_ibrt_ctrl->access_mode != BTIF_BAM_GENERAL_ACCESSIBLE)
							{
								if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
								{
									user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_POWEROFF;
									app_ibrt_customif_led_status_send(NULL, 0);
									app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
								}
							}
						}
					}
					if(!user_ibrt_struct.open_box_recconnect_flag)
					{
						TRACE(0, "[master]open box, enter here???");
						if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
						{
							user_ibrt_struct.current_led_status = APP_STATUS_INDICATION_POWEROFF;
							app_ibrt_customif_led_status_send(NULL, 0);
							app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
						}
					}
				}
			}
		}
		else
		{
			TRACE(0, "[slave]tws con, not ag pairing");
		}
	}
	else
	{
		TRACE(0, "[unknown]tws discon");
		if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
		{
			TRACE(0, "user_check_led_status [hfcall_machine]%d", hfcall_machine);
			// if(hfcall_machine == HFCALL_MACHINE_CURRENT_INCOMMING_ANOTHER_IDLE
			// 	|| hfcall_machine == HFCALL_MACHINE_CURRENT_3WAY_INCOMMING_ANOTHER_IDLE)
			// {
			// 	if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
			// 	{
			// 		if(app_status_indication_get() != APP_STATUS_INDICATION_INCOMINGCALL)
			// 		{
			// 			app_status_indication_set(APP_STATUS_INDICATION_INCOMINGCALL);
			// 		}
			// 	}
			// }
			// else
			// {
			// 	if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
			// 	{
			// 		if(hfcall_machine == HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_IDLE
			// 			|| hfcall_machine == HFCALL_MACHINE_NUM
			// 			|| hfcall_machine == HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING_ANOTHER_IDLE
			// 			|| hfcall_machine == HFCALL_MACHINE_CURRENT_IDLE_ANOTHER_IDLE)
			// 		{
			// 			if(app_status_indication_get() != APP_STATUS_INDICATION_CONNECTED)
			// 			{
			// 				app_status_indication_set(APP_STATUS_INDICATION_CONNECTED);
			// 			}
			// 		}
			// 	}
			// }
		}
		else
		{
			TRACE(0, "user_check_led_status [access_mode]:%d", p_ibrt_ctrl->access_mode);
			TRACE(0, "user_check_led_status [user_box_get_box_action]:%d", user_box_get_box_action());
			if(p_ibrt_ctrl->access_mode != BTIF_BAM_GENERAL_ACCESSIBLE && user_box_get_box_action() == CLOSE_BOX_ACTION)
			{
				TRACE(0, "[unknown]tws discon, not ag pairing");

			}
			if(p_ibrt_ctrl->access_mode != BTIF_BAM_GENERAL_ACCESSIBLE && user_box_get_box_action() == FETCHOUT_BOX_ACTION)
			{
				if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
				{
					// if(user_get_battery_currvolt() > APP_BATTERY_LOW_VOLTAGE_MV)
					{
						TRACE(0, "[led_status]tws discon, not ag pairing, led off");
						app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
					}
				}
			}
			if(user_ibrt_struct.freeman_flag == true && p_ibrt_ctrl->access_mode == BTIF_BAM_GENERAL_ACCESSIBLE)
			{
				if(app_status_indication_get() != APP_STATUS_INDICATION_BOTHSCAN)
				{
					app_status_indication_set(APP_STATUS_INDICATION_BOTHSCAN);
				}
			}
		}
	}
exit:
	TRACE(0, "[%s][end]", __func__);
}

void user_do_poweroff_after_disconnect(void)
{
	static uint32_t T1s_count = 0;
	static uint32_t disconnect_time = 0;
	ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();
	T1s_count++;
	if(T1s_count % 5 == 0)
	{
		if(app_tws_ibrt_tws_link_connected())
		{
			if(app_ibrt_if_is_ui_master())
			{
				if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr) == 0)
				{
					user_ibrt_struct.disconnect_mobile_flag = true;
					disconnect_time++;
					// TRACE(0, "[0]disconnect_time:%d", disconnect_time);
					if(user_ibrt_struct.disconnect_mobile_flag && disconnect_time >= 180)
					{
						//更新为同步关机，不进入船运
						disconnect_time = 0;
						// user_set_poweroff_led_indication();
						user_app_sync_enter_shipmode();
						// app_ship_mode_timer_init();
						user_shutdown_timer_init();
					}
				}
				else
				{
					user_ibrt_struct.disconnect_mobile_flag = false;
					disconnect_time = 0;
				}
			}
			else
				disconnect_time = 0;
		}
		else
		{
			if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr) == 0 && app_battery_is_charging() == 0)
			{
				user_ibrt_struct.disconnect_mobile_flag = true;
				disconnect_time++;
				// TRACE(0, "[1]disconnect_time:%d", disconnect_time);
				if(user_ibrt_struct.disconnect_mobile_flag && disconnect_time >= 180)
				{
					disconnect_time = 0;
					// user_set_poweroff_led_indication();
					// app_ship_mode_timer_init();
					user_shutdown_timer_init();
				}
			}
			else
			{
				user_ibrt_struct.disconnect_mobile_flag = false;
				disconnect_time = 0;
			}
		}
		T1s_count = 0;
	}
}

void user_check_hfp_status(void)
{
	HFCALL_MACHINE_ENUM hfcall_machine = app_get_hfcall_machine();

	switch(hfcall_machine)
	{
		case HFCALL_MACHINE_CURRENT_OUTGOING:
		case HFCALL_MACHINE_CURRENT_CALLING:
		case HFCALL_MACHINE_CURRENT_3WAY_INCOMMING:
		case HFCALL_MACHINE_CURRENT_3WAY_HOLD_CALLING:
		case HFCALL_MACHINE_CURRENT_OUTGOING_ANOTHER_IDLE:
		case HFCALL_MACHINE_CURRENT_CALLING_ANOTHER_IDLE:
			if(is_bt_in_box() && is_bt_peer_in_box())
			{
				hfp_handle_key(HFP_KEY_CHANGE_TO_PHONE);
			}
		break;

		default: break;
	}
}

void user_tws_connect_event(void)
{
	TRACE(TR_LEVEL_DEBUG, "user_tws_connect_event");
	app_ibrt_customif_action_status_send(NULL, IN_OUT_BOX_STATUS);//TWS sync box status
	app_ibrt_customif_action_status_send(NULL, SYNC_TWS_CONNECT_SYNC_INFO);
	app_ibrt_customif_action_status_send(NULL, SYNC_BATTERY_PERCENT);
}

void user_tws_sync_game_mode(void)
{
	ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();
	if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr) && app_ibrt_if_is_ui_master())
	{
		app_ibrt_gamemode_cmd_send((uint8_t*)&user_ibrt_struct.music_or_game, 1);
	}
}

#define USER_CLOSE_BOX_FLASH_FLUSH_COUNT	8
static void user_box_close_flash_flush(void)
{
	static uint8_t close_box_cnt = 0;
	
	if(user_box_get_box_action() == CLOSE_BOX_ACTION)
	{
		close_box_cnt > USER_CLOSE_BOX_FLASH_FLUSH_COUNT ? close_box_cnt = 0xFF : close_box_cnt++;
		if(close_box_cnt == USER_CLOSE_BOX_FLASH_FLUSH_COUNT){
			TRACE(1,"[USER][BOX] %s ---->close_box_cnt[%d]!",__func__,close_box_cnt);
			user_flash_data_update(true);
			nv_record_flash_flush();
			norflash_api_flush_all();
		}
	}
	else{
		close_box_cnt = 0;
	}
}

void user_set_ble_adv(bool enable)
{
	if(!enable)
	{
		app_ble_disable_advertising(BLE_BASIC_ADV_HANDLE);
		app_ble_custom_adv_stop(BLE_ADV_ACTIVITY_USER_0);
		app_ble_custom_adv_stop(BLE_ADV_ACTIVITY_USER_1);
		app_ble_custom_adv_stop(BLE_ADV_ACTIVITY_USER_2);
		app_ble_custom_adv_stop(BLE_ADV_ACTIVITY_USER_3);
	}
	else
	{
		app_ble_enable_advertising(BLE_BASIC_ADV_HANDLE);
		// app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_0);
		app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_1);
		// app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_2);
		// app_ble_custom_adv_start(BLE_ADV_ACTIVITY_USER_3);
	}
}

void user_close_ble(void)
{
	static uint8_t T1s_count = 0;
	if(user_box_get_box_action() == UNKNOWN_ACTION_ACTION && app_battery_is_charging())
	{
		if(T1s_count == 0)
		{
			T1s_count = 1;
			TRACE(1, "%s costomble close",__func__);
			user_set_ble_adv(false);
		}
	}
}

static osTimerId app_process_timer = NULL;
static void user_app_time_process(void const *param);
osTimerDef (APP_PROCESS_TIMER_ID, user_app_time_process);
static void user_app_time_process(void const *param)
{
	osTimerStop(app_process_timer);

    // add ...
    user_box_in_out_check();
    user_box_check_tws_switch_handle();
	user_play_battery_low_tone();
	user_check_led_status();
	user_do_poweroff_after_disconnect();
	user_check_hfp_status();
	user_box_close_flash_flush();
	user_close_ble();
	if(app_process_timer != NULL)
	{
		osTimerStart(app_process_timer, LED_REFRESH_TIME_MS);
	}
}

void user_apps_process_timer_start(void)
{
	TRACE(1,"%s", __func__);
	if(app_process_timer == NULL)
	{
		app_process_timer = osTimerCreate(osTimer(APP_PROCESS_TIMER_ID), osTimerOnce, NULL);
		if (app_process_timer != NULL)
		{
            osTimerStop(app_process_timer);
			osTimerStart(app_process_timer, LED_REFRESH_TIME_MS);
		}
	}
}

void user_apps_process_timer_close(void)
{
	TRACE(1,"%s", __func__);
	if(app_process_timer != NULL)
	{
		osTimerStop(app_process_timer);
		osTimerDelete(app_process_timer);
		app_process_timer = NULL;
	}
}

#endif
