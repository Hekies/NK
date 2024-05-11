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
#ifndef __APP_IBRT_IF_CUSTOM_CMD__
#define __APP_IBRT_IF_CUSTOM_CMD__

#include "app_ibrt_custom_cmd.h"

#define app_ibrt_custom_cmd_rsp_timeout_handler_null   (0)
#define app_ibrt_custom_cmd_rsp_handler_null           (0)
#define app_ibrt_custom_cmd_rx_handler_null            (0)

typedef enum
{
    APP_TWS_CMD_SHARE_FASTPAIR_INFO = APP_IBRT_CMD_BASE|APP_IBRT_CUSTOM_CMD_PREFIX|0x01,
    APP_TWS_CMD_GMA_SECRET_KEY      = APP_IBRT_CMD_BASE|APP_IBRT_CUSTOM_CMD_PREFIX|0x02,
    APP_TWS_CMD_BISTO_DIP_SYNC      = APP_IBRT_CMD_BASE|APP_IBRT_CUSTOM_CMD_PREFIX|0x03,
    APP_IBRT_CUSTOM_CMD_DMA_AUDIO     = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x04,
    APP_IBRT_CUSTOM_CMD_UPDATE_BITRATE= APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x05,
    APP_IBRT_CUSTOM_CMD_REPORT_BUF_LVL= APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x06,
    APP_TWS_CMD_SYNC_ANC_STATUS         = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x07,
    APP_TWS_CMD_SYNC_PSAP_STATUS        = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x08,
    APP_TWS_CMD_SYNC_ANC_ASSIST_STATUS  = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x09,
    APP_TWS_CMD_SYNC_AUDIO_PROCESS      = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0A,
    APP_TWS_CMD_NOTIFY_SLAVE_MAX_LINK_CHANGE = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0B,
    APP_TWS_CMD_CONTROL_SBM             = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0C,
    APP_TWS_CMD_SYNC_BIXBY_STATE        = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0D,
    APP_TWS_CMD_SHARE_LINK_INFO         = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0E,
    APP_TWS_CMD_ROLE_SWITCH_MONITOR     = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x0F,
    APP_TWS_CMD_SYNC_TOTA_FACTORY_RESET = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x10,
    APP_TWS_CMD_SYNC_TOTA_LEAK_DETECT = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x11,
    APP_TWS_CMD_TOTA_SEND_LEAK_DETECT_STATUS = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x12,
    APP_TWS_CMD_SYNC_TOTA_AUDIO_EQ = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x13,
    APP_TWS_CMD_SYNC_TOTA_BUTTON_SETTINGS_CONTROL = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x14,
    APP_IBRT_CUSTOM_CMD_SYNC_CODEC_INFO  = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x14,
    APP_IBRT_CUSTOM_CMD_RECORD_INFO   = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x15,
    APP_TWS_CMD_SPA_SENS_DATA_SYNC = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x20,
    APP_IBRT_CUSTOM_CMD_OTHER = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x21,
    //new customer cmd add here
    APP_IBRT_CUSTOM_CMD_LED = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x22,
    APP_IBRT_CUSTOM_CMD_GAMEMODE_SYNC = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x23,
    APP_IBRT_APP_CMD_SYNC = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x24,
    APP_IBRT_KEY_LATENCY_SYNC = APP_IBRT_CMD_BASE | APP_IBRT_CUSTOM_CMD_PREFIX | 0x25,
} app_ibrt_custom_cmd_code_e;

typedef enum{
	IN_OUT_BOX_STATUS = 0,
#ifdef JX_29506_BATTERY_MANAGER
    SYNC_BATTERY_PERCENT,
#endif //JX_29506_BATTERY_MANAGER
    SYNC_ENTER_SHIP_MODE,
    SYNC_USER_AUIO_PROMPT,
    SYNC_USER_RSSI,
    SYNC_TWS_CONNECT_SYNC_INFO,
    SYNC_WEARSDK_PROPERTY,
}
ACTION_CMD_E;

#ifdef CUSTOM_BITRATE
typedef struct
{
    uint32_t aac_bitrate;
    uint32_t sbc_bitpool;
    uint32_t audio_latentcy;
} ibrt_custome_codec_t; 


#ifdef FREEMAN_ENABLED_STERO
//stereo 150ms audio latency by default
#define USER_CONFIG_DEFAULT_AUDIO_LATENCY (150)
#else
//tws 280ms audio latency by default
#define USER_CONFIG_DEFAULT_AUDIO_LATENCY (280)
#endif

#define USER_CONFIG_SBC_AUDIO_LATENCY_ERROR (0)
#define USER_CONFIG_AAC_AUDIO_LATENCY_ERROR (0)

#define USER_CONFIG_MIN_AAC_BITRATE (197*1024)
#define USER_CONFIG_MAX_AAC_BITRATE (256*1024)
#define USER_CONFIG_DEFAULT_AAC_BITRATE USER_CONFIG_MAX_AAC_BITRATE

#define USER_CONFIG_MIN_SBC_BITPOOL (41)
#define USER_CONFIG_MAX_SBC_BITPOOL (53)
#define USER_CONFIG_DEFAULT_SBC_BITPOOL USER_CONFIG_MAX_SBC_BITPOOL

#endif

#endif
