/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __TGT_HARDWARE__
#define __TGT_HARDWARE__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_key.h"
#include "hal_aud.h"

//config hwardware codec iir.
#define EQ_HW_DAC_IIR_LIST_NUM              1
#define EQ_HW_ADC_IIR_LIST_NUM              1
#define EQ_HW_IIR_LIST_NUM                  1
#define EQ_SW_IIR_LIST_NUM                  1
#define EQ_HW_FIR_LIST_NUM                  3

#ifdef __TENCENT_VOICE__
extern const char *BT_FIRMWARE_VERSION;
#endif

#if defined(NUTTX_BUILD)
#include "arch/board/board.h"
#else

//pwl

#ifdef __BT_DEBUG_TPORTS__
#define CFG_HW_PWL_NUM (0)
#else
#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
#define CFG_HW_PWL_NUM (0)
#else
#ifdef JX_29506_LED
#define CFG_HW_PWL_NUM (1)
#else
#define CFG_HW_PWL_NUM (0)
#endif //JX_29506_LED
#endif
#endif

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_pinmux_pwl[CFG_HW_PWL_NUM];
#ifdef __APP_USE_LED_INDICATE_IBRT_STATUS__
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_ibrt_indication_pinmux_pwl[3];
#endif

#ifdef __KNOWLES
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_pinmux_uart[2];
#endif

//adckey define
#define CFG_HW_ADCKEY_NUMBER 0
#define CFG_HW_ADCKEY_BASE 0
#define CFG_HW_ADCKEY_ADC_MAXVOLT 1000
#define CFG_HW_ADCKEY_ADC_MINVOLT 0
#define CFG_HW_ADCKEY_ADC_KEYVOLT_BASE 130
extern const uint16_t CFG_HW_ADCKEY_MAP_TABLE[CFG_HW_ADCKEY_NUMBER];

#define BTA_AV_CO_SBC_MAX_BITPOOL  39
#define MAX_AAC_BITRATE (128*1024)

#ifdef __BT_DEBUG_TPORTS__
#ifdef TPORTS_KEY_COEXIST
#define CFG_HW_GPIOKEY_NUM (2)
#else
#define CFG_HW_GPIOKEY_NUM (0)
#endif
#else
//gpiokey define
#ifdef IS_MULTI_AI_ENABLED
#define CFG_HW_GPIOKEY_NUM (3)
#elif BES_AUDIO_DEV_Main_Board_9v0
#define CFG_HW_GPIOKEY_NUM (6)
#else
#ifdef JX_29506_KEY_FUNC
#define CFG_HW_GPIOKEY_NUM (1)
#else
#define CFG_HW_GPIOKEY_NUM (3)
#endif //JX_29506_KEY_FUNC
#endif
#endif
#endif

extern const struct HAL_KEY_GPIOKEY_CFG_T cfg_hw_gpio_key_cfg[CFG_HW_GPIOKEY_NUM];

// Notes: the real CFG_ADC_DC_CALIB_CH_NUM need be equal to the real calibrate mic number!!!
#define CFG_ADC_DC_CALIB_MIC_DEV           (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#define CFG_ADC_DC_CALIB_CH_NUM            (AUD_CHANNEL_NUM_2)

#define PSAP_COEF_LIST_NUM                  (1)

#define HWLIMITER_PARA_LIST_NUM             (1)
//#define ANC_TALK_THROUGH

// audio codec
#define CFG_HW_AUD_INPUT_PATH_NUM           5
extern const struct AUD_IO_PATH_CFG_T cfg_audio_input_path_cfg[CFG_HW_AUD_INPUT_PATH_NUM];

//tws&stereo select : tws use ch0 , stereo use ch0|ch1
#if defined(FREEMAN_ENABLED_STERO)
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0)
#endif

#define CFG_HW_AUD_SIDETONE_MIC_DEV         (AUD_CHANNEL_MAP_CH0)
#define CFG_HW_AUD_SIDETONE_GAIN_DBVAL      (-20)

//bt config
extern const char *BT_LOCAL_NAME;
extern const char *BLE_DEFAULT_NAME;
extern uint8_t ble_global_addr[6];
extern uint8_t bt_global_addr[6];

#define CODEC_SADC_VOL (12)

extern const struct CODEC_DAC_VOL_T codec_dac_vol[TGT_VOLUME_LEVEL_QTY];
extern const struct CODEC_DAC_VOL_T codec_dac_a2dp_vol[TGT_VOLUME_LEVEL_QTY];
extern const struct CODEC_DAC_VOL_T codec_dac_hfp_vol[TGT_VOLUME_LEVEL_QTY];

#define CFG_AUD_EQ_IIR_NUM_BANDS (4)

//battery info
#define APP_BATTERY_MIN_MV (3200)
#define APP_BATTERY_PD_MV   (3100)

#define APP_BATTERY_MAX_MV (4200)

extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_enable_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_detecter_cfg;
extern const struct HAL_IOMUX_PIN_FUNCTION_MAP app_battery_ext_charger_indicator_cfg;

typedef struct
{
    bool power_on_is_right;

    uint8_t local_sw_version[2];
    uint8_t peer_sw_version[2];
    uint8_t local_sw_version_string[15];
    uint8_t peer_sw_version_string[15];

    bool app_anc_switch_waitting_on;
    bool app_shutdown_flag;
    bool is_in_tws_pair_mode;
    bool is_key_enter_pair;

    uint8_t current_led_status;
    uint8_t partner_led_status;

    bool have_mobile_list;
    bool have_tws_list;

    uint16_t app_local_battery;
    uint16_t app_peer_battery;

    uint8_t local_batt_level;
    uint8_t peer_batt_level;

    uint8_t open_close_box_flag;
    uint8_t chargefull_cnt;


    bool bt_is_hfp_profile_connected;
    bool linkloss_report_once_flag;
    bool drop_5v_flag;  //WYJ 20201127 +++
    bool put_in_check_enable;
    bool bt_drv_has_inited;
    bool spp_tota_gen_connected;
    uint8_t store_anc_status;

    uint8_t fade_status;
    uint8_t fade_count;         // caishaoxin 20211118 淡入淡出计数
    uint8_t fade_timer_count;   // caishaoxin 20211118 15秒退�?
    bool anc_switch_audio_prompt_needed;
    bool low_battery_power_off;
    bool long_press_up_execute;
    bool is_right_ear_triggered;
    bool key_power_off_flag;
    bool disconnected_report_once_flag;  //WYJ 20201106 +++
    bool hfp_ring_stop_flag;
    bool close_enc_flag;
    bool music_mute_when_pop_pause;
    bool low_bat_report_local;
    bool linkloss_flag;
    uint8_t anc_mode;
    uint8_t awareness_value;

    bool skt832x_ok;
    bool local_key;
    bool w2101_ok;
    uint8_t right_addr[6];
    uint8_t left_addr[6];
    bool disconnect_tone_flag;
    bool game_mode;
    bool music_mode;
    bool single_uart_state;
    bool factory_knock_test_flag;
    bool factory_wear_test_flag;
    bool factory_get_ps_data_flag;
    int lhdc_license_key;
    bool factory_knock_enable;
#ifdef MOD_USER_ROLE_SWITCH
    int8_t tws_rssi;
    int8_t mobile_rssi;
    int8_t snoop_rssi;
    bool out_of_range_flag;
#endif
    bool local_in_ear;
    bool peer_in_ear;
    bool slave_in_pairing;
    bool is_pairing_audio_played;
    uint8_t anc_shutdown_count;
    bool open_box_recconnect_flag;
    uint8_t promt_voice_level;
    uint8_t sensor_ratio;
    bool need_update_bt_name_flag;
    uint8_t custom_env_gain;
    bool custom_led_onff;
    uint8_t custom_in_out_ear_control;
    bool connect_mobile_flag;
    bool user_wear_tt_mod_last;
    bool user_wear_normal_mod_last;
    bool uart_poweroff_flag;
    bool power_off_on_going;
    bool flite_disconn_promt_report;
    bool calib_batt_flag;
    uint8_t TWS_addr[6];
} APP_COMMON_VALUE; 

extern APP_COMMON_VALUE user_ibrt_struct;

#ifdef __cplusplus
}
#endif

#endif
