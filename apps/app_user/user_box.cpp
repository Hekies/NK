#include <string.h>
#include "apps.h"
#include "app_battery.h"
#include "app_key.h"
#include "nvrecord_env.h"
#include "nvrecord_ble.h"
#include "besbt.h"
#include "app_bt.h"
#include "app_key.h"
#include "norflash_api.h"    
#include "tgt_hardware.h"
#include "hal_bootmode.h"
#include "app_audio.h"
#include "audioflinger.h"
#include "app_media_player.h"
#include "user_box.h"
#include "hal_timer.h"
#include "communication_svr.h"
#include "analog.h"
#include "app_factory.h"
#include "hal_trace.h"
#include "app_tws_ibrt.h"
#include "app_hfp.h"
#include "app_ibrt_customif_cmd.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "user_key.h"
#include "app_battery.h"
#include "pmu.h"
#include "ota_bes.h"
#include "user_flash.h"
#if defined(IBRT_CORE_V2_ENABLE)
#include "app_tws_ibrt_conn_api.h"
#endif
#include "app_ibrt_nvrecord.h"
#include "app_bt_cmd.h"

#ifdef JX_29506_USER_APP_FUNC
#include "user_apps.h"
#endif

#ifdef USER_BATTERY
#include "user_battery.h"
#endif
#include "earbud_ux_api.h"

#include "factory_section.h"
#include "app_ibrt_nvrecord.h"
#include "hal_bootmode.h"
#include "user_ble_communicate.h"
#ifdef JX_29506_BOX_FUNC
/******************************************************************/


/******************************************************************/
extern uint8_t get_box_in_out_status(void);

static user_box_status_s box_status;

typedef void (*USER_BOX_UART_FUNC_MAIN)(uint32_t ptr, uint32_t param0, uint32_t param1);

static USER_BOX_UART_FUNC_MAIN user_box_uart_periph_run = NULL;

static void app_open_box_handler(void const *param);
osTimerDef(APP_OPEN_BOX, app_open_box_handler);
static osTimerId app_open_box_timer = NULL;

static void app_close_box_handler(void const *param);
osTimerDef(APP_CLOSE_BOX, app_close_box_handler);
static osTimerId app_close_box_timer = NULL;

static void app_enter_freeman_handler(void const *param);
osTimerDef(APP_FREE_MAN, app_enter_freeman_handler);
static osTimerId app_free_man_timer = NULL;

POSSIBLY_UNUSED static void user_box_uart_main_func_init(USER_BOX_UART_FUNC_MAIN handler)
{
	user_box_uart_periph_run = handler;
}

/******************************************************************/
extern void app_single_dld_mode_enter(APP_KEY_STATUS *status, void *param);

/******************************************************************/

static uint16_t CRC16(const uint8_t *buffer, uint32_t size)
{
    uint16_t crc = 0xFFFF;
    if(NULL != buffer && size > 0) {
        while(size--) {
            crc = (crc >> 8) | (crc << 8);
            crc ^= *buffer++;
            crc ^= ((unsigned char)crc) >> 4;
            crc ^= crc << 12;
            crc ^= (crc & 0xFF) << 5;
        }
    }
    return crc;
}

void user_box_set_box_action(box_action_e action){
	
	box_status.box_action = action;
}

box_action_e user_box_get_box_action(void){
	box_action_e action = box_status.box_action;
	return action;
}

void user_box_action_init(void){
	box_status.box_action = UNKNOWN_ACTION_ACTION;
}

void user_box_set_battery(uint8_t value){
	box_status.box_battery = value;
}

uint8_t user_box_get_battery(void){
	return box_status.box_battery;
}

extern "C" uint8_t user_box_get_level(void){
	return box_status.box_battery/10;
}


extern "C" bool is_bt_in_box(void){
	return box_status.bt_is_in_box;
}

void set_bt_in_box(bool in){
	box_status.bt_is_in_box = in;
    if(box_status.bt_is_in_box == IN_BOX)
    {
        keyval_first_outbox_giveup = 3*1000/200;
    }
}

extern "C" bool is_bt_peer_in_box(void){
	return box_status.bt_peer_in_box;
}

void set_peer_bt_in_box(bool in){
	box_status.bt_peer_in_box = in; 
}

void user_app_role_switch_before_shutdown(void)
{
	uint8_t device_id = app_bt_audio_get_device_for_user_action();
	struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

	if(app_tws_ibrt_tws_link_connected() && (IBRT_MASTER == app_tws_get_ibrt_role(&curr_device->remote)))
	{
        if(!app_is_in_ota_mode())
        {
            app_ui_user_role_switch(false);
        }
	}
}



extern struct BT_DEVICE_T  app_bt_device;
void user_box_put_in_event(APP_KEY_STATUS *status, void *param)
{
	if(user_box_get_box_action() == PUTIN_BOX_ACTION) {
		TRACE(1,"[USER][BOX] %s ---->IBRT_PUT_IN_EVENT return!",__func__);
		return;
	}
	app_ibrt_if_event_entry(APP_UI_EV_DOCK);
	user_box_set_box_action(PUTIN_BOX_ACTION);

	TRACE(1,"[USER][BOX] %s ---->IBRT_PUT_IN_EVENT",__func__);
}

void user_box_open_box_event(APP_KEY_STATUS *status, void *param)
{
	uint32_t delay_ms = 0;
	if(user_box_get_box_action() == OPEN_BOX_ACTION) {
		TRACE(1,"[USER][BOX] %s ---->OPEN_BOX_ACTION return!",__func__);
		return;
	}
	app_status_indication_set(APP_STATUS_INDICATION_POWERON);
	user_box_power_off_timer_stop();
    if(app_ibrt_nvrecord_get_mobile_record() > 0)
    {
        user_ibrt_struct.open_box_recconnect_flag = true;
    }
#ifdef JX_29506_BATTERY_MANAGER
    app_ibrt_customif_action_status_send(NULL, SYNC_BATTERY_PERCENT);
#endif //JX_29506_BATTERY_MANAGER
    user_set_ble_adv(true);
	app_ibrt_if_event_entry(APP_UI_EV_CASE_OPEN);

	TRACE(1,"[USER][BOX] %s ---->OPEN_BOX_ACTION delay_ms[%d]",__func__,delay_ms);
	user_box_set_box_action(OPEN_BOX_ACTION);

    setEQ();
}

void user_box_close_box_event(APP_KEY_STATUS *status, void *param)
{
	uint32_t delay_ms = 0;
	if(user_box_get_box_action() == CLOSE_BOX_ACTION) {
		TRACE(1,"[USER][BOX] %s ---->CLOSE_BOX_ACTION return!",__func__);
		return;
	}
    TRACE(0, "[user_box_close_box_event][is_bt_in_box]:%d", is_bt_in_box());
    if(is_bt_in_box() == 0)
    {
        TRACE(0, "[bt not in box, resend]");
        user_box_put_in_event(NULL, NULL);
    }

    user_ibrt_struct.open_box_recconnect_flag = false;
    TRACE(1, "%s costomble close",__func__);
    user_set_ble_adv(false);
    if(app_status_indication_get() != APP_STATUS_INDICATION_POWEROFF)
    {
        TRACE(0, "[led]box close, led off");
        app_status_indication_set(APP_STATUS_INDICATION_POWEROFF);
    }
	app_ibrt_if_event_entry(APP_UI_EV_CASE_CLOSE);

	TRACE(1,"[USER][BOX] %s ---->CLOSE_BOX_ACTION delay_ms[%d]",__func__,delay_ms);
	user_box_set_box_action(CLOSE_BOX_ACTION);
    nv_userdata_flash_flush();
	//app_battery_report_cnt_clear(); //WYJ 20210815 +++
}

void user_box_put_out_event(APP_KEY_STATUS *status, void *param)
{
    TRACE(0, "[USER][BOX] %d ---->what action", user_box_get_box_action());
    TRACE(0, "[USER][BOX] %d ---->flag", user_ibrt_struct.full_charger_flag);
    user_ibrt_struct.box_check_bt_status = OUT_CHECKING;
	if(user_box_get_box_action() == FETCHOUT_BOX_ACTION) {
		TRACE(1,"[USER][BOX] %s ---->FETCHOUT_BOX_ACTION return!",__func__);
		return;
	}

	if(user_box_get_box_action() == OPEN_BOX_ACTION ){
		goto exit;
	}

    if(user_box_get_box_action() == UNKNOWN_ACTION_ACTION || user_box_get_box_action() == CLOSE_BOX_ACTION)
    {
        if(user_ibrt_struct.full_charger_flag)
        {
            user_ibrt_struct.full_charger_flag = false;
            return;
        }
        else
        {
            TRACE(0, "[USER][BOX] ---->resend");
            user_box_open_box_event(NULL, NULL);
        }
    }
	
	app_ibrt_if_event_entry(APP_UI_EV_UNDOCK);

	exit:
	user_box_set_box_action(FETCHOUT_BOX_ACTION);
	TRACE(1,"[USER][BOX] %s ---->FETCHOUT_BOX_ACTION",__func__);
}

/********************************************************************/
//³äÂúµç¹Ø»úºÍµÍµç¹Ø»úÁ÷³Ì

static void user_box_power_off_timer_handler(void const *param);
osTimerDef (USER_BOX_POWER_OFF_TIMER, user_box_power_off_timer_handler);
static osTimerId user_box_power_off_timer = NULL;

static uint8_t box_power_off_cnt = 0;
static void user_box_power_off_timer_handler(void const *param)
{
	TRACE(1,"%s ---->",__func__);
	app_shutdown();
}

void user_box_power_off_timer_start(void)
{
	if(user_box_get_box_action() != CLOSE_BOX_ACTION)
	{
		user_box_set_box_action(CLOSE_BOX_ACTION);
		app_ibrt_if_event_entry(APP_UI_EV_CASE_CLOSE);
	}
	box_power_off_cnt = 0;
	
	if(user_box_power_off_timer == NULL)
	{
		user_box_power_off_timer = osTimerCreate(osTimer(USER_BOX_POWER_OFF_TIMER), osTimerOnce, NULL);
		if (user_box_power_off_timer != NULL)
		{
			osTimerStart(user_box_power_off_timer, 2000);
		}
	}
}

void user_box_power_off_timer_stop(void)
{
	if(user_box_power_off_timer != NULL)
	{
		osTimerStop(user_box_power_off_timer);
		osTimerDelete(user_box_power_off_timer);
		user_box_power_off_timer = NULL; 
	}
}

/********************************************************************/
void user_box_power_off_event(APP_KEY_STATUS *status, void *param)
{
	TRACE(1,"[USER][BOX] %s",__func__);

	//app_user_set_pwr_case_normal();
	user_box_power_off_timer_start();
}

void user_box_enter_bt_pair_event(APP_KEY_STATUS *status, void *param)
{
	
	app_ibrt_if_event_entry(APP_UI_EV_TWS_PAIRING);
}

void user_open_box_event(APP_KEY_STATUS *status, void *param)
{
	
	app_ibrt_if_event_entry(APP_UI_EV_CASE_OPEN);
}

void user_box_clear_all_pair_event(APP_KEY_STATUS *status, void *param)
{
	TRACE(1,"%s ---->",__func__);

    //EQ OFF
   UserGraphicEqualizerOnOffSet(0, 0);
 
    // nv_userdata_reset();
    app_keyinfo_user_data_default();
	app_eq_user_data_default();

    user_audio_prompt_set(1);
    user_lowlatency_mode_set(0);

    nv_userdata_flash_flush();

	user_clear_all_device_record();
    app_reset();
}

void user_box_enter_dut_event(APP_KEY_STATUS *status, void *param)
{
	TRACE(1,"%s ---->",__func__);

	//app_enter_dut_mode();
}

static void user_box_uart_data_send_rsp(user_box_uart_head box_head, user_box_uart_cmd box_cmd)
{
    ibrt_mobile_info_t *p_mobile_info = app_ibrt_conn_get_mobile_info_ext();
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
	user_box_cmd_rsp_s cmd_rsp;
	//static bool old_status_is_pairing = false;
    uint8_t valid_data[4] = {0};
    uint8_t bt_status_rsp = 0x0f;
    uint8_t local_bat = 0;
	
	if(app_ibrt_if_is_right_side()){
		cmd_rsp.box_head = RIGHT_REPLY_BOX;
	}
	else{
		cmd_rsp.box_head = LEFT_REPLY_BOX;
	}

	//cmd_rsp.box_data_len = 1;
	cmd_rsp.box_cmd = box_cmd;
	cmd_rsp.box_data = 0xff;
	cmd_rsp.box_tail = 0x5A;

    switch(box_cmd)
    {
        case BOX_UART_BT_STATUS:
            TRACE(0, "[rsp bt status]");
            if(app_tws_ibrt_tws_link_connected())
            {
                bt_status_rsp &= 0x04;
                if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
                {
                    bt_status_rsp |= 0x01;
                    cmd_rsp.box_data = bt_status_rsp;
                }
                else
                {
                    bt_status_rsp |= 0x02;
                    if(p_ibrt_ctrl->access_mode == BTIF_BAM_GENERAL_ACCESSIBLE)
                    {
                        bt_status_rsp |= 0x00;
                        cmd_rsp.box_data = bt_status_rsp;
                    }
                    else
                    {
                        bt_status_rsp |= 0x01;
                        cmd_rsp.box_data = bt_status_rsp;
                    }
                }
            }
            else
            {
                bt_status_rsp &= 0x0c;
                if(app_tws_ibrt_mobile_link_connected(&p_mobile_info->mobile_addr))
                {
                    bt_status_rsp |= 0x01;
                    cmd_rsp.box_data = bt_status_rsp;
                }
                else
                {
                    bt_status_rsp |= 0x02;
                    if(p_ibrt_ctrl->access_mode == BTIF_BAM_GENERAL_ACCESSIBLE)
                    {
                        bt_status_rsp |= 0x00;
                        cmd_rsp.box_data = bt_status_rsp;
                    }
                    else
                    {
                        bt_status_rsp |= 0x01;
                        cmd_rsp.box_data = bt_status_rsp;
                    }
                }
            }
        break;

        case BOX_UART_BATTERY_INFO:
            local_bat = app_battery_get_local_battery_percent();
            TRACE(0, "[rsp BOX_UART_BATTERY_INFO][%d]", local_bat);
            cmd_rsp.box_data = local_bat;
        break;

        default: break;
    }

    valid_data[0] = cmd_rsp.box_head;
    valid_data[1] = cmd_rsp.box_cmd;
    valid_data[2] = cmd_rsp.box_data;
    valid_data[3] = cmd_rsp.box_tail;

    uint16_t rsp_crc = CRC16(valid_data, 4);

    cmd_rsp.box_crc_l = 0xFF & rsp_crc;
    cmd_rsp.box_crc_h = (uint8_t)(0xFF & (rsp_crc >> 8));

    DUMP8("%02x ", &cmd_rsp, sizeof(user_box_cmd_rsp_s));
    communication_send_buf((uint8_t *)&cmd_rsp,sizeof(user_box_cmd_rsp_s));
}

void app_ibrt_start_power_on_tws_pairing(void);

static void user_box_uart_data_send_mac_rsp(user_box_uart_head box_head, user_box_uart_cmd box_cmd)
{
    user_box_cmd_rsp_mac_s cmd_rsp;
    TRACE(0,"%s tws_is_right_side =%d",__func__,app_ibrt_if_is_right_side());
    if(app_ibrt_if_is_right_side()){
        cmd_rsp.box_head = RIGHT_REPLY_BOX;
    }
    else{
        cmd_rsp.box_head = LEFT_REPLY_BOX;
    }

    cmd_rsp.box_data_len = 6;
    cmd_rsp.box_cmd = box_cmd;
    //cmd_rsp.box_data = 0xff;
    cmd_rsp.box_tail = 0x5A;

    switch(box_cmd){
        case BOX_UART_GET_LOCAL_MAC:
        {
            TRACE(1,"BOX_UART_GET_LOCAL_MAC");
            // ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
            // memcpy(cmd_rsp.box_data, p_ibrt_ctrl->local_addr.address, BD_ADDR_LEN);
            uint8_t localbtAddr[6];
            factory_section_original_btaddr_get(localbtAddr);
            memcpy(cmd_rsp.box_data, localbtAddr, BD_ADDR_LEN);
        }
        break;
        case BOX_UART_GET_PEER_ADDR:
        {
            TRACE(1,"BOX_UART_GET_PEER_ADDR");
            struct nvrecord_env_t *nvrecord_env;
            nv_record_env_get(&nvrecord_env);
            //ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

            memcpy(cmd_rsp.box_data,(nvrecord_env->ibrt_mode.record.bdAddr.address), BD_ADDR_LEN);
        }
        break;
        case BOX_UART_GET_LOCAL_ADDR:
        {
            TRACE(1,"BOX_UART_GET_LOCAL_ADDR");
            ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
            memcpy(cmd_rsp.box_data, p_ibrt_ctrl->local_addr.address, BD_ADDR_LEN);
        }
        default: break;
    }
    uint8_t valid_data[10] = {0};
    valid_data[0] = cmd_rsp.box_head;
    valid_data[1] = cmd_rsp.box_cmd;
    valid_data[2] = cmd_rsp.box_data_len;
    memcpy(valid_data + 3, cmd_rsp.box_data, 6);
    valid_data[9] = cmd_rsp.box_tail;
    uint16_t rsp_crc = CRC16(valid_data, 10);
    cmd_rsp.box_crc_l = 0xFF & rsp_crc;
    cmd_rsp.box_crc_h = (uint8_t)(0xFF & (rsp_crc >> 8));
#if BOX_DEBUG_OPEN
    DUMP8("%02x ", &cmd_rsp, sizeof(user_box_cmd_rsp_mac_s));
#endif
    communication_send_buf((uint8_t *)&cmd_rsp,sizeof(user_box_cmd_rsp_mac_s));
}
static void user_box_uart_data_set_mac_rsp(user_box_uart_head box_head, user_box_uart_cmd box_cmd)
{
    user_box_cmd_rsp_set_mac_s cmd_rsp;
    TRACE(0,"%s tws_is_right_side =%d",__func__,app_ibrt_if_is_right_side());
    if(app_ibrt_if_is_right_side()){
        cmd_rsp.box_head = RIGHT_REPLY_BOX;
    }
    else{
        cmd_rsp.box_head = LEFT_REPLY_BOX;
    }

    cmd_rsp.box_data_len = 1;
    cmd_rsp.box_cmd = box_cmd;
    cmd_rsp.box_data = 0xff;
    cmd_rsp.box_tail = 0x5A;

    switch(box_cmd){
        case BOX_UART_SET_MAC:
            //write peer addr here
            break;
        default: break;
    }
    uint8_t valid_data[5] = {0};
    valid_data[0] = cmd_rsp.box_head;
    valid_data[1] = cmd_rsp.box_cmd;
    valid_data[2] = cmd_rsp.box_data_len;
    valid_data[3] = cmd_rsp.box_data;
    valid_data[4] = cmd_rsp.box_tail;
    uint16_t rsp_crc = CRC16(valid_data, 5);
    cmd_rsp.box_crc_l = 0xFF & rsp_crc;
    cmd_rsp.box_crc_h = (uint8_t)(0xFF & (rsp_crc >> 8));
#if BOX_DEBUG_OPEN
    DUMP8("%02x ", &cmd_rsp, sizeof(user_box_cmd_rsp_set_mac_s));
#endif
    communication_send_buf((uint8_t *)&cmd_rsp,sizeof(user_box_cmd_rsp_set_mac_s));
}

void app_open_box_open(void)
{
    if(app_open_box_timer == NULL)
    {
        app_open_box_timer = osTimerCreate(osTimer(APP_OPEN_BOX), osTimerOnce, NULL);
        if(app_open_box_timer != NULL)
        {
            osTimerStop(app_open_box_timer);
            osTimerStart(app_open_box_timer, 3000);
        }
    }
}

static void app_open_box_handler(void const *param)
{
    user_box_open_box_event(NULL, NULL);
}

void app_close_box_open(void)
{
    if(app_close_box_timer == NULL)
    {
        app_close_box_timer = osTimerCreate(osTimer(APP_CLOSE_BOX), osTimerOnce, NULL);
        if(app_close_box_timer != NULL)
        {
            osTimerStop(app_close_box_timer);
            osTimerStart(app_close_box_timer, 3000);
        }
    }
}

static void app_close_box_handler(void const *param)
{
    user_box_close_box_event(NULL, NULL);
}

void app_free_man_open(void)
{
    if(app_free_man_timer == NULL)
    {
        app_free_man_timer = osTimerCreate(osTimer(APP_FREE_MAN), osTimerOnce, NULL);
        if(app_free_man_timer != NULL)
        {
            osTimerStop(app_free_man_timer);
            osTimerStart(app_free_man_timer, 3000);
        }
    }
}

static void app_enter_freeman_handler(void const *param)
{
    TRACE(0, "app_enter_freeman_handler");
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_REBOOT);
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_RESET_FREE_MAN);
    app_reset();
    // pmu_reboot();
}

POSSIBLY_UNUSED static void user_box_uart_data_handle(uint8_t *buf, uint8_t len)
{
    TRACE(1,"user_box_uart_data_handle");
    static user_box_cmd_rcv_s box_cmd_receive;
    static uint8_t check_bt_status_cnt = 0;
	if(buf == NULL){
        TRACE(1,"BOX buf null return!");
		return ;
	}

	memcpy(&box_cmd_receive,buf, sizeof(user_box_cmd_rcv_s));

    if((box_cmd_receive.box_head == BOX_SEND_LEFT && !app_ibrt_if_is_right_side()) ||  //æ”¹ä¸ºæå‰å›žå¤
        (box_cmd_receive.box_head == BOX_SEND_RIGHT && app_ibrt_if_is_right_side()) ||
        (box_cmd_receive.box_head == BOX_SEND_LEFT && BOX_UART_DLD == box_cmd_receive.box_cmd) || //è§£å†³å•çº¿å‡çº§æ¿å‘ 51 19 00 0A,å³è€³æ”¶ä¸åˆ°çš„é—®é¢˜
        (box_cmd_receive.box_head == BOX_SEND_LEFT && BOX_UART_CLOSE == box_cmd_receive.box_cmd) ||
        (box_cmd_receive.box_head == BOX_SEND_LEFT && BOX_UART_OPEN == box_cmd_receive.box_cmd) ||
        (box_cmd_receive.box_head == BOX_SEND_RIGHT && BOX_UART_CLOSE == box_cmd_receive.box_cmd) ||
        (box_cmd_receive.box_head == BOX_SEND_RIGHT && BOX_UART_OPEN == box_cmd_receive.box_cmd) ||
        box_cmd_receive.box_head == BOX_SEND_RIGHT_LEFT) {
        switch(box_cmd_receive.box_cmd) {
            case BOX_UART_OPEN:
                if(get_bt_drv_init_status())
                {
                    TRACE(0, "excute user_box_open_box_event(NULL,NULL)");
                    user_box_open_box_event(NULL, NULL);
                }
                else
                {
                    TRACE(0, "delay 3s excute user_box_open_box_event(NULL,NULL)");
                    app_open_box_open();
                }
                break;
                case BOX_UART_CLOSE:
                if(get_bt_drv_init_status())
                {
                    user_box_close_box_event(NULL, NULL);
                }
                else
                {
                    TRACE(0, "delay 3s excute user_box_close_box_event(NULL,NULL)");
                    app_close_box_open();
                }
                break;
            case BOX_UART_POWEROFF:
                if(get_bt_drv_init_status())
                {
                    user_ibrt_struct.full_charger_flag = true;
                    user_set_poweroff_led_indication();
                    app_ship_mode_timer_init();
                }
                break;
            case BOX_UART_AG_PAIR:
                if(get_bt_drv_init_status())
                {
                    user_disconnected_all_mobile_link();
                    user_box_enter_bt_pair_event(NULL,NULL);
                }
                break;
            case BOX_UART_CLEAR_RESET:
                TRACE(1, "user_set_factory_reset directly");

                break;
            case BOX_UART_BT_STATUS:
                check_bt_status_cnt++;
                if(check_bt_status_cnt > 0)
                {
                    user_ibrt_struct.box_check_bt_status = INING_CHECKING;
                    check_bt_status_cnt = 0;
                }
                break;
            case BOX_UART_DUT_MODE:
                TRACE(1,"BOX_UART_DUT_MODE");
                app_enter_dut_mode();
                break;
            case BOX_UART_SHIP_MODE:
                TRACE(1,"BOX_CMD_SET_SHIP_MODE");

                break;
            case BOX_UART_CLEAR_MOBILE_DEVICCE_RECORD:

                break;
            case BOX_UART_TWS_PAIR:
                nv_userdata_reset();
                user_box_clear_all_pair_event(NULL, NULL);
                hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT_TWS_ON);
                app_reset();
                break;
            case BOX_UART_TEST_SUCC:
                break;
            case BOX_UART_SLEEP_MODE:
                break;
            case BOX_UART_APP_RESET:
                TRACE(1,"BOX_UART_APP_RESET");
                break;
            case BOX_UART_FREEMAN_MODE:
                TRACE(1,"BOX_UART_FREEMAN_MODE");
                user_clear_all_device_record();
                nv_record_ddbrec_clear_all_bt_paired_list();
                app_free_man_open();
                break;
            case BOX_UART_CHARGE_CONTROL:

                break;
            case BOX_UART_EXIT_FREEMAN_MODE:

                app_reset();
                break;
            default:
                break;
        }
    } 
    switch(box_cmd_receive.box_cmd) {
        case BOX_UART_DLD:
            app_single_dld_mode_enter();
            break;
        default: break;
    }
    
    if((box_cmd_receive.box_head == BOX_SEND_LEFT && !app_ibrt_if_is_right_side()) ||
        (box_cmd_receive.box_head == BOX_SEND_RIGHT && app_ibrt_if_is_right_side()) ||
        box_cmd_receive.box_head == BOX_SEND_RIGHT_LEFT){
            TRACE(1,"[USER][BOX]---->START SEND !");
            if(box_cmd_receive.box_cmd == BOX_UART_GET_LOCAL_MAC || box_cmd_receive.box_cmd == BOX_UART_GET_PEER_ADDR ||
                box_cmd_receive.box_cmd == BOX_UART_GET_LOCAL_ADDR) {
                user_box_uart_data_send_mac_rsp(box_cmd_receive.box_head,box_cmd_receive.box_cmd);
            } else if(box_cmd_receive.box_cmd == BOX_UART_SET_MAC) {
                user_box_uart_data_set_mac_rsp(box_cmd_receive.box_head,box_cmd_receive.box_cmd);
            } else if(box_cmd_receive.box_cmd != BOX_UART_APP_RESET){
                user_box_uart_data_send_rsp(box_cmd_receive.box_head,box_cmd_receive.box_cmd);
            }
    }
    memset(&box_cmd_receive,0,sizeof(user_box_cmd_rcv_s));
}

uint8_t user_box_uart_receive_decode_onecmd(uint8_t *buf, uint8_t len)
{
    int8_t headoffset = 0;
    for(headoffset = 0; headoffset<len-4; headoffset++ )
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS] == BOX_CMD_TAIL)
            break;
    }
    for(headoffset = 0; headoffset<len-6; headoffset++ ) //æ™®é€šæŒ‡ä»¤
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS] == BOX_CMD_TAIL)
            break;
    }
    for(headoffset = 0; headoffset<len-7; headoffset++ )//è¯»è“ç‰™åœ°å€çš„æŒ‡ä»¤æ ¼å¼ä¸­åŠ å…¥äº†lenå­—æ®µ 1byte
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS + 1] == BOX_CMD_TAIL) //+1ï¼š+lenæ‰€å çš„1byte
            break;
    }
    for(headoffset = 0; headoffset<len-11; headoffset++ )//å†™è“ç‰™åœ°å€çš„æŒ‡ä»¤æ ¼å¼ä¸­åŠ å…¥äº†lenå­—æ®µ 1byte dataå­—æ®µ 6byte
    {
        if(buf[headoffset]>=BOX_SEND_LEFT
            && buf[headoffset]<=BOX_SEND_RIGHT_LEFT
            && buf[headoffset+BOX_CMD_TAIL_POS + 6] == BOX_CMD_TAIL) //+1ï¼š+lenæ‰€å çš„1byte
            break;
    }
    // TRACE(2, "[decode_onecmd] head_offset>>>%d", headoffset);
    return headoffset;
}


/******************************************************************/
#ifdef UART_OPEN_BOX_NO_CHARGE
void user_box_uart_receive_handle(uint8_t *buf, uint8_t len)
{
    // if(!get_bt_drv_init_status()){
    //     return;
    // }
#if BOX_DEBUG_OPEN
    DUMP8("%02x ", buf, len);
    TRACE(1,"%s len:%d",__func__,len);
#endif
    //Cjunyu 21/09/06 +++
    uint8_t valid_head = 0;
    valid_head = user_box_uart_receive_decode_onecmd(buf,len);

    bool received_cmd_valid = false;

    uint8_t box_head = *(buf + BOX_CMD_HEAD_POS + valid_head);
    uint8_t box_cmd = *(buf + BOX_CMD_CMD_POS + valid_head);
    uint8_t box_data = 0;
    uint8_t box_tail = 0;
    // uint8_t box_crc_l = 0;
    // uint8_t box_crc_h = 0;
    // uint16_t box_crc = 0;
    uint8_t box_mac[6] = {0};
    if(box_cmd == BOX_UART_GET_LOCAL_MAC || box_cmd == BOX_UART_GET_PEER_ADDR || box_cmd == BOX_UART_GET_LOCAL_ADDR || box_cmd == BOX_UART_WRITE_RAMDOM) {
        //uint8_t box_data_len = *(buf + BOX_CMD_CMD_POS + 1 + valid_head); //ä¸åˆ¤æ–­lenå­—æ®µ
        box_data = *(buf + BOX_CMD_DATA_POS + 1 + valid_head);
        box_tail = *(buf + BOX_CMD_TAIL_POS + 1 + valid_head);
        // box_crc_l = *(buf + BOX_CMD_CRC_L_POS + 1 +valid_head);
        // box_crc_h = *(buf + BOX_CMD_CRC_H_POS + 1 +valid_head);
        // uint8_t valid_data[5] = {0};
        // memcpy(valid_data, buf, 5);
        // box_crc = CRC16(valid_data, 5);
    } else if(box_cmd == BOX_UART_SET_MAC) {
        //uint8_t box_data_len = *(buf + BOX_CMD_CMD_POS + 1 + valid_head); //ä¸åˆ¤æ–­lenå­—æ®µ
        //box_data = *(buf + BOX_CMD_DATA_POS + 1 + valid_head);
        //uint8_t box_data_addr[6] = {0};
        memcpy(box_mac, (buf + BOX_CMD_DATA_POS + 1 + valid_head), 6);
        box_tail = *(buf + BOX_CMD_TAIL_POS + 6 + valid_head);
        // box_crc_l = *(buf + BOX_CMD_CRC_L_POS + 6 +valid_head);
        // box_crc_h = *(buf + BOX_CMD_CRC_H_POS + 6 +valid_head);
        // uint8_t valid_data[10] = {0};
        // memcpy(valid_data, buf, 10);
        // box_crc = CRC16(valid_data, 10);
    } else {
        box_data = *(buf + BOX_CMD_DATA_POS + valid_head);
        box_tail = *(buf + BOX_CMD_TAIL_POS + valid_head);
        // box_crc_l = *(buf + BOX_CMD_CRC_L_POS +valid_head);
        // box_crc_h = *(buf + BOX_CMD_CRC_H_POS +valid_head);
        // uint8_t valid_data[4] = {0};
        // memcpy(valid_data, buf, 4);
        // box_crc = CRC16(valid_data, 4);
    }


    if((box_head >= BOX_SEND_LEFT &&  box_head<= BOX_SEND_RIGHT_LEFT) && (box_tail == BOX_CMD_TAIL)) {
        //if((box_crc == ((uint16_t)box_crc_h << 8 | (uint16_t)box_crc_l))) {
            received_cmd_valid = true;
        //} else if(box_cmd == BOX_UART_DLD) { //å•çº¿å‡çº§æ¿åŒå‡»å‘å•çº¿å‡çº§æŒ‡ä»¤ä¸æ ¡éªŒCRC
        //    received_cmd_valid = true;
        //}
    }

#if BOX_DEBUG_OPEN
    // TRACE(2,"[USER][BOX] %s ----> bt_drv_has_inited[%d]!!!",__func__,get_bt_drv_init_status());
    // TRACE(1,"[USER][BOX] %s ---->head[0x%X]!",__func__,box_head);
    // TRACE(1,"[USER][BOX] %s ---->cmd[0x%X]!",__func__,box_cmd);
    // TRACE(1,"[USER][BOX] %s ---->box_data[0x%X]!",__func__,box_data);
    // TRACE(2,"[USER][BOX] %s ---->box_crc_l[0x%X] box_crc_h[0x%X]!",__func__,box_crc_l, box_crc_h);
    // TRACE(1,"[USER][BOX] %s ---->box_crc[0x%X]!",__func__,box_crc);
#endif
    //LFM 20210820
    //TRACE(1,"[USER][BOX]: app_factorymode_get %d", __func__, app_factorymode_get());

    if(received_cmd_valid)
    {
        //TRACE(1,"[USER][BOX]: get_bt_drv_init_status %d", __func__, get_bt_drv_init_status());
        //if(get_bt_drv_init_status()){
            user_box_uart_data_handle(buf, len);
        
        //}
        if((box_head == BOX_SEND_LEFT && !app_ibrt_if_is_right_side()) ||  
            (box_head == BOX_SEND_RIGHT && app_ibrt_if_is_right_side())) {
            if(box_cmd == BOX_UART_BATTERY_INFO) {
                TRACE(1, "BOX_UART_BATTERY_INFO %d", box_data);

            }
            if(box_cmd == BOT_UART_CHARGE_CURRENT) {//ç›’å­è¿‡æ¸©æ—¶ä¼šå‘åˆ‡0.5cå……ç”µï¼Œå›žæ¸©åŽå‘åˆ‡2cå……ç”µ
                TRACE(1, "BOT_UART_CHARGE_CURRENT %d", box_data);
            }
            if(box_cmd == BOX_UART_SET_MAC) {//æ”¶åˆ°ç›’å­å‘é€çš„å¯¹è€³åœ°å€
                TRACE(0, "BOX_UART_SET_MAC mac:");
                DUMP8("%02x ", box_mac, 6);
                if(app_ibrt_if_is_right_side())
                {
                    nv_record_update_ibrt_info(IBRT_MASTER,(bt_bdaddr_t *)box_mac);
                    app_user_flash_set_peer_tws_address(box_mac);
                }else{
                    nv_record_update_ibrt_info(IBRT_SLAVE,(bt_bdaddr_t *)box_mac);
                    app_user_flash_set_peer_tws_address(box_mac);
                }
            }

        }
    }

    return;
}

#endif
/******************************************************************/

void user_box_init(void)
{
	TRACE(2,"[USER][BOX] %s",__func__);

	communication_init();

	communication_receive_register_callback(user_box_uart_receive_handle);

    user_box_action_init();
	set_bt_in_box(IN_BOX);
}

void user_box_exit(void)
{
	
}

 static void user_box_in_out_event(user_box_uart_cmd box_cmd){
	if(box_cmd == BOX_UART_PUT_IN){
		user_box_put_in_event(NULL,NULL);
	}
	else if(box_cmd == BOX_UART_PUT_OUT){
		user_box_put_out_event(NULL,NULL);
	}
	
}

bool check_is_open_box_power_on(void)
{
    uint8_t cnt = 0;
    bool is_need_check_key = true;
    get_box_in_out_gpio_init();
    do
    {
        if(get_box_in_out_status())
        {
            is_need_check_key = false;
            break;
        }
        osDelay(20);
    }
    while(cnt++<5);
    TRACE(0, "open box power on status[%d]", is_need_check_key);

    return is_need_check_key;
}

#define INOUTBOX_DEBOUNCE 3
void user_box_in_out_check(void){
	if(!get_bt_drv_init_status()){
		TRACE(2,"[USER][BOX] %s ------------------->bt_drv_not_has_inited",__func__);
		return;
	}

    static uint8_t put_out_cnt = 0;
    static uint8_t put_in_cnt = 0;
    if(!get_box_in_out_status()){ //OUT_BOX
        ++put_out_cnt;
        put_in_cnt = 0;
        if(put_out_cnt >= INOUTBOX_DEBOUNCE){ //750MS
            put_out_cnt = INOUTBOX_DEBOUNCE;
            if(is_bt_in_box()){
                set_bt_in_box(OUT_BOX);
                app_ibrt_customif_action_status_send(NULL,IN_OUT_BOX_STATUS);
                TRACE(2,"put out!!! ");
                user_box_in_out_event(BOX_UART_PUT_OUT);
            }
        }
    }
    else{ //IN_BOX
        if(user_ibrt_struct.box_check_bt_status == INING_CHECKING)
        {
            put_in_cnt++;
            put_out_cnt = 0;
            if(put_in_cnt >= 1){ //750MS
                put_in_cnt = 1;
                if(!is_bt_in_box()){
                    TRACE(2,"put in!!! ");
                    set_bt_in_box(IN_BOX);
                    app_ibrt_customif_action_status_send(NULL,IN_OUT_BOX_STATUS);
                    user_box_in_out_event(BOX_UART_PUT_IN);
                }
            }
        }
    }
}

#define TWSSWITCH_DEBOUNCE 3

void user_box_check_tws_switch_handle(void)
{
    static bool tws_switch_run = false;
    static uint8_t tws_switch_debounce_cnt = 0;

    if(keyval_first_outbox_giveup)
    {
        if(!is_bt_in_box())
        {
            keyval_first_outbox_giveup--;
        }
    }

    if(!app_tws_ibrt_tws_link_connected()){
        tws_switch_run = false;
        tws_switch_debounce_cnt = 0;
        return ;
    }
    TRACE(0,"is_bt_in_box:%d,is_bt_peer_in_box:%d",is_bt_in_box(),is_bt_peer_in_box());
    if(!is_bt_in_box() || is_bt_peer_in_box()){
        tws_switch_run = false;
        tws_switch_debounce_cnt = 0;
        return ;
    }


    if(!tws_switch_run)
    {
        //if(app_ibrt_ui_is_profile_exchanged() && app_ibrt_ui_can_tws_switch())
        {
            tws_switch_debounce_cnt++;
            if(tws_switch_debounce_cnt >= TWSSWITCH_DEBOUNCE) { // 750ms
                tws_switch_debounce_cnt = 0;
                TRACE(1,"tws_switch_handle ---->[%d/%d/%d]",is_bt_in_box(),is_bt_peer_in_box(),user_box_get_box_action());
                if((user_box_get_box_action() != CLOSE_BOX_ACTION) || !is_bt_peer_in_box())
                {
                    tws_switch_run = true;
                    uint8_t device_id = app_bt_audio_get_device_for_user_action();
                    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
                    
                    if(app_tws_ibrt_tws_link_connected() && (IBRT_MASTER == app_tws_get_ibrt_role(&curr_device->remote)))
                    {
                        if(!app_is_in_ota_mode())
                        {
                            app_ui_user_role_switch(false);
                        }
                    }
                }
            }
        }
    }
}

#endif

