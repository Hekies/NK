#ifndef __USER_BOX_H__
#define __USER_BOX_H__

#include "app_key.h"

#define UART_OPEN_BOX_NO_CHARGE
//#define UART_OPEN_BOX_WITH_CHARGE

/******************************************************************/

#define BOX_DEBUG_OPEN 1

#define OUT_BOX 0
#define IN_BOX 1

#define BOX_CMD_TAIL	    (0x5A)
#define BOX_CMD_HEAD_POS	(0)
#define BOX_CMD_CMD_POS		(BOX_CMD_HEAD_POS + 1)
#define BOX_CMD_DATA_POS	(BOX_CMD_CMD_POS + 1)
#define BOX_CMD_TAIL_POS	(BOX_CMD_DATA_POS + 1)


typedef enum
{
	BOX_SEND_LEFT = 0x51,
	BOX_SEND_RIGHT = 0x52,
	BOX_SEND_RIGHT_LEFT = 0x53,
	LEFT_REPLY_BOX = 0x54,
	RIGHT_REPLY_BOX = 0x55,
	BOX_HEAD_NUM,
}user_box_uart_head;

typedef enum
{
    BOX_UART_CLOSE = 0x11,
    BOX_UART_OPEN = 0x12,
    BOX_UART_POWEROFF = 0x13,
    BOX_UART_AG_PAIR = 0x14,
    BOX_UART_CLEAR_RESET = 0x1B,
    BOX_UART_BATTERY_INFO = 0x16,
    BOX_UART_BT_STATUS = 0x17,

    BOX_UART_DUT_MODE = 0x18,
    BOX_UART_DLD = 0x19,
    BOX_UART_SHIP_MODE = 0x1A,
    BOX_UART_TWS_PAIR = 0x15,
    BOX_UART_TEST_SUCC = 0x1E,
    BOX_UART_SLEEP_MODE = 0x1F,
    BOX_UART_FREEMAN_MODE = 0x20,

    BOX_UART_CHECK_PEER = 0x21,
    BOX_UART_APP_RESET = 0x22,
    BOX_UART_CLEAR_MOBILE_DEVICCE_RECORD = 0x23,
    BOT_UART_CHARGE_CURRENT = 0x24,
    BOX_UART_CHARGE_CONTROL = 0x25,
    BOX_UART_EXIT_FREEMAN_MODE = 0x26,
    BOX_UART_CHECK_BATT_FULL = 0X1C,
    
    BOX_UART_GET_LOCAL_MAC = 0x91,
    BOX_UART_SET_MAC = 0x92,
    BOX_UART_GET_PEER_ADDR = 0x93,
    BOX_UART_GET_LOCAL_ADDR = 0x94,
    BOX_UART_PUT_IN = 0xC1,
    BOX_UART_PUT_OUT = 0xC2,
    BOX_UART_WRITE_RAMDOM = 0xCB,
    BOX_UART_NUM,
}user_box_uart_cmd;

typedef enum
{
    OUT_CHECKING = 0,
    INING_CHECKING,
}user_box_check_bt_status;

typedef struct
{
    user_box_uart_head box_head;
    user_box_uart_cmd  box_cmd;
    uint8_t box_data_len;
    uint8_t box_data[6];//è¯»macå‘½ä»¤å­˜æ”¾mac
    uint8_t box_tail;
    uint8_t box_crc_l;
    uint8_t box_crc_h;
}user_box_cmd_rsp_mac_s;

typedef struct
{
    user_box_uart_head box_head;
    user_box_uart_cmd  box_cmd;
    uint8_t box_data_len;//å†™macå‘½ä»¤å¢žåŠ äº†lenå­—æ®µ 1byte
    uint8_t box_data;
    uint8_t box_tail;
    uint8_t box_crc_l;
    uint8_t box_crc_h;
}user_box_cmd_rsp_set_mac_s;


typedef struct
{
	user_box_uart_head box_head;
	user_box_uart_cmd  box_cmd;
	//uint8_t box_data_len;
	uint8_t box_data;//ÆÕÍ¨ÃüÁî³¤¶È¹Ì¶¨
	uint8_t box_tail;
    uint8_t box_crc_l;
    uint8_t box_crc_h;
}user_box_cmd_rsp_s;

typedef struct
{
	user_box_uart_head box_head;
	user_box_uart_cmd  box_cmd;
	uint8_t box_data;//ÆÕÍ¨ÃüÁî³¤¶È¹Ì¶¨
	uint8_t box_tail;
}user_box_cmd_rcv_s;


//#define  IBRT_OPEN_BOX_EVENT            (1)
//#define  IBRT_FETCH_OUT_EVENT           (2)
//#define  IBRT_PUT_IN_EVENT              (3)
//#define  IBRT_CLOSE_BOX_EVENT           (4)
typedef enum
{
	OPEN_BOX_ACTION = 1,
    FETCHOUT_BOX_ACTION,
    PUTIN_BOX_ACTION,
    CLOSE_BOX_ACTION,
    TWS_SWITCH_ACTION,
    UNKNOWN_ACTION_ACTION = 0xff,
}box_action_e;

typedef struct
{
	uint8_t box_battery;
	box_action_e box_action;
	bool is_fast_power_off; //true: fast_power_off  false: normal
	bool bt_is_in_box;      //true: in box          false:not in box
	bool bt_peer_in_box;    //true: in box          false:not in box
}user_box_status_s;

void user_box_put_in_event(APP_KEY_STATUS *status, void *param);
void user_box_put_out_event(APP_KEY_STATUS *status, void *param);
void user_box_close_box_event(APP_KEY_STATUS *status, void *param);
void user_box_power_off_event(APP_KEY_STATUS *status, void *param);
void user_box_action_init();
bool user_connect_is_put_out(void);
void user_box_in_out_check(void);
void user_box_check_tws_switch_handle(void);


uint8_t user_box_get_battery(void);


void user_box_enter_bt_pair_event(APP_KEY_STATUS *status, void *param);
void user_box_clear_all_pair_event(APP_KEY_STATUS *status, void *param);
void user_box_enter_dut_event(APP_KEY_STATUS *status, void *param);
void user_open_box_event(APP_KEY_STATUS *status, void *param);

void user_box_init(void);
void user_box_exit(void);

void user_box_set_box_action(box_action_e action);
box_action_e user_box_get_box_action(void);
uint8_t user_box_get_battery(void);
void set_bt_in_box(bool in);
#ifdef __cplusplus
extern "C" {
#endif

bool is_bt_in_box(void);
bool is_bt_peer_in_box(void);
uint8_t user_box_get_level(void);

#ifdef __cplusplus
}
#endif

void set_peer_bt_in_box(bool in);

void user_box_open_box_event(APP_KEY_STATUS *status, void *param);


void user_close_box_clear_cnt(void);

uint8_t user_close_box_check_get_cnt(void);

void user_box_power_off_timer_start(void);
void user_box_power_off_timer_stop(void);

void user_app_role_switch_before_shutdown(void);
bool check_is_open_box_power_on(void);

#endif

