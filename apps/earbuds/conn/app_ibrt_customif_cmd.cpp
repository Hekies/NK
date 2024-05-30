/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
/*****************************header include********************************/
#include "user_apps.h"
#include "app_battery.h"
#include "apps.h"
#include "string.h"
#include "hal_trace.h"
#include "app_tws_ctrl_thread.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_ibrt_customif_cmd.h"
#include "app_ibrt_internal.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "app_dip.h"
#include "a2dp_decoder.h"
#include "app_ibrt_debug.h"
#ifdef __GMA_VOICE__
#include "gma_crypto.h"
#endif

#ifdef BISTO_ENABLED
#include "gsound_custom.h"
#endif

#ifdef DUAL_MIC_RECORDING
#include "app_ai_if.h"
#include "ai_control.h"
#include "app_ai_if.h"
#include "ai_thread.h"
#include "app_recording_handle.h"
#endif

#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif

#ifdef CUSTOMER_APP_BOAT
#include "app_tota_general.h"
#endif

#if !defined(IBRT_UI) && defined(__REPORT_EVENT_TO_CUSTOMIZED_UX__)
#include "app_custom_adapter.h"
#endif
#if defined(SPA_AUDIO_ENABLE)
#include "spa_ext_tws_handler.h"
#endif
#include "user_box.h"
#include "earbud_ux_api.h"
#include "ota_bes.h"
#include "user_flash.h"
#include "user_key.h"
#include "creative_app.h"
#include "earbud_ux_api.h"
#include "user_ble.h"
#ifdef JX29506_BLE
#include "user_ble_communicate.h"
#endif
/*********************external function declaration*************************/
#if defined(ANC_APP)
extern "C" int32_t app_anc_tws_sync_change(uint8_t *buf, uint32_t len);
#endif

#if defined(ANC_ASSIST_ENABLED)
extern "C" int32_t anc_assist_tws_sync_status_change(uint8_t *buf, uint32_t len);
#endif
extern "C" int32_t audio_process_tws_sync_change(uint8_t *buf, uint32_t len);

#if defined(IBRT)

/****************************function defination****************************/
#ifdef __GMA_VOICE__
void app_ibrt_gma_secret_key_sync(uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_GMA_SECRET_KEY, p_buff, length);
}
void app_ibrt_gma_secret_key_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    gma_set_secret_key((char *)p_buff);
}

#endif

#ifdef BISTO_ENABLED
static void app_ibrt_bisto_dip_sync(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_BISTO_DIP_SYNC, p_buff, length);
}

static void app_ibrt_bisto_dip_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    gsound_mobile_type_get_callback(*(MOBILE_CONN_TYPE_E *)p_buff);
}
#endif

#ifdef DUAL_MIC_RECORDING
static void app_ibrt_customif_audio_send(uint8_t* p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    app_recording_send_data_to_master();
}

static void app_ibrt_customif_audio_send_handler(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
    ai_function_handle(CALLBACK_STORE_SLAVE_DATA, (void*)p_buff, length, AI_SPEC_RECORDING, app_ai_get_device_id_from_index(AI_SPEC_RECORDING));
    //LOG_I("%s", __func__);
}

static void app_ibrt_customif_audio_send_done(uint16_t cmdcode, uint16_t rsp_seq, uint8_t* ptrParam,
        uint16_t paramLen)
{
    LOG_I("%s", __func__);
    app_recording_audio_send_done();
}

static void app_ibrt_customif_update_bitrate(uint8_t* p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_UPDATE_BITRATE, p_buff, length);
}

static void app_ibrt_customif_update_bitrate_handler(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
#ifdef VOC_ENCODE_SCALABLE
    SCALABLE_CONFIG_BITRATE_T *info = (SCALABLE_CONFIG_BITRATE_T *)p_buff;
    LOG_I("%s bitrate:%d, cursor:%d", __func__, info->bitrate, info->cursor);

    app_recording_update_scalable_bitrate(info->bitrate, info->cursor);
#endif
}

static void app_ibrt_customif_update_bitrate_done(uint16_t cmdcode, uint16_t rsp_seq, uint8_t* ptrParam,
        uint16_t paramLen)
{
    LOG_I("%s", __func__);
}

static void app_ibrt_customif_report_buf_lvl(uint8_t* p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_REPORT_BUF_LVL, p_buff, length);
}

static void app_ibrt_customif_report_buf_lvl_handler(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
#ifdef VOC_ENCODE_SCALABLE
    app_recording_on_peer_buf_lvl_received(*p_buff);
#endif
}

static void app_ibrt_customif_report_buf_lvl_done(uint16_t cmdcode, uint16_t rsp_seq,
                                                  uint8_t *ptrParam, uint16_t paramLen)
{
    LOG_I("%s", __func__);
}
#endif

#ifdef DUAL_MIC_RECORDING
static void app_ibrt_customif_share_record_info(uint8_t* p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_IBRT_CUSTOM_CMD_RECORD_INFO, p_buff, length);
}

static void app_ibrt_customif_share_record_info_handler(uint16_t rsp_seq, uint8_t* p_buff, uint16_t length)
{
    app_recording_info_slave_received(rsp_seq, p_buff);
}

static void app_ibrt_customif_share_record_info_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
}

static void app_ibrt_customif_share_record_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_recording_info_master_received(p_buff);
}
#endif

#if defined(ANC_APP)
static void app_ibrt_sync_anc_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_ANC_STATUS, p_buff, length);
}

static void app_ibrt_sync_anc_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_anc_tws_sync_change(p_buff, length);
}
#endif

#if defined(PSAP_APP)
static void app_ibrt_sync_psap_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_PSAP_STATUS, p_buff, length);
}

static void app_ibrt_sync_psap_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s] TODO ...", __func__);
}
#endif

#if defined(ANC_ASSIST_ENABLED)
static void app_ibrt_sync_anc_assist_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_ANC_ASSIST_STATUS, p_buff, length);
}

static void app_ibrt_sync_anc_assist_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    anc_assist_tws_sync_status_change(p_buff, length);
}
#endif

#if defined(__BIXBY_VOICE__)
static void app_ibrt_sync_bixby_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SYNC_BIXBY_STATE, p_buff, length);
}

static void app_ibrt_sync_bixby_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_bixby_status_send_handle(p_buff, length);
    tws_ctrl_send_rsp(APP_TWS_CMD_SYNC_BIXBY_STATE, rsp_seq, p_buff, length);
}

static void app_ibrt_sync_bixby_status_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_bixby_status_send_rsp_timeout_handle(p_buff, length);
}

static void app_ibrt_sync_bixby_status_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_bixby_status_send_rsp_handle(p_buff, length);
}
#endif

#if !defined(IBRT_UI) && defined(__REPORT_EVENT_TO_CUSTOMIZED_UX__)
static void app_ibrt_customif_share_info_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SHARE_LINK_INFO, p_buff, length);
}

static void app_ibrt_customif_share_info_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ctm_adpt_tws_share_info_cmd_cb(rsp_seq, p_buff, length);
}

static void app_ibrt_customif_share_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
}

static void app_ibrt_customif_share_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ctm_adpt_tws_share_info_rsp_cb(rsp_seq, p_buff, length);
}
#endif

#ifdef ENABLE_ROLE_SWITCH_MONITOR
static void app_ibrt_customif_role_switch_monitor_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_ROLE_SWITCH_MONITOR, p_buff, length);
}

static void app_ibrt_customif_role_switch_monitor_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
}
#endif

static void app_ibrt_sync_audio_process(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_AUDIO_PROCESS, p_buff, length);
}

static void app_ibrt_sync_audio_process_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    audio_process_tws_sync_change(p_buff, length);
}

static void app_ibrt_customif_control_sbm_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_CONTROL_SBM, p_buff, length);
}

static void app_ibrt_customif_control_sbm_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    SBM_CONTROL_REQ_T* req = (SBM_CONTROL_REQ_T *)p_buff;
    sbm_control_local_scalable_sbm_feature_handler(req->device_id, req->isEnable);

    tws_ctrl_send_rsp(APP_TWS_CMD_CONTROL_SBM, rsp_seq, p_buff, length);
}

static void app_ibrt_customif_control_sbm_wait_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    SBM_CONTROL_REQ_T* req = (SBM_CONTROL_REQ_T *)p_buff;
    sbm_local_scalable_sbm_feature_updated_callback(req->device_id, req->isEnable, false);
}

static void app_ibrt_customif_control_sbm_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    SBM_CONTROL_REQ_T* req = (SBM_CONTROL_REQ_T *)p_buff;
    sbm_local_scalable_sbm_feature_updated_callback(req->device_id, req->isEnable, true);
}

#ifdef CUSTOMER_APP_BOAT
static void app_ibrt_sync_tota_factory_reset(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TOTA_FACTORY_RESET, p_buff, length);
}

__attribute__((weak)) void app_tota_sync_factory_reset_handle(uint8_t *key, uint16_t length)
{

}

static void app_ibrt_sync_tota_factory_reset_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_tota_sync_factory_reset_handle(p_buff, length);
}
#if defined(VOICE_ASSIST_CUSTOM_LEAK_DETECT)
void app_ibrt_sync_tota_leak_deteck(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TOTA_LEAK_DETECT, p_buff, length);
}
void app_ibrt_sync_tota_leak_deteck_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("app_ibrt_sync_tota_leak_deteck_handler");
    app_tota_sync_leak_deteck_handle(p_buff, length);
}
void app_ibrt_tota_send_leak_deteck_status(uint8_t *p_buff, uint16_t length)
{
    LOG_I("app_ibrt_tota_send_leak_deteck_status");
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_TOTA_SEND_LEAK_DETECT_STATUS, p_buff, length);
}

static uint8_t slave_leak_status =0;
void app_ibrt_tota_send_leak_detect_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s",__func__);
    slave_leak_status = *p_buff;
    app_ibrt_send_leak_deteck_status_handle();
}

uint8_t app_ibrt_tota_get_leak_detect_status()
{
    return slave_leak_status;
}
#endif

void app_ibrt_sync_tota_audio_eq(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TOTA_AUDIO_EQ, p_buff, length);
}
void app_ibrt_sync_tota_audio_eq_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_tota_sync_audio_eq_handle(p_buff, length);
}
void app_ibrt_sync_tota_button_settings_control(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TOTA_BUTTON_SETTINGS_CONTROL, p_buff, length);
}
void app_ibrt_sync_tota_button_settings_control_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_tota_general_button_event_info_set(p_buff, length);
}

#endif

#if defined(CUSTOM_BITRATE) && !defined(FREEMAN_ENABLED_STERO)
static void app_ibrt_codec_user_info_sync(uint8_t *p_buff, uint16_t length);
static void app_ibrt_codec_user_info_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
#endif

void app_ibrt_customif_action_status_send_hander(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_customif_led_status_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_gamemode_sync_receive_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_app_cmd_send_sync_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_key_latency_sync_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_tws_connect_info_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
static const app_tws_cmd_instance_t g_ibrt_custom_cmd_handler_table[]=
{
#ifdef GFPS_ENABLED
#if defined(IBRT) && !defined(FREEMAN_ENABLED_STERO)
    {
        APP_TWS_CMD_SHARE_FASTPAIR_INFO,                "SHARE_FASTPAIR_INFO",
        bes_ble_gfps_ibrt_share_fastpair_info,
        bes_ble_gfps_ibrt_share_fastpair_info_received_handler,  0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,          app_ibrt_custom_cmd_rsp_handler_null
    },
#endif
#endif

#ifdef __GMA_VOICE__
    {
        APP_TWS_CMD_GMA_SECRET_KEY,                     "GMA_SECRET_KEY_SYNC",
        app_ibrt_gma_secret_key_sync,
        app_ibrt_gma_secret_key_sync_handler,           0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null
    },
#endif

#ifdef BISTO_ENABLED
    {
        APP_TWS_CMD_BISTO_DIP_SYNC,                     "BISTO_DIP_SYNC",
        app_ibrt_bisto_dip_sync,
        app_ibrt_bisto_dip_sync_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null
    },
#endif

#ifdef DUAL_MIC_RECORDING
    {
        APP_IBRT_CUSTOM_CMD_DMA_AUDIO,                          "TWS_CMD_DMA_AUDIO",
        app_ibrt_customif_audio_send,
        app_ibrt_customif_audio_send_handler,               0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,           app_ibrt_custom_cmd_rsp_handler_null,
        app_ibrt_customif_audio_send_done,
    },
    {
        APP_IBRT_CUSTOM_CMD_UPDATE_BITRATE,                     "TWS_CMD_UPDATE_BITRATE",
        app_ibrt_customif_update_bitrate,
        app_ibrt_customif_update_bitrate_handler,               0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,           app_ibrt_custom_cmd_rsp_handler_null,
        app_ibrt_customif_update_bitrate_done,
    },
    {
        APP_IBRT_CUSTOM_CMD_REPORT_BUF_LVL,                     "TWS_CMD_REPORT_BUF_LVL",
        app_ibrt_customif_report_buf_lvl,
        app_ibrt_customif_report_buf_lvl_handler,               0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,           app_ibrt_custom_cmd_rsp_handler_null,
        app_ibrt_customif_report_buf_lvl_done,
    },
#ifdef DUAL_MIC_RECORDING
    {
        APP_IBRT_CUSTOM_CMD_RECORD_INFO,                        "TWS_CMD_SHARE_RECORD_INFO",
        app_ibrt_customif_share_record_info,
        app_ibrt_customif_share_record_info_handler,            RSP_TIMEOUT_DEFAULT,
        app_ibrt_customif_share_record_info_timeout_handler,    app_ibrt_customif_share_record_info_rsp_handler,
    },
#endif
#endif

#if defined(ANC_APP)
    {
        APP_TWS_CMD_SYNC_ANC_STATUS,                            "SYNC_ANC_STATUS",
        app_ibrt_sync_anc_status,
        app_ibrt_sync_anc_status_handler,                       0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },
#endif

#if defined(PSAP_APP)
    {
        APP_TWS_CMD_SYNC_PSAP_STATUS,                           "SYNC_PSAP_STATUS",
        app_ibrt_sync_psap_status,
        app_ibrt_sync_psap_status_handler,                      0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },
#endif

#if defined(ANC_ASSIST_ENABLED)
    {
        APP_TWS_CMD_SYNC_ANC_ASSIST_STATUS,                     "SYNC_ANC_ASSIST_STATUS",
        app_ibrt_sync_anc_assist_status,
        app_ibrt_sync_anc_assist_status_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },
#endif

    {
        APP_TWS_CMD_SYNC_AUDIO_PROCESS,                         "SYNC_AUDIO_PROCESS",
        app_ibrt_sync_audio_process,
        app_ibrt_sync_audio_process_handler,                    0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },

#if defined(__BIXBY_VOICE__)
    {
        APP_TWS_CMD_SYNC_BIXBY_STATE,                           "SYNC_BIXBY_STATE",
        app_ibrt_sync_bixby_status,
        app_ibrt_sync_bixby_status_handler,                     RSP_TIMEOUT_FAST_ACK,
        app_ibrt_sync_bixby_status_rsp_timeout_handler,         app_ibrt_sync_bixby_status_rsp_handler
    },
#endif
    {
        APP_TWS_CMD_CONTROL_SBM,                                "TWS_CONTROL_SBM",
        app_ibrt_customif_control_sbm_send,
        app_ibrt_customif_control_sbm_cmd_handler,              RSP_TIMEOUT_DEFAULT,
        app_ibrt_customif_control_sbm_wait_rsp_timeout_handler, app_ibrt_customif_control_sbm_rsp_handler
    },

#if !defined(IBRT_UI) && defined(__REPORT_EVENT_TO_CUSTOMIZED_UX__)
    {
        APP_TWS_CMD_SHARE_LINK_INFO,                            "TWS_SHARE_LINK_INFO",
        app_ibrt_customif_share_info_send,
        app_ibrt_customif_share_info_cmd_handler,               RSP_TIMEOUT_DEFAULT,
        app_ibrt_customif_share_info_rsp_timeout_handler,       app_ibrt_customif_share_info_rsp_handler
    },
#endif

#ifdef ENABLE_ROLE_SWITCH_MONITOR
    {
        APP_TWS_CMD_ROLE_SWITCH_MONITOR,                        "TWS_ROLE_SWITCH_MONITOR",
        app_ibrt_customif_role_switch_monitor_send,
        app_ibrt_customif_role_switch_monitor_cmd_handler,      0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,           app_ibrt_custom_cmd_rsp_handler_null
    },
#endif

#ifdef CUSTOMER_APP_BOAT
    {
        APP_TWS_CMD_SYNC_TOTA_FACTORY_RESET,            "SYNC_TOTA_FACTORY_RESET",
        app_ibrt_sync_tota_factory_reset,
        app_ibrt_sync_tota_factory_reset_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null
    },
#if defined(ANC_APP) && defined(VOICE_ASSIST_CUSTOM_LEAK_DETECT)
    {
        APP_TWS_CMD_SYNC_TOTA_LEAK_DETECT,               "SYNC_TOTA_LEAK_DETECK",
        app_ibrt_sync_tota_leak_deteck,
        app_ibrt_sync_tota_leak_deteck_handler,           0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null
    },
    {
        APP_TWS_CMD_TOTA_SEND_LEAK_DETECT_STATUS,         "SNED_TOTA_LEAK_DETECK_STATUS",
        app_ibrt_tota_send_leak_deteck_status,
        app_ibrt_tota_send_leak_detect_status_handler,     0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null
    },
#endif
    {
        APP_TWS_CMD_SYNC_TOTA_AUDIO_EQ,                    "SYNC_TOTA_AUDIO_EQ",
        app_ibrt_sync_tota_audio_eq,
        app_ibrt_sync_tota_audio_eq_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null
    },
    {
        APP_TWS_CMD_SYNC_TOTA_BUTTON_SETTINGS_CONTROL,      "SYNC_TOTA_BUTTON_SETTINGS_CONTROL",
        app_ibrt_sync_tota_button_settings_control,
        app_ibrt_sync_tota_button_settings_control_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null
    },
#endif

#if defined(CUSTOM_BITRATE) && !defined(FREEMAN_ENABLED_STERO)
    {
        APP_IBRT_CUSTOM_CMD_SYNC_CODEC_INFO,                    "CODEC_USER_INFO_SYNC",
        app_ibrt_codec_user_info_sync,
        app_ibrt_codec_user_info_sync_handler,                   0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },
#endif

#if defined(SPA_AUDIO_ENABLE)
    {
        APP_TWS_CMD_SPA_SENS_DATA_SYNC,                    "APP_TWS_CMD_SPA_SENS_DATA_SYNC",
        app_spa_tws_sens_data_sync_snd_handler,
        app_spa_tws_sens_data_sync_rcv_handler,                   0,
        app_ibrt_cmd_rsp_timeout_handler_null,                  app_ibrt_cmd_rsp_handler_null
    },
#endif
	{
		APP_IBRT_CUSTOM_CMD_OTHER,							"TWS_CMD_PARAME",
		app_ibrt_customif_action_status_send,
		app_ibrt_customif_action_status_send_hander,			   0,
		app_ibrt_custom_cmd_rsp_timeout_handler_null,	app_ibrt_custom_cmd_rsp_handler_null
	},
    {
        APP_IBRT_CUSTOM_CMD_LED,                            "TWS_CMD_LED",
        app_ibrt_customif_led_status_send,
        app_ibrt_customif_led_status_send_handler,             0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,   app_ibrt_custom_cmd_rsp_handler_null
    },
    {
        APP_IBRT_CUSTOM_CMD_GAMEMODE_SYNC,                 "TWS_CMD_GAME_MODE",
        app_ibrt_gamemode_cmd_send,
        app_ibrt_gamemode_sync_receive_handler,             0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,   app_ibrt_custom_cmd_rsp_handler_null
    },
    {
        APP_IBRT_APP_CMD_SYNC,                              "APP_CMD_SYNC",
        app_app_cmd_send,
        app_app_cmd_send_sync_handle,             0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,   app_ibrt_custom_cmd_rsp_handler_null
    },
    {
        APP_IBRT_KEY_LATENCY_SYNC,                              "KEY_LATENCY_SYNC",
        app_key_latency_send,
        app_key_latency_sync_handle,             0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,   app_ibrt_custom_cmd_rsp_handler_null
    },
    {
        APP_IBRT_TWS_CONNECT_INFO_SYNC,                              "APP_IBRT_TWS_CONNECT_INFO_SYNC",
        app_tws_connect_info_send,
        app_tws_connect_info_sync_handler,             0,
        app_ibrt_custom_cmd_rsp_timeout_handler_null,   app_ibrt_custom_cmd_rsp_handler_null
    },
};

void app_ibrt_customif_action_status_send(uint8_t *p_buff, uint16_t cmd)
{
    uint8_t action_cmd = cmd;
    uint8_t send_buff[11] = {0};
    uint32_t send_buff32[4] = {0};
    static uint8_t last_bat = 0;
    if (app_tws_ibrt_tws_link_connected())
    {
		if(action_cmd == IN_OUT_BOX_STATUS)
		{
			send_buff[0] = IN_OUT_BOX_STATUS;
			send_buff[1] = is_bt_in_box();
			TRACE(1, "IN_OUT_BOX_STATUS box_status[%d]",send_buff[1]);
			app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTHER,send_buff, sizeof(send_buff));
		}
#ifdef JX_29506_BATTERY_MANAGER
        else if(action_cmd == SYNC_BATTERY_PERCENT)
        {
            if(last_bat != app_battery_get_local_battery_percent())
            {
                send_buff[0] = SYNC_BATTERY_PERCENT;
                send_buff[1] = app_battery_get_local_battery_percent();
                TRACE(0, "app_ibrt_customif_action_status_send,bat:[%d]", send_buff[1]);
                app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTHER, send_buff, sizeof(send_buff));
                last_bat = app_battery_get_local_battery_percent();
            }
        }
#endif //JX_29506_BATTERY_MANAGER
        else if(action_cmd == SYNC_ENTER_SHIP_MODE)
        {
            TRACE(0, "SYNC_ENTER_SHIP_MODE");

            send_buff[0] = SYNC_ENTER_SHIP_MODE;
            if(p_buff == NULL)
            {
                send_buff[1] = true;
            }
            else
            {
                send_buff[1] = false;
                send_buff[2] = p_buff[0];
            }    
            app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTHER, send_buff, sizeof(send_buff));
        }
#ifdef MOD_USER_ROLE_SWITCH
        else if(action_cmd == SYNC_USER_RSSI)
        {
            TRACE(0, "%s SYNC_USER_RSSI", __func__);
            send_buff[0] = SYNC_USER_RSSI;
            send_buff[1] = p_buff[0];
            app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTHER, send_buff, sizeof(send_buff));
        }
#endif
        else if(action_cmd == SYNC_WEARSDK_PROPERTY && p_buff != NULL)
        {
            uint32_t *p_property = (uint32_t *)p_buff;
            send_buff32[0] = SYNC_WEARSDK_PROPERTY;
            send_buff32[1] = p_property[0];
            send_buff32[2] = p_property[1];
            send_buff32[3] = p_property[2];
            TRACE(0, "SYNA_WEARSDK_PROPERTY");
            app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_OTHER, (uint8_t *)send_buff32, sizeof(send_buff32));
        }
    }
}

#ifdef MOD_USER_ROLE_SWITCH
#define RSSI_THRESHOLD_MAX  (-60)
#define RSSI_THRESHOLD_MIN  (-100)
#define USER_ROLE_SWITCH_DEBOUNCE 1
#endif
void app_ibrt_customif_action_status_send_hander(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    static uint8_t last_bat = 0;
    uint8_t battery_query[5] = {0x6A,0x27,0x01,0x00,0x03};
#ifdef MOD_USER_ROLE_SWITCH
    uint8_t peer_rssi = 0;
    static uint8_t user_role_switch_rssi_debounce = 0;
#endif
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    switch(p_buff[0]){
        case IN_OUT_BOX_STATUS:
        TRACE(0,"IN_OUT_BOX_STATUS peer_box_status:%d",p_buff[1]);
        set_peer_bt_in_box(p_buff[1]);
        TRACE(0,"is local bt in box:%d", is_bt_in_box());
        break;
#ifdef JX_29506_BATTERY_MANAGER
        case SYNC_BATTERY_PERCENT:
            TRACE(0,"[app_ibrt_customif_action_status_send_hander]peer battery percent%d", p_buff[1]);
            user_ibrt_struct.app_peer_battery_percent = p_buff[1];
            user_ibrt_struct.app_peer_battery_percent = (user_ibrt_struct.app_peer_battery_percent < 5) ? 5 : user_ibrt_struct.app_peer_battery_percent;
            if(last_bat != user_ibrt_struct.app_peer_battery_percent && p_ibrt_ctrl->nv_role == IBRT_MASTER)
            {
                last_bat = user_ibrt_struct.app_peer_battery_percent;
            }
#ifdef JX29506_BLE 
            UserBatteryOperation_3_Response(battery_query);
#endif
            break;
#endif //JX_29506_BATTERY_MANAGER
        case SYNC_ENTER_SHIP_MODE:
            TRACE(0, "SYNC_ENTER_SHIP_MODE -:%d/%d", p_buff[1], p_buff[2]);
            if(p_buff[1] == true)
            {
                user_set_poweroff_led_indication();
                user_ibrt_struct.earbud_need_enter_shipmode_flag = true;
                app_ship_mode_timer_init();
            }
            else
            {
                if(p_buff[2] == 0x01)
                {
                    if(app_tws_ibrt_tws_link_connected())
                    {
                        user_set_poweroff_led_indication();
                        user_ibrt_struct.earbud_need_enter_shipmode_flag = true;
                        // app_ship_mode_timer_init();
                        user_shutdown_timer_init();
                    }
                }
            }          
            break;
#ifdef MOD_USER_ROLE_SWITCH
        case SYNC_USER_RSSI:
            peer_rssi = p_buff[1];
            TRACE(0, "%s SYNC_USER_RSSI %d", __func__, peer_rssi);
            if(app_tws_is_connected())
            {
                if((peer_rssi <= RSSI_THRESHOLD_MAX) \
                    && (user_ibrt_struct.local_average_rssi >= RSSI_THRESHOLD_MIN) \
                    && (user_ibrt_struct.local_average_rssi > peer_rssi + 20) \
                    && (p_ibrt_ctrl->nv_role == IBRT_MASTER) \
                    && (!app_is_in_ota_mode()))
                {
                    if(user_role_switch_rssi_debounce++ >= USER_ROLE_SWITCH_DEBOUNCE)
                    {
                        user_role_switch_rssi_debounce = 0;
                        TRACE(0,"user_start_tws_role_switch,-------> RSSI");
                        app_ui_user_role_switch(false);
                    }
                }
                else
                {
                    user_role_switch_rssi_debounce = 0;
                }
            }
            break;
#endif

        case SYNC_WEARSDK_PROPERTY:
            nv_userdata_set_update(true);
            // if(app_ibrt_if_is_ui_slave())
            if(app_tws_ibrt_tws_link_connected())
            {
                TRACE(0,"SYNC_WEARSDK_PROPERTY");
                uint32_t *p_property = (uint32_t *)p_buff;
                WearSdkPropertySetUint32(p_property[1], p_property[2], p_property[3]);
            }
            break;

        default:
            break;
    }
}

int app_ibrt_customif_cmd_table_get(void **cmd_tbl, uint16_t *cmd_size)
{
    *cmd_tbl = (void *)&g_ibrt_custom_cmd_handler_table;
    *cmd_size = ARRAY_SIZE(g_ibrt_custom_cmd_handler_table);
    return 0;
}

void app_ibrt_customif_led_status_send(uint8_t *p_buff, uint16_t length)
{
    if(app_tws_ibrt_tws_link_connected())
    {
        TRACE(1, "%s syn led_status[%d]", __func__, user_ibrt_struct.current_led_status);
        app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_LED, &user_ibrt_struct.current_led_status, 1);
    }
    else
        TRACE(0, "TWS_NOT_LINK----------->ERROR!!!");
}

void app_ibrt_customif_led_status_send_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(0, "app_ibrt_customif_led_status_send_handler");
	user_ibrt_struct.partner_led_status = *p_buff;
    app_status_indication_set((APP_STATUS_INDICATION_T) user_ibrt_struct.partner_led_status);
}

void app_ibrt_gamemode_cmd_send(uint8_t *p_buff, uint16_t length)
{
    TRACE(0,"%s  mode: %d music:0 game:1", __func__, *p_buff);
    if(app_tws_ibrt_tws_link_connected())
    {
        app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_GAMEMODE_SYNC, p_buff, 1);
    }
    else
    {
        TRACE(0, "%s TWS_NOT_LINK----------->ERROR!!!", __func__);
    }
}

void app_ibrt_gamemode_sync_receive_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if(*p_buff == GAME_MODE)
    {
        user_ibrt_struct.music_or_game = GAME_MODE;
    }
    else
    {
        user_ibrt_struct.music_or_game = MUSIC_MODE;
    }
    TRACE(0,"%s  mode: %d music:0 game:1", __func__, user_ibrt_struct.music_or_game);
}
void app_app_cmd_send(uint8_t *p_buff, uint16_t length)
{
    TRACE(1,"%s", __func__);
    if(app_tws_ibrt_tws_link_connected())
    {
        app_ibrt_send_cmd_without_rsp(APP_IBRT_APP_CMD_SYNC, p_buff, length);
    }
    else
    {
        TRACE(0, "%s TWS_NOT_LINK----------->ERROR!!!", __func__);
    }
}
void app_app_cmd_send_sync_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(1,"%s", __func__);
    user_ble_received_data_handle((uint8_t *)p_buff, length);
}
void app_key_latency_send(uint8_t *p_buff, uint16_t length)
{
    TRACE(1,"%s", __func__);
    if(app_tws_ibrt_tws_link_connected())
    {
        app_ibrt_send_cmd_without_rsp(APP_IBRT_KEY_LATENCY_SYNC, p_buff, length);
    }
    else
    {
        TRACE(0, "%s TWS_NOT_LINK----------->ERROR!!!", __func__);
    }
}
void app_key_latency_sync_handle(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(1,"%s", __func__);
    if(p_buff[0] == 1)
    {
        ble_cmd_rsp.latency_flag = 1;
        user_switch_game_mode();
    }else{
        ble_cmd_rsp.latency_flag = 0;
        user_switch_normal_mode();
    }
}

void app_tws_connect_info_send(uint8_t *p_buff, uint16_t length)
{
    TRACE(TR_LEVEL_DEBUG, "app_tws_connect_info_send");
    uint32_t tws_connect_buff32[6] = {0};

    if(app_tws_ibrt_tws_link_connected())
    {
        tws_connect_buff32[0] = nv_userdata_get_left_double();
        tws_connect_buff32[1] = nv_userdata_get_right_double();

        tws_connect_buff32[2] = nv_userdata_get_left_triple();
        tws_connect_buff32[3] = nv_userdata_get_right_triple();

        tws_connect_buff32[4] = nv_userdata_get_left_longpress_repeat();
        tws_connect_buff32[5] = nv_userdata_get_right_longpress_repeat();

        DUMP32("%08x ", tws_connect_buff32, sizeof(tws_connect_buff32));
        app_ibrt_send_cmd_without_rsp(APP_IBRT_TWS_CONNECT_INFO_SYNC, (uint8_t *)tws_connect_buff32, sizeof(tws_connect_buff32));
    }
}

void app_tws_connect_info_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TRACE(TR_LEVEL_DEBUG, "app_tws_connect_info_sync_handler");
    DUMP32("%08x ", p_buff, 10);
    uint32_t *receve_buf = (uint32_t *)p_buff;

    nv_userdata_set_left_double(receve_buf[0]);
    user_key_honor_set_left_double(receve_buf[0]);

    nv_userdata_set_right_double(receve_buf[1]);
    user_key_honor_set_right_double(receve_buf[1]);

    nv_userdata_set_left_triple(receve_buf[2]);
    user_key_honor_set_left_triple(receve_buf[2]);

    nv_userdata_set_right_triple(receve_buf[3]);
    user_key_honor_set_right_triple(receve_buf[3]);

    nv_userdata_set_left_longpress_repeat(receve_buf[4]);
    user_key_honor_set_left_longpress_repeat(receve_buf[4]);

    nv_userdata_set_right_longpress_repeat(receve_buf[5]);
    user_key_honor_set_right_longpress_repeat(receve_buf[5]);
}

#if defined(CUSTOM_BITRATE) && !defined(FREEMAN_ENABLED_STERO)
#include "nvrecord_extension.h"
extern void a2dp_avdtpcodec_aac_user_configure_set(uint32_t bitrate,uint8_t user_configure);
extern void a2dp_avdtpcodec_sbc_user_configure_set(uint32_t bitpool,uint8_t user_configure);
extern "C" void app_audio_dynamic_update_dest_packet_mtu_set(uint8_t codec_index, uint8_t packet_mtu, uint8_t user_configure);

void app_ibrt_user_a2dp_info_sync_tws_share_cmd_send(uint8_t *p_buff, uint16_t length)
{
    tws_ctrl_send_cmd(APP_IBRT_CUSTOM_CMD_SYNC_CODEC_INFO, p_buff, length);
}

static void app_ibrt_codec_user_info_sync(uint8_t *p_buff, uint16_t length)
{
    if((app_bt_ibrt_has_mobile_link_connected())){
        app_ibrt_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_SYNC_CODEC_INFO, p_buff, length);
    }
}

static void app_ibrt_codec_user_info_sync_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_custome_codec_t *a2dp_user_config_ptr=(ibrt_custome_codec_t *)p_buff;
    LOG_I("%s %d %d %d",__func__,a2dp_user_config_ptr->aac_bitrate,a2dp_user_config_ptr->sbc_bitpool,a2dp_user_config_ptr->audio_latentcy);
    if((app_bt_ibrt_has_snoop_link_connected())){
        a2dp_avdtpcodec_sbc_user_configure_set(a2dp_user_config_ptr->sbc_bitpool, true);
        a2dp_avdtpcodec_aac_user_configure_set(a2dp_user_config_ptr->aac_bitrate, true); 
        app_audio_dynamic_update_dest_packet_mtu_set(A2DP_AUDIO_CODEC_TYPE_SBC, (a2dp_user_config_ptr->audio_latentcy-USER_CONFIG_SBC_AUDIO_LATENCY_ERROR)/3, true);//sbc
        app_audio_dynamic_update_dest_packet_mtu_set(A2DP_AUDIO_CODEC_TYPE_MPEG2_4_AAC, (a2dp_user_config_ptr->audio_latentcy-USER_CONFIG_AAC_AUDIO_LATENCY_ERROR)/23, true);//aac
        uint32_t lock = nv_record_pre_write_operation();
        nv_record_get_extension_entry_ptr()->codec_user_info.aac_bitrate = a2dp_user_config_ptr->aac_bitrate;
        nv_record_get_extension_entry_ptr()->codec_user_info.sbc_bitpool = a2dp_user_config_ptr->sbc_bitpool;
        nv_record_get_extension_entry_ptr()->codec_user_info.audio_latentcy = a2dp_user_config_ptr->audio_latentcy;
        nv_record_post_write_operation(lock);
        nv_record_flash_flush();
    }
}
#endif

#endif
