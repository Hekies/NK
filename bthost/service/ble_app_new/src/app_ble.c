/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifdef BLE_HOST_SUPPORT
#undef MOUDLE
#define MOUDLE APP_BLE
#include "app_ble.h"
#include "app_a2dp.h"
#include "app_hfp.h"
#include "app_bt.h"
#include "nvrecord_ble.h"
#include "bt_drv_reg_op.h"
#include "hci_i.h"
#ifdef IBRT
#include "app_ibrt_internal.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_conn_api.h"
#if BLE_AUDIO_ENABLED
#include "app_ui_api.h"
#endif
#endif

extern bool app_is_power_off_in_progress(void);
static void app_ble_impl_refresh_adv(void);
#if (BLE_AUDIO_ENABLED)
bool aob_conn_start_adv(bool br_edr_support, ble_bdaddr_t *peer_addr);
#endif

static ble_global_t g_ble_global;

ble_global_t *ble_get_global(void)
{
    return &g_ble_global;
}

void app_ble_core_evt_cb_register(APP_BLE_CORE_EVENT_CALLBACK cb)
{
    ble_global_t *g = ble_get_global();
    g->ble_core_evt_cb = cb; // app_ble_core_evt_cb_p
}

void app_ble_core_register_global_handler_ind(APP_BLE_CORE_GLOBAL_HANDLER_FUNC handler)
{
    ble_global_t *g = ble_get_global();
    g->ble_global_handler = handler; // g_ble_core_global_handler_ind
}

void app_sec_reg_dist_lk_bit_set_callback(set_rsp_dist_lk_bit_field_func callback)
{
    ble_global_t *g = ble_get_global();
    g->dist_lk_set_cb = callback;
}

void *app_sec_reg_dist_lk_bit_get_callback(void)
{
    ble_global_t *g = ble_get_global();
    return g->dist_lk_set_cb;
}

void app_ble_register_ia_exchanged_callback(smp_identify_addr_exch_complete callback)
{
    ble_global_t *g = ble_get_global();
    g->smp_ia_exchanged_cb = callback;
}

void app_ble_mtu_exec_ind_callback_register(app_ble_mtu_exch_cb_t cb)
{
    ble_global_t *g = ble_get_global();
    g->ble_link_mtu_exch_ind_callback = cb;
}

void app_ble_mtu_exec_ind_callback_deregister(void)
{
    ble_global_t *g = ble_get_global();
    g->ble_link_mtu_exch_ind_callback = NULL;
}

uint8_t app_ble_own_addr_type(void)
{
    const gap_local_info_t *local = gap_local_info();
    bt_addr_type_t own_addr_type = BT_ADDR_TYPE_PUBLIC;
    if (local->use_random_identity_address)
    {
        own_addr_type = BT_ADDR_TYPE_RANDOM;
    }
    return own_addr_type;
}

static bt_addr_type_t app_ble_get_own_addr_type(uint8_t ia_rpa_npa)
{
    const gap_local_info_t *local = gap_local_info();
    bt_addr_type_t own_addr_type = app_ble_own_addr_type();

    CO_LOG_MAIN_S_3(BT_STS_OWN_ADDRESS_TYPE, OWNT, local->use_random_identity_address, local->address_reso_support, ia_rpa_npa);

    if (ia_rpa_npa == APP_GAPM_GEN_RSLV_ADDR && local->address_reso_support)
    {
        own_addr_type = (bt_addr_type_t)(own_addr_type + 2);
    }

    return own_addr_type;
}

bool app_ble_get_peer_solved_addr(uint8_t conidx, ble_bdaddr_t* p_addr)
{
    ble_bdaddr_t peer_bdaddr;
    bt_bdaddr_t zero_bdaddr = {{0}};

    peer_bdaddr = gap_get_peer_resolved_address(gap_zero_based_ble_conidx_as_hdl(conidx));
    if (memcmp(peer_bdaddr.addr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
    {
        return false;
    }

    if (p_addr)
    {
        *p_addr = peer_bdaddr;
    }

    return true;
}

ble_bdaddr_t app_get_current_ble_addr(void)
{
    return gap_local_identity_address(app_ble_own_addr_type());
}

ble_bdaddr_t app_ble_get_local_identity_addr(uint8_t conidx)
{
    ble_bdaddr_t ble_ia_addr;
    gap_conn_item_t *conn = NULL;

    conn = gap_get_conn_item(gap_conn_idx_as_hdl(conidx));
    if (conn)
    {
        ble_ia_addr = gap_conn_own_identity_address(conn);
    }
    else
    {
        ble_ia_addr = gap_local_identity_address(app_ble_own_addr_type());
    }

    return ble_ia_addr;
}

const uint8_t *app_ble_get_local_rpa_addr(uint8_t conidx)
{
    gap_conn_item_t *conn = gap_get_conn_item(gap_conn_idx_as_hdl(conidx));
    if (conn && (conn->own_addr_type == BT_ADDR_TYPE_PUB_IA || conn->own_addr_type == BT_ADDR_TYPE_RND_IA))
    {
        return conn->own_rpa.address;
    }
    else
    {
        return gap_local_host_rpa()->address;
    }
}

static void app_ble_read_local_rpa_cmpl(uint16_t cmd_opcode, struct hci_cmd_evt_param_t *param)
{
    struct hci_le_read_local_rpa_cmpl *cmpl = (struct hci_le_read_local_rpa_cmpl *)param->cmpl_event;
    if (cmpl->status == HCI_ERROR_NO_ERROR)
    {
        gap_local_info_t *local = gap_local_info();
        local->host_local_rpa = *((bt_bdaddr_t *)cmpl->local_rpa);
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_STATUS, cmpl->status);
    }
}

void app_ble_read_local_rpa_addr(bt_addr_type_t addr_type, const bt_bdaddr_t *peer_addr)
{
    gap_read_local_rpa(addr_type, peer_addr, app_ble_read_local_rpa_cmpl, NULL);
}

bool app_ble_is_remote_mobile_connected(const ble_bdaddr_t *p_addr)
{
    gap_conn_item_t *conn = NULL;
    conn = gap_get_conn_by_le_address((bt_addr_type_t)p_addr->addr_type, (bt_bdaddr_t *)p_addr->addr);
    return (conn != NULL);
}

uint8_t app_ble_connection_count(void)
{
    return gap_count_ble_connections();
}

bool app_is_arrive_at_max_ble_connections(void)
{
    return app_ble_connection_count() >= BLE_CONNECTION_MAX;
}

bool app_ble_is_any_connection_exist(void)
{
    return app_ble_connection_count() > 0;
}

bool app_ble_is_connection_on(uint8_t index)
{
    return gap_get_conn_item(gap_zero_based_ble_conidx_as_hdl(index)) != NULL;
}

uint16_t app_ble_get_conhdl_from_conidx(uint8_t conidx)
{
    return gap_conn_hdl(gap_zero_based_conidx_to_ble_conidx(conidx));
}

void app_ble_set_white_list(BLE_WHITE_LIST_USER_E user, ble_bdaddr_t *bdaddr, uint8_t size)
{
    CO_LOG_MAIN_S_3(BT_STS_SET_FILTER_LIST, STFL, (user<<16)|size, bdaddr->addr_type,
        (bdaddr->addr[0]<<24)|(bdaddr->addr[1]<<16)|(bdaddr->addr[2]<<8)|bdaddr->addr[5]);
    gap_filter_list_clear();
    gap_filter_list_add_user_item(user, bdaddr, size);
}

void app_ble_clear_white_list(BLE_WHITE_LIST_USER_E user)
{
    gap_filter_list_remove_user_item(user);
}

void app_ble_clear_all_white_list(void)
{
    gap_filter_list_clear();
}

void app_ble_add_dev_to_rpa_list_in_controller(const ble_bdaddr_t *ble_addr, const uint8_t *irk)
{
    gap_resolving_list_add((bt_addr_type_t)ble_addr->addr_type, (bt_bdaddr_t *)ble_addr->addr, irk, true);
}

void app_ble_send_security_req(uint8_t conidx)
{
    gap_start_authentication(gap_zero_based_ble_conidx_as_hdl(conidx));
}

void app_ble_data_fill_enable(BLE_ADV_USER_E user, bool enable)
{
    ble_global_t *g = ble_get_global();
    if (user < BLE_ADV_USER_NUM)
    {
        g->data_fill_enable[user] = enable;
    }
}

void app_ble_register_data_fill_handle(BLE_ADV_USER_E user, BLE_DATA_FILL_FUNC_T func, bool enable)
{
    ble_global_t *g = ble_get_global();
    if (user < BLE_ADV_USER_NUM)
    {
        g->data_fill_func[user] = func;
    }
}

bool ble_adv_is_allowed(void)
{
    if (!gap_stack_is_ready())
    {
        return false;
    }

    if (app_is_power_off_in_progress())
    {
        return false;
    }

#ifndef CUSTOMER_DEFINE_ADV_DATA
    if (ble_get_global()->adv_force_disabled)
    {
        CO_LOG_ERR_1(BT_STS_ADV_FORCE_DISABLED, ble_get_global()->adv_force_disabled);
        return false;
    }
#endif

#if ((BLE_AUDIO_ENABLED == 0) && (!defined SASS_ENABLED)) && defined(BT_HFP_SUPPORT)
    if (btapp_hfp_is_sco_active())
    {
        return false;
    }
#endif

    if (app_is_arrive_at_max_ble_connections())
    {
        CO_LOG_WAR_0(BT_STS_REACH_MAX_NUMBER);
        return false;
    }

    return true;
}

void app_ble_dt_set_flags(gap_adv_param_t *adv_param, bool simu_bredr_support)
{
    uint8_t discoverable_mode = GAP_FLAGS_LE_NON_DISCOVERABLE_MODE;

    if (adv_param->connectable || adv_param->scannable)
    {
        discoverable_mode = adv_param->fast_advertising ? GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE :
            GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE;
    }
    else
    {
        discoverable_mode = GAP_FLAGS_LE_NON_DISCOVERABLE_MODE;
    }

    if (discoverable_mode && adv_param->start_bg_advertising)
    {
        discoverable_mode = GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE;
    }

    gap_dt_add_flags(&adv_param->adv_data, discoverable_mode, simu_bredr_support);
}

void app_ble_dt_set_local_name(gap_adv_param_t *adv_param)
{
    if (!gap_dt_buf_find_type(&adv_param->adv_data, GAP_DT_SHORT_LOCAL_NAME, GAP_DT_COMPLETE_LOCAL_NAME))
    {
        gap_dt_add_local_le_name(&adv_param->adv_data, adv_param->use_legacy_pdu);
    }
}

static void app_ble_clean_adv_param(gap_adv_param_t *adv_param)
{
    gap_dt_buf_clear(&adv_param->adv_data);
    gap_dt_buf_clear(&adv_param->scan_rsp_data);
    memset(adv_param, 0, sizeof(gap_adv_param_t));
}

static ble_adv_activity_t *app_ble_find_adv_activity(uint8_t adv_handle)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    int activity_count = ARRAY_SIZE(g->adv);
    int i = 0;

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return NULL;
    }

    for (; i < activity_count; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == adv_handle)
        {
            return adv;
        }
    }

    return NULL;
}

bool app_ble_check_device_master_role(void)
{
#if defined(IBRT)
#if defined(FREEMAN_ENABLED_STERO)
    return true;
#else
    if (app_ibrt_conn_is_freeman_mode())
    {
        return true;
    }
    return (app_ibrt_conn_get_ui_role() != TWS_UI_SLAVE);
#endif
#else
    return true;
#endif
}

static void app_ble_connection_encrypted(gap_conn_param_t *encrpted)
{
    if (app_ble_check_device_master_role())
    {
#if defined(ANCC_ENABLED)
        ble_ancc_start_discover(encrpted->connhdl);
#endif

#if defined(BLE_HID_HOST)
        ble_hid_host_start_discover(encrpted->connhdl);
#endif

#if defined (BLE_IAS_ENABLED)
        ble_iac_start_discover(encrpted->connhdl);
#endif
    }
}

// bit mask of the existing conn param modes
static uint32_t existingBleConnParamModes[BLE_CONNECTION_MAX] = {0};

// interval in the unit of 1.25ms
static const BLE_CONN_PARAM_CONFIG_T ble_conn_param_config[BLE_CONN_PARAM_MODE_NUM] =
{
    // default value: for the case of BLE just connected and the BT idle state
    {BLE_CONN_PARAM_MODE_DEFAULT, BLE_CONN_PARAM_PRIORITY_NORMAL, 36, 36, 0},

    {BLE_CONN_PARAM_MODE_AI_STREAM_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL1, 16, 16, 0},

    {BLE_CONN_PARAM_MODE_A2DP_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL0, 48, 48, 0},

    {BLE_CONN_PARAM_MODE_HFP_ON, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL2, 48, 48, 0},

    {BLE_CONN_PARAM_MODE_OTA, BLE_CONN_PARAM_PRIORITY_HIGH, 12, 12, 0},

    {BLE_CONN_PARAM_MODE_OTA_SLOWER, BLE_CONN_PARAM_PRIORITY_HIGH, 20, 20, 0},

    {BLE_CONN_PARAM_MODE_SNOOP_EXCHANGE, BLE_CONN_PARAM_PRIORITY_HIGH, 8, 24, 0},

    // BAP Spec Table 8.4
    {BLE_CONN_PARAM_MODE_SVC_DISC, BLE_CONN_PARAM_PRIORITY_ABOVE_NORMAL2, 8, 24, 0},

    {BLE_CONN_PARAM_MODE_ISO_DATA, BLE_CONN_PARAM_PRIORITY_HIGH, 48, 48, 0},
    // TODO: add mode cases if needed
};

typedef struct {
    BLE_CONN_PARAM_MODE_E mode;
    bool enable;
} app_ble_updata_conn_param_t;

static bool app_ble_update_conn_foreach(gap_conn_item_t *conn, void *priv)
{
    app_ble_updata_conn_param_t *p = (app_ble_updata_conn_param_t *)priv;
    app_ble_update_conn_param_mode_of_specific_connection(conn->con_idx, p->mode, p->enable);
    return gap_continue_loop;
}

void app_ble_update_conn_param_mode(BLE_CONN_PARAM_MODE_E mode, bool enable)
{
    app_ble_updata_conn_param_t param = {0};
    param.mode = mode;
    param.enable = enable;
    gap_conn_foreach(app_ble_update_conn_foreach, &param);
}

void app_ble_reset_conn_param_mode(uint8_t con_idx)
{
    uint8_t conidx = gap_zero_based_conidx(con_idx);
    existingBleConnParamModes[conidx] = 0;
}

void app_ble_update_conn_param_mode_of_specific_connection(uint8_t con_idx, BLE_CONN_PARAM_MODE_E mode, bool enable)
{
#ifdef IS_INITIATIVE_BLE_UPDATE_PARAMETER_DISABLED
    return;
#endif

    gap_update_params_t params = {0};
    const BLE_CONN_PARAM_CONFIG_T *pConfig = &ble_conn_param_config[mode];
    uint8_t conidx = gap_zero_based_conidx(con_idx);
    uint32_t index = 0;

    CO_LOG_INFO_4(BT_STS_CONN_STATUS, conidx, existingBleConnParamModes[conidx], mode, enable);

    if (enable)
    {
        if (existingBleConnParamModes[conidx] & (1 << mode))
        {
            // already existing, directly return
            return;
        } else {
            // update the bit-mask
            existingBleConnParamModes[conidx] |= (1 << mode);
            // not existing yet, need to go throuth the existing params to see whether
            // we need to update the param
            for (index = 0; index < ARRAY_SIZE(ble_conn_param_config); index++)
            {
                if (((uint32_t)1 << ble_conn_param_config[index].ble_conn_param_mode) &
                    existingBleConnParamModes[conidx])
                {
                    if (ble_conn_param_config[index].priority > pConfig->priority)
                    {
                        // one of the exiting param has higher priority than this one,
                        // so do nothing but update the bit-mask
                        return;
                    }
                }
            }
            // no higher priority conn param existing, so we need to apply this one
        }
    }
    else
    {
        // doesn't exist, directly return
        if (!(existingBleConnParamModes[conidx] & (1 << mode)))
        {
            return;
        }
        else
        {
            uint8_t priorityDisabled = pConfig->priority;
            // update the bit-mask
            existingBleConnParamModes[conidx] &= (~(1 << mode));

            if (0 == existingBleConnParamModes[conidx])
            {
                // restore to the default CI
                pConfig = &ble_conn_param_config[0];
                goto label_update;
            }

            pConfig = NULL;
            // existing, need to apply for the highest priority conn param
            for (index = 0; index < ARRAY_SIZE(ble_conn_param_config); index++)
            {
                if ((( uint32_t )1 << ( uint8_t )ble_conn_param_config[index].ble_conn_param_mode) &
                    existingBleConnParamModes[conidx])
                {
                    if (NULL != pConfig)
                    {
                        if (ble_conn_param_config[index].priority > pConfig->priority)
                        {
                            pConfig = &ble_conn_param_config[index];
                        }
                    }
                    else
                    {
                        pConfig = &ble_conn_param_config[index];
                    }
                }
            }

            if (pConfig && priorityDisabled < pConfig->priority) {
                // The priority of the disabled mode is less than that of the existing one,
                // indicating that it is already latest
                return;
            }
        }
    }

label_update:
    params.conn_interval_min_1_25ms = pConfig->conn_interval_min;
    params.conn_interval_max_1_25ms = pConfig->conn_interval_max;
    params.max_peripheral_latency = pConfig->conn_slave_latency_cnt;
    gap_update_le_conn_parameters(gap_zero_based_ble_conidx_as_hdl(conidx), &params);
}

#ifdef GFPS_ENABLED
uint8_t delay_update_conidx = GAP_INVALID_CONIDX;
#define FP_DELAY_UPDATE_BLE_CONN_PARAM_TIMER_VALUE (10000)
osTimerId fp_update_ble_param_timer = NULL;
static void fp_update_ble_connect_param_timer_handler(void const *param);
osTimerDef (FP_UPDATE_BLE_CONNECT_PARAM_TIMER, (void (*)(void const *))fp_update_ble_connect_param_timer_handler);
extern uint8_t amgr_is_bluetooth_sco_on (void);

static void fp_update_ble_connect_param_timer_handler(void const *param)
{
    if (delay_update_conidx != GAP_INVALID_CONIDX)
    {
        if (amgr_is_bluetooth_sco_on())
        {
            app_ble_update_conn_param_mode_of_specific_connection(delay_update_conidx, BLE_CONN_PARAM_MODE_HFP_ON, true);
        }
        else
        {
            app_ble_update_conn_param_mode_of_specific_connection(delay_update_conidx, BLE_CONN_PARAM_MODE_DEFAULT, true);
        }

        delay_update_conidx = GAP_INVALID_CONIDX;
    }
}

void fp_update_ble_connect_param_start(uint8_t ble_conidx)
{
    if (delay_update_conidx != GAP_INVALID_CONIDX)
    {
        return;
    }

    if (fp_update_ble_param_timer == NULL)
    {
        fp_update_ble_param_timer = osTimerCreate(osTimer(FP_UPDATE_BLE_CONNECT_PARAM_TIMER), osTimerOnce, NULL);
        if (fp_update_ble_param_timer == NULL)
        {
            return;
        }
    }

    delay_update_conidx = ble_conidx;
    osTimerStart(fp_update_ble_param_timer, FP_DELAY_UPDATE_BLE_CONN_PARAM_TIMER_VALUE);
}

void fp_update_ble_connect_param_stop(uint8_t ble_conidx)
{
    if (delay_update_conidx == ble_conidx)
    {
        if (fp_update_ble_param_timer)
        {
            osTimerStop(fp_update_ble_param_timer);
        }
        delay_update_conidx = GAP_INVALID_CONIDX;
    }
}
#endif

static void app_ble_conn_param_update_req(gap_conn_update_req_t *update_req)
{
    bool accept = true;
    uint16_t conn_interval_min_1_25ms = update_req->params_req.conn_interval_min_1_25ms;
    uint32_t conn_interval_min_us = conn_interval_min_1_25ms * 1250;

#ifdef GFPS_ENABLED
    //make sure ble cnt interval is not less than 15ms, in order to prevent bt collision
    if (conn_interval_min_us < 15000)
    {
        fp_update_ble_connect_param_start(gap_zero_based_conidx(update_req->con_idx));
    }
    else
    {
        fp_update_ble_connect_param_stop(gap_zero_based_conidx(update_req->con_idx));
    }
#else
    bool music_ongoing = false;
    bool sco_active = false;
#ifdef BT_A2DP_SUPPORT
    music_ongoing = a2dp_is_music_ongoing();
#endif
#ifdef BT_HFP_SUPPORT
    sco_active = btapp_hfp_is_sco_active();
#endif
    if (music_ongoing || sco_active)
    {
        // when a2dp or sco streaming is on-going
        // make sure ble cnt interval is not less than 15ms, in order to prevent bt collision
        if (conn_interval_min_us < 15000)
        {
            accept = false;
        }
    }
#endif

    gap_accept_le_conn_parameters(update_req->connhdl, &update_req->params_req, accept);
}

static void app_ble_global_handle(ble_event_t *event, void *output)
{
    ble_global_t *g = ble_get_global();

    if (g->ble_core_evt_cb)
    {
        g->ble_core_evt_cb(event);
    }

    if (g->ble_global_handler)
    {
        g->ble_global_handler(event, output);
    }
}

static void app_ble_stack_ready(void)
{
    ble_global_t *g = ble_get_global();

    CO_LOG_MAIN_S_0(BT_STS_GLOBAL_STATUS, STKR);

    if (g->default_tx_pref_phy_bits || g->default_rx_pref_phy_bits)
    {
        gap_set_le_default_phy(g->default_tx_pref_phy_bits, g->default_rx_pref_phy_bits);
    }

    gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_CONN_SUBRAT_HOST_SUPP, true);
}

void app_ble_enable_and_start_adv(void)
{
#if (BLE_AUDIO_ENABLED)
    aob_conn_start_adv(false, NULL);
#else
    ble_core_enable_stub_adv();
#endif
}

void app_ble_ready_and_init_done(nvrec_appmode_e mode)
{
    ble_global_t *g = ble_get_global();
    uint16_t total_cccd_count = gap_local_info()->total_cccd_count;

    CO_LOG_MAIN_S_3(BT_STS_GLOBAL_STATUS, INTD, mode, total_cccd_count, (sizeof(gatt_client_cache_t)<<16) |
#if BLE_AUDIO_ENABLED || defined(KEEP_BLE_AUDIO_IN_NV_RECORD)
        sizeof(GATTC_SRV_ATTR_t)
#else
        0x0000
#endif
        );

    if (total_cccd_count > GATT_MAX_SERVER_CCCD)
    {
        CO_LOG_ERR_2(BT_STS_TOO_MANY_ACTIVE_CCCD, GATT_MAX_SERVER_CCCD, total_cccd_count);
    }

    g->app_mode = mode;

    gap_update_local_database_hash();

#ifndef BLE_ADV_NOT_START_DEFAULT
    app_ble_enable_and_start_adv();
#endif
}

int app_ble_recv_stack_global_event(uintptr_t priv, gap_global_event_t event, gap_global_event_param_t param)
{
    switch (event)
    {
        case GAP_EVENT_RECV_STACK_READY:
        {
            app_ble_stack_ready();
            break;
        }
        case GAP_EVENT_REFRESH_ADVERTISING:
        {
            CO_LOG_MAIN_S_1(BT_STS_REFRESH_ADV, RFSH, event);
            app_ble_refresh_adv();
            break;
        }
        case GAP_EVENT_RECV_TX_POWER_LEVEL:
        {
            gap_le_tx_power_param_t *tx_power = param.tx_power;
            if (tx_power->type == GAP_LE_ADV_TX_POWER_LEVEL)
            {
                CO_LOG_MAIN_S_2(BT_STS_GLOBAL_STATUS, ADPW,
                    tx_power->u.adv.adv_handle, tx_power->u.adv.curr_tx_power);
            }
            else
            {
                CO_LOG_MAIN_S_2(BT_STS_GLOBAL_STATUS, PWRG,
                    tx_power->u.range.min_tx_power, tx_power->u.range.max_tx_power);
            }
            break;
        }
        case GAP_EVENT_RECV_DERIVED_BLE_LTK:
        {
            POSSIBLY_UNUSED gap_recv_derived_ltk_t *p = param.recv_derived_ltk;

            CO_LOG_MAIN_S_0(BT_STS_GLOBAL_STATUS, RLTK);

#if BLE_AUDIO_ENABLED
#ifdef IBRT // ble ltk derived from bredr, may prepare receive peer ble connection
            app_ui_user_start_lea_adv(60000, NULL, true);
#else
            app_ble_enable_and_start_adv();
#endif
#endif
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

static int app_ble_conn_event_handle(uintptr_t connhdl, gap_conn_event_t event, gap_conn_callback_param_t param)
{
    ble_global_t *g = ble_get_global();
    ble_event_t cb_event;

    memset(&cb_event, 0, sizeof(ble_event_t));

    switch (event)
    {
        case GAP_CONN_EVENT_OPENED:
        {
            gap_conn_param_t *opened = param.opened;
            const bt_bdaddr_t *la = &opened->conn->own_addr;
            const bt_bdaddr_t *pa = &opened->peer_addr;

            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, CNNS,
                ((opened->con_idx) << 24) |
                ((opened->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((opened->connhdl)),
                (la->address[0]<<24)|(la->address[1]<<16)|(la->address[5]<<8)|opened->own_addr_type,
                (pa->address[0]<<24)|(pa->address[1]<<16)|(pa->address[5]<<8)|opened->peer_type);

            app_ble_reset_conn_param_mode(opened->con_idx);

            cb_event.evt_type = BLE_LINK_CONNECTED_EVENT;
            cb_event.p.connect_handled.conidx = gap_zero_based_conidx(opened->con_idx);
            cb_event.p.connect_handled.peer_bdaddr.addr_type = (opened->peer_type & 0x01);
            memcpy(cb_event.p.connect_handled.peer_bdaddr.addr, opened->peer_addr.address, sizeof(bt_bdaddr_t));
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_FAILED:
        {
            gap_conn_failed_t *failed = param.conn_failed;

            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, CNNF,
                (failed->error_code<<24) |
                (failed->role << 16) | /* 0 central, 1 perpherial */
                (failed->peer_type),
                CO_COMBINE_UINT32_BE(failed->peer_addr.address),
                CO_COMBINE_UINT16_BE(failed->peer_addr.address+4));

            if (failed->role == 0) // central
            {
                cb_event.evt_type = BLE_CONNECTING_STOPPED_EVENT;
                cb_event.p.stopped_connecting_handled.peer_type = (failed->peer_type & 0x01);
                memcpy(cb_event.p.stopped_connecting_handled.peer_bdaddr, failed->peer_addr.address, sizeof(bt_bdaddr_t));
                app_ble_global_handle(&cb_event, NULL);
            }
            break;
        }
        case GAP_CONN_EVENT_CLOSED:
        {
            gap_conn_param_t *closed = param.closed;

            CO_LOG_MAIN_S_2(BT_STS_CONN_STATUS, CNNE,
                ((closed->con_idx) << 24) |
                ((closed->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((closed->connhdl)),
                closed->error_code);

            app_ble_reset_conn_param_mode(closed->con_idx);

            cb_event.evt_type = BLE_DISCONNECT_EVENT;
            cb_event.p.disconnect_handled.errCode = closed->error_code;
            cb_event.p.disconnect_handled.conidx = gap_zero_based_conidx(closed->con_idx);
            cb_event.p.disconnect_handled.peer_bdaddr.addr_type = (closed->peer_type & 0x01);
            memcpy(cb_event.p.disconnect_handled.peer_bdaddr.addr, closed->peer_addr.address, sizeof(bt_bdaddr_t));
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_MTU_EXCHANGED:
        {
            gap_conn_mtu_exchanged_t *p = param.mtu_exchanged;

            CO_LOG_MAIN_S_2(BT_STS_CONN_STATUS, MTUE,
                ((p->con_idx) << 24) |
                ((p->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((p->connhdl)),
                p->mtu);

            if (g->ble_link_mtu_exch_ind_callback)
            {
                g->ble_link_mtu_exch_ind_callback(gap_zero_based_conidx(p->con_idx), p->mtu);
            }
            break;
        }
        case GAP_CONN_EVENT_USER_CONFIRM:
        {
            gap_user_confirm_t *confirm = param.user_confirm;

            CO_LOG_MAIN_S_2(BT_STS_CONN_STATUS, USRC,
                ((confirm->con_idx) << 24) |
                ((confirm->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((confirm->connhdl)),
                confirm->type);

            if (confirm->type == GAP_USER_NUMERIC_CONFIRM)
            {
#ifdef BLE_SEC_ACCEPT_BY_CUSTOMER
                cb_event.evt_type = BLE_CONNECT_NC_EXCH_EVENT;
                cb_event.p.connect_nc_exch_handled.conidx = gap_zero_based_conidx(confirm->con_idx);
                cb_event.p.connect_nc_exch_handled.connhdl = confirm->connhdl;
                cb_event.p.connect_nc_exch_handled.confirm_value = confirm->numeric_confirm_value;
                app_ble_global_handle(&cb_event, NULL);
#else
                gap_input_numeric_confirm(confirm->connhdl, NULL, true);
#endif
            }
            break;
        }
        case GAP_CONN_EVENT_ENCRYPTED:
        {
            gap_conn_param_t *encrpt = param.encrypted;
            gap_conn_item_t *conn = encrpt->conn;
            uint8_t pairing_lvl = 0;

            CO_LOG_MAIN_S_2(BT_STS_CONN_STATUS, ENCT,
                ((encrpt->con_idx) << 24) |
                ((encrpt->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((encrpt->connhdl)),
                encrpt->error_code);

            if (encrpt->error_code)
            {
                cb_event.evt_type = BLE_CONNECT_BOND_FAIL_EVENT;
                cb_event.p.connect_bond_handled.conidx = gap_zero_based_conidx(encrpt->con_idx);
                cb_event.p.connect_bond_handled.success = false;
                cb_event.p.connect_bond_handled.reason = encrpt->error_code;
                app_ble_global_handle(&cb_event, NULL);
            }
            else
            {
                app_ble_connection_encrypted(encrpt);

                cb_event.evt_type = BLE_CONNECT_BOND_EVENT;
                cb_event.p.connect_bond_handled.conidx = gap_zero_based_conidx(encrpt->con_idx);
                cb_event.p.connect_bond_handled.success = true;
                cb_event.p.connect_bond_handled.reason = 0;
                app_ble_global_handle(&cb_event, NULL);

                cb_event.evt_type = BLE_CONNECT_ENCRYPT_EVENT;
                cb_event.p.connect_encrypt_handled.conidx = gap_zero_based_conidx(encrpt->con_idx);
                cb_event.p.connect_encrypt_handled.addr_type = (encrpt->peer_type & 0x01);
                memcpy(cb_event.p.connect_encrypt_handled.addr, encrpt->peer_addr.address, sizeof(bt_bdaddr_t));
                if (conn->sec.device_bonded)
                {
                    if (conn->sec.secure_pairing)
                    {
                        pairing_lvl = GAP_PAIRING_BOND_SECURE_CON;
                    }
                    else
                    {
                        pairing_lvl = conn->conn_flag.auth_mitm_protection ?
                            GAP_PAIRING_BOND_AUTH : GAP_PAIRING_BOND_UNAUTH;
                    }
                }
                else
                {
                    if (conn->sec.secure_pairing)
                    {
                        pairing_lvl = GAP_PAIRING_SECURE_CON;
                    }
                    else
                    {
                        pairing_lvl = conn->conn_flag.auth_mitm_protection ?
                            GAP_PAIRING_AUTH : GAP_PAIRING_UNAUTH;
                    }
                }
                cb_event.p.connect_encrypt_handled.pairing_lvl = pairing_lvl;
                app_ble_global_handle(&cb_event, NULL);
            }
            break;
        }
        case GAP_CONN_EVENT_RECV_KEY_DIST:
        {
            gap_recv_key_dist_t *key_dist = param.recv_key_dist;

            CO_LOG_MAIN_S_2(BT_STS_CONN_STATUS, KEYD,
                ((key_dist->con_idx) << 24) |
                ((key_dist->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((key_dist->connhdl)),
                key_dist->key_type);

            if (key_dist->key_type == GAP_RECV_PEER_IRK_IDENTITY)
            {
                // Add device into address resolving list
                gap_resolving_list_set_bonded_devices();
                /// TODO: Central will not need smp ia exechange event ?
                if (g->smp_ia_exchanged_cb != NULL && key_dist->conn->conn_flag.is_central == 0)
                {
                    ble_bdaddr_t ble_addr;
                    memcpy(ble_addr.addr, &key_dist->recv_ia_addr, sizeof(bt_bdaddr_t));
                    ble_addr.addr_type = (key_dist->recv_ia_type & 0x01);
                    g->smp_ia_exchanged_cb(&ble_addr);
                }
            }
            break;
        }
        case GAP_CONN_EVENT_UPDATE_REQ:
        {
            gap_conn_update_req_t *update_req = param.update_req;

            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, UPRQ,
                ((update_req->con_idx) << 24) |
                ((update_req->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((update_req->connhdl)),
                (update_req->params_req.conn_interval_min_1_25ms << 16) |
                (update_req->params_req.conn_interval_max_1_25ms),
                (update_req->params_req.max_peripheral_latency << 16) |
                (update_req->params_req.superv_timeout_ms));

            app_ble_conn_param_update_req(update_req);
            break;
        }
        case GAP_CONN_EVENT_PARAMS_UPDATE:
        {
            gap_conn_param_t *update = param.params_update;
            gap_conn_item_t *conn = update->conn;

            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, UPED,
                ((update->con_idx) << 24) |
                ((update->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((update->connhdl)),
                (conn->timing.subrate_factor << 16) |
                (conn->timing.conn_interval_1_25ms),
                (conn->timing.peripheral_latency << 16) |
                (conn->timing.superv_timeout_ms));

            cb_event.evt_type = BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT;
            cb_event.p.conn_param_update_successful_handled.conidx = gap_zero_based_conidx(update->con_idx);
            cb_event.p.conn_param_update_successful_handled.con_interval = conn->timing.conn_interval_1_25ms;
            cb_event.p.conn_param_update_successful_handled.con_latency = conn->timing.peripheral_latency;
            cb_event.p.conn_param_update_successful_handled.sup_to = conn->timing.superv_timeout_ms / 10;
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_SUBRATE_CHANGE:
        {
            gap_conn_param_t *change = param.subrate_change;
            gap_conn_item_t *conn = change->conn;

            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, SBRC,
                ((change->con_idx) << 24) |
                ((change->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((change->connhdl)),
                (conn->timing.subrate_factor << 16) |
                (conn->timing.conn_continuation_number),
                (conn->timing.peripheral_latency << 16) |
                (conn->timing.superv_timeout_ms));

            cb_event.evt_type = BLE_SUBRATE_CHANGE_EVENT;
            cb_event.p.subrate_change_handled.conidx = gap_zero_based_conidx(change->con_idx);
            cb_event.p.subrate_change_handled.sub_factor = conn->timing.subrate_factor;
            cb_event.p.subrate_change_handled.per_latency = conn->timing.peripheral_latency;
            cb_event.p.subrate_change_handled.cont_num = conn->timing.conn_continuation_number;
            cb_event.p.subrate_change_handled.timeout = conn->timing.superv_timeout_ms / 10;
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_PHY_UPDATE:
        {
            gap_conn_phy_update_t *phy_update = param.phy_update;
            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, PHYU,
                ((phy_update->con_idx) << 24) |
                ((phy_update->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((phy_update->connhdl)),
                phy_update->tx_phy,
                phy_update->rx_phy);
            break;
        }
        case GAP_CONN_EVENT_TX_POWER_REPORT:
        {
            gap_le_tx_power_report_t *tx_power = param.tx_power;
            gap_le_tx_power_param_t *param = &tx_power->param;
            CO_LOG_MAIN_S_3(BT_STS_CONN_STATUS, TXPW,
                ((tx_power->con_idx) << 24) |
                ((tx_power->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                ((tx_power->connhdl)),
                (param->type << 24) | (param->u.remote.phy << 16) |
                (param->u.remote.is_at_min_level << 12) | (param->u.remote.is_at_max_level << 8) |
                (param->u.remote.delta),
                param->u.remote.curr_tx_power);
            break;
        }
        case GAP_CONN_EVENT_RECV_KEY_METERIAL:
        {
            gap_recv_key_material_t *key = param.recv_key_material;
            if (key->error_code == BT_STS_SUCCESS)
            {
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

#if BLE_GAP_CENTRAL_ROLE
static int app_ble_client_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
    if (event < GAP_INIT_EVENT_CONN_OPENED)
    {
        ble_event_t cb_event;

        memset(&cb_event, 0, sizeof(ble_event_t));

        if (event == GAP_INIT_EVENT_SCAN_STARTED)
        {
            CO_LOG_MAIN_S_0(BT_STS_SCAN_STATUS, SCNS);
            cb_event.evt_type = BLE_SCAN_STARTED_EVENT;
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_SCAN_STOPPED)
        {
            CO_LOG_MAIN_S_0(BT_STS_SCAN_STATUS, SCNE);
            cb_event.evt_type = BLE_SCAN_STOPPED_EVENT;
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT)
        {
            const gap_adv_report_t *adv_report = param.adv_report;
            uint16_t data_len = adv_report->data_length;
            cb_event.evt_type = BLE_SCAN_DATA_REPORT_EVENT;
            cb_event.p.scan_data_report_handled.trans_addr.addr_type = adv_report->peer_type;
            memcpy(cb_event.p.scan_data_report_handled.trans_addr.addr, &adv_report->peer_addr, sizeof(bt_bdaddr_t));
            cb_event.p.scan_data_report_handled.rssi = adv_report->rssi;
            if (data_len > EXT_ADV_DATA_LEN)
            {
                data_len = EXT_ADV_DATA_LEN;
            }
            cb_event.p.scan_data_report_handled.length = data_len;
            cb_event.p.scan_data_report_handled.adv = adv_report;
            cb_event.p.scan_data_report_handled.data = adv_report->data;
            if (adv_report->adv.scan_rsp)
            {
                cb_event.p.scan_data_report_handled.info = adv_report->adv.extended_adv ?
                    GAPM_REPORT_TYPE_SCAN_RSP_EXT : GAPM_REPORT_TYPE_SCAN_RSP_LEG;
            }
            else
            {
                cb_event.p.scan_data_report_handled.info = adv_report->adv.extended_adv ?
                    GAPM_REPORT_TYPE_ADV_EXT : GAPM_REPORT_TYPE_ADV_LEG;
            }
            if (adv_report->adv.cmpl_adv_data)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_COMPLETE_BIT;
            }
            if (adv_report->adv.connectable)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_CONN_ADV_BIT;
            }
            if (adv_report->adv.scannable)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_SCAN_ADV_BIT;
            }
            if (adv_report->adv.directed)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_DIR_ADV_BIT;
            }
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_INIT_STARTED)
        {
            CO_LOG_MAIN_S_0(BT_STS_INIT_STATUS, INTS);
        }
        else if (event == GAP_INIT_EVENT_INIT_STOPPED)
        {
            CO_LOG_MAIN_S_0(BT_STS_INIT_STATUS, INTE);
            gap_filter_list_remove_user_item(BLE_WHITE_LIST_USER_CENTRAL);
        }
    }
    else
    {
        app_ble_conn_event_handle(connhdl, (gap_conn_event_t)event, (gap_conn_callback_param_t){param.param_ptr});
    }

    return 0;
}
#endif /* BLE_GAP_CENTRAL_ROLE */

static void app_ble_impl_start_connection(const ble_bdaddr_t *peer_addr_or_list, uint32_t ListSize_IaRpaNpa, uint32_t conn_time_ms, bool is_ble_audio)
{
#if BLE_GAP_CENTRAL_ROLE
    uint16_t list_size = (uint16_t)(ListSize_IaRpaNpa >> 16);
    uint8_t ia_rpa_npa = (uint8_t)(ListSize_IaRpaNpa & 0xff);
    bt_addr_type_t own_addr_type = app_ble_get_own_addr_type(ia_rpa_npa);
    const ble_bdaddr_t *peer_addr = peer_addr_or_list;

    if (list_size)
    {
        gap_init_param_t init_param = {own_addr_type, 0};
        gap_filter_list_add_user_item(BLE_WHITE_LIST_USER_CENTRAL, peer_addr, list_size);
        gap_start_auto_initiating(&init_param, app_ble_client_callback);
    }
    else
    {
        if (is_ble_audio)
        {
            gap_connect_ble_audio_device(own_addr_type, (bt_addr_type_t)peer_addr->addr_type,
                (bt_bdaddr_t *)peer_addr->addr, app_ble_client_callback);
        }
        else
        {
            gap_start_direct_initiating(own_addr_type, (bt_addr_type_t)peer_addr->addr_type,
                (bt_bdaddr_t *)peer_addr->addr, app_ble_client_callback);
        }
    }
#endif
}

void app_ble_start_auto_connect(const ble_bdaddr_t *addr_list, uint16_t list_size, uint8_t ia_rpa_npa, uint32_t connect_time)
{
    app_ble_impl_start_connection(addr_list, ((list_size)<<16)|((ia_rpa_npa)&0xff), connect_time*10, false);
}

void app_ble_start_connect(const ble_bdaddr_t *peer_addr, uint8_t ia_rpa_npa)
{
    app_ble_impl_start_connection(peer_addr, ia_rpa_npa, 0, false);
}

void app_ble_connect_ble_audio_device(const ble_bdaddr_t *peer_addr, uint8_t ia_rpa_npa)
{
    app_ble_impl_start_connection(peer_addr, ia_rpa_npa, 0, true);
}

void app_ble_cancel_connecting(void)
{
    gap_cancel_initiating();
}

void app_ble_disconnect(uint16_t connhdl)
{
    gap_terminate_connection(connhdl, 0);
}

void app_ble_disconnect_all(void)
{
    gap_terminate_all_ble_connection();
}

void app_ble_start_disconnect(uint8_t conidx)
{
    app_ble_disconnect(gap_zero_based_ble_conidx_as_hdl(conidx));
}

static void app_ble_impl_start_scanning(bool use_filter_list, bool scan_use_rpa, uint16_t window_ms, uint16_t interval_ms)
{
#if BLE_GAP_CENTRAL_ROLE
    bt_addr_type_t own_addr_type = BT_ADDR_TYPE_PUBLIC;
    gap_scan_param_t param = {0};

    if (interval_ms < 50)
    {
        interval_ms = 50;
    }

    if (window_ms > interval_ms / 2)
    {
        window_ms = interval_ms / 2; // max occupy half interval space
    }

    own_addr_type = app_ble_get_own_addr_type(scan_use_rpa ? APP_GAPM_GEN_RSLV_ADDR : APP_GAPM_STATIC_ADDR);

    param.use_filter_list = use_filter_list;
    param.active_scan = true;
    param.filter_duplicated = true;
    param.slow_scan = (window_ms * 3 > interval_ms) ? false : true;
    param.own_addr_type = own_addr_type;

    gap_start_scanning(&param, (gap_scan_callback_t)app_ble_client_callback);
#endif
}

void app_ble_start_scan(enum BLE_SCAN_FILTER_POLICY scan_policy, uint16_t window_ms, uint16_t interval_ms)
{
    app_ble_impl_start_scanning(((scan_policy)&0x1), ((scan_policy) >= 2), window_ms, interval_ms);
}

void app_ble_stop_scan(void)
{
    gap_disable_scanning();
}

static int app_ble_server_callback(uintptr_t connhdl, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    if (event < GAP_ADV_EVENT_CONN_OPENED)
    {
        ble_adv_activity_t *adv = NULL;
        uint8_t adv_handle = (uint8_t)connhdl;
        ble_event_t cb_event;

        memset(&cb_event, 0, sizeof(ble_event_t));

        adv = app_ble_find_adv_activity(adv_handle);
        if (adv == NULL)
        {
            CO_LOG_ERR_2(BT_STS_INVALID_ADV_HANDLE, adv_handle, event);
            return 0;
        }
        if (event == GAP_ADV_EVENT_STARTED)
        {
            CO_LOG_MAIN_S_1(BT_STS_ADV_STATUS, ADVS, adv_handle);
            adv->adv_is_started = true;
            cb_event.evt_type = BLE_ADV_STARTED_EVENT;
            cb_event.p.adv_started_handled.actv_user = adv->user;
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_ADV_EVENT_STOPPED)
        {
            CO_LOG_MAIN_S_1(BT_STS_ADV_STATUS, ADVT, adv_handle);
            adv->adv_is_started = false;
            cb_event.evt_type = BLE_ADV_STOPPED_EVENT;
            cb_event.p.adv_stopped_handled.actv_user = adv->user;
            app_ble_global_handle(&cb_event, NULL);
        }
    }
    else
    {
        if (event == GAP_ADV_EVENT_CONN_OPENED)
        {
            app_stop_fast_connectable_ble_adv_timer();
        }
        else if (event == GAP_ADV_EVENT_CONN_FAILED || event == GAP_ADV_EVENT_CONN_CLOSED)
        {
            CO_LOG_MAIN_S_1(BT_STS_ADV_STATUS, RFSH, event);
            app_ble_refresh_adv();
        }

        app_ble_conn_event_handle(connhdl, (gap_conn_event_t)event, (gap_conn_callback_param_t){param.param_ptr});
    }

    return 0;
}

static void app_ble_refresh_advertising(uint8_t adv_handle, gap_adv_param_t *adv_param)
{
    APP_GAPM_OWN_ADDR_E addr_type = adv_param->own_addr_use_rpa ? APP_GAPM_GEN_RSLV_ADDR : APP_GAPM_STATIC_ADDR;

    adv_param->own_addr_type = app_ble_get_own_addr_type(addr_type);

    if (addr_type == APP_GAPM_GEN_RSLV_ADDR && adv_param->use_custom_local_addr)
    {
        bt_bdaddr_t zero_addr = {{0}};
        if (memcmp(&adv_param->custom_local_addr, &zero_addr, sizeof(bt_bdaddr_t)) != 0)
        {
            adv_param->own_addr_type = BT_ADDR_TYPE_RANDOM;
        }
    }

    gap_refresh_advertising(adv_handle, adv_param, app_ble_server_callback);
}

bool app_ble_is_in_advertising_state(void)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_is_started)
        {
            return true;
        }
    }

    return false;
}

ble_adv_activity_t *app_ble_get_advertising(uint8_t adv_handle)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return NULL;
    }

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == adv_handle)
        {
            return adv;
        }
    }

    return NULL;
}

ble_adv_activity_t *app_ble_register_advertising(uint8_t adv_handle, app_ble_adv_activity_func adv_activity_func)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    ble_adv_activity_t *found = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    if (adv_activity_func == NULL)
    {
        CO_LOG_ERR_0(BT_STS_INVALID_PARAMS);
        return NULL;
    }

    if (adv_handle >= BLE_MAX_FIXED_ADV_HANDLE)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_ADV_HANDLE, adv_handle);
        return NULL;
    }

    adv = app_ble_get_advertising(adv_handle);
    if (adv)
    {
        adv->adv_activity_func = adv_activity_func;
        found = adv;
        goto label_found_and_return;
    }

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_handle == GAP_INVALID_ADV_HANDLE)
        {
            adv->adv_activity_func = adv_activity_func;
            adv->adv_handle = adv_handle;
            found = adv;
            break;
        }
    }

label_found_and_return:
    if (found)
    {
        app_ble_clean_adv_param(&adv->adv_param);
        return found;
    }

    return NULL;
}

ble_adv_activity_t *app_ble_get_advertising_by_user(BLE_ADV_USER_E user)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    for (i = 0; i < max_size; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_activity_func && adv->user == user)
        {
            return adv;
        }
    }

    return NULL;
}

void app_ble_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_E adv_intv_user,
        BLE_ADV_USER_E adv_user, uint32_t interval)
{
    ble_adv_activity_t *adv = NULL;
    adv = app_ble_get_advertising_by_user(adv_user);
    if (adv)
    {
        adv->custom_adv_interval_ms = interval;
    }
}

static void app_ble_set_adv_interval(ble_adv_activity_t *adv)
{
    if (!adv->adv_param.fast_advertising && adv->custom_adv_interval_ms && adv->custom_adv_interval_ms < 100)
    {
        adv->adv_param.fast_advertising = true;
    }
}

void app_ble_set_adv_tx_power_dbm(ble_adv_activity_t *adv, int8_t tx_power_dbm)
{
    if (tx_power_dbm != -127 && tx_power_dbm != 127)
    {
        adv->adv_param.has_prefer_adv_tx_power = true;
        adv->adv_param.adv_tx_power = tx_power_dbm;
    }
    else
    {
        adv->adv_param.has_prefer_adv_tx_power = false;
        adv->adv_param.adv_tx_power = GAP_UNKNOWN_TX_POWER;
    }
}

void app_ble_set_adv_tx_power_level(ble_adv_activity_t *adv, BLE_ADV_TX_POWER_LEVEL_E tx_power_level)
{
    app_ble_set_adv_tx_power_dbm(adv, btdrv_reg_op_txpwr_idx_to_rssidbm(tx_power_level));
}

void app_ble_set_adv_txpwr_by_adv_user(BLE_ADV_USER_E user, int8_t txpwr_dbm)
{
    ble_adv_activity_t *adv = NULL;

    adv = app_ble_get_advertising_by_user(user);
    if (adv == NULL)
    {
        return;
    }

    app_ble_set_adv_tx_power_dbm(adv, txpwr_dbm);
}

static uint16_t app_ble_parse_out_service_uuid(uint8_t *data, uint16_t len, gap_dt_buf_t *out_uuid_16, gap_dt_buf_t *out_uuid_128)
{
    gap_dt_head_t *curr = (gap_dt_head_t *)data;
    const uint8_t *data_type_ptr = NULL;
    uint16_t removed_len = 0;
    uint16_t left = len;
    uint16_t item_data_len = 0;
    uint16_t data_type_len = 0;
    bool remove_data_type = false;

    if (data == NULL || len <= sizeof(gap_dt_head_t) || len > EXT_ADV_DATA_LEN)
    {
        return 0;
    }

    while (curr->length && left >= curr->length + 1)
    {
        item_data_len = curr->length + 1;
        data_type_len = curr->length - 1;
        data_type_ptr = ((uint8_t *)curr) + 2;
        remove_data_type = false;
        if (curr->ad_type == GAP_DT_SRVC_UUID_16_INCP_LIST || curr->ad_type == GAP_DT_SRVC_UUID_16_CMPL_LIST)
        {
            if (data_type_len && (data_type_len % 2) == 0)
            {
                gap_dt_add_raw_data(out_uuid_16, data_type_ptr, data_type_len);
            }
            else
            {
                CO_LOG_ERR_2(BT_STS_INVALID_ADV_DATA, curr->ad_type, data_type_len);
            }
            remove_data_type = true;
        }
        else if (curr->ad_type == GAP_DT_SRVC_UUID_128_INCP_LIST || curr->ad_type == GAP_DT_SRVC_UUID_128_CMPL_LIST)
        {
            if (data_type_len && (data_type_len % 16) == 0)
            {
                gap_dt_add_raw_data(out_uuid_128, data_type_ptr, data_type_len);
            }
            else
            {
                CO_LOG_ERR_2(BT_STS_INVALID_ADV_DATA, curr->ad_type, data_type_len);
            }
            remove_data_type = true;
        }
        else if (curr->ad_type == GAP_DT_FLAGS || curr->ad_type == GAP_DT_APPEARANCE)
        {
            remove_data_type = true;
        }
        if (remove_data_type)
        {
            removed_len += item_data_len;
            left -= item_data_len;
            if (left)
            {
                memmove(curr, ((uint8_t *)curr)+item_data_len, left);
            }
        }
        else
        {
            left -= item_data_len;
            curr = (gap_dt_head_t *)(((uint8_t *)curr) + item_data_len);
        }
    }

    return len - removed_len;
}

#if defined(IBRT)
bool app_ble_check_ibrt_allow_adv(BLE_ADV_USER_E user)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    if (!p_ibrt_ctrl->init_done)
    {
        return false;
    }
#if defined(FREEMAN_ENABLED_STERO)
    return true;
#else
    if (app_ibrt_conn_is_freeman_mode())
    {
        return true;
    }
    return (app_ibrt_conn_get_ui_role() != TWS_UI_SLAVE);
#endif
}
#endif

/**
 * old stack adv functions:
 *
 * app_ble_register_data_fill_handle
 * bes_ble_gap_register_data_fill_handle
 * ble_adv_fill_param
 * app_ble_start_adv
 * ble_adv_config_param
 * app_ble_adv_param_is_different
 * ble_adv_refreshing
 * BLE_ADV_RPA_ENABLED
 * app_ai_ble_data_fill_handler
 * app_ama_start_advertising
 * app_dma_start_advertising
 * app_gma_start_advertising
 * app_sv_start_advertising
 * app_tencent_start_advertising
 * voice_start_advertising
 * app_interconnection_ble_data_fill_handler
 * ota_ble_data_fill_handler
 * tile_ble_data_fill_handler
 * app_ble_stub_user_data_fill_handler
 * app_ble_custom_0_user_data_fill_handler
 * app_ble_custom_1_user_data_fill_handler
 * app_ble_custom_2_user_data_fill_handler
 * app_ble_custom_3_user_data_fill_handler
 * app_ble_demo0_user_data_fill_handler
 * app_ble_demo1_user_data_fill_handler
 * gfps_ble_data_fill_handler
 * spot_ble_data_fill_handler
 * swift_ble_data_fill_handler
 * app_ble_audio_user_data_fill_handler
 *
 * ble_start_adv
 * appm_start_advertising
 * gapm_activity_create_cmd_handler
 * gapm_adv_legacy_create/gapm_adv_ext_create/gapm_adv_periodic_create
 * gapm_adv_create
 * gapm_adv_create_transition
 * own_addr_type = gapm_le_actv_get_hci_own_addr_type(p_actv->own_addr_type)
 * gapm_adv_proc_start_transition
 *
 */

bool app_ble_get_user_adv_data(ble_adv_activity_t *adv, BLE_ADV_PARAM_T *param, int user_group)
{
    ble_global_t *g = ble_get_global();
    BLE_ADV_USER_E *consider_user = NULL; // ble_adv_fill_param
    BLE_ADV_USER_E user_group_0[] = {USER_GSOUND, USER_AI, USER_INTERCONNECTION, USER_TILE, USER_OTA};
    uint32_t smallest_adv_interval = 0xFFFFFFFF;
    bool has_custom_adv_interval = false;
    bool has_user_enable_adv = false;
    BLE_ADV_USER_E user;
    int user_count = 0;
    int i = 0;

    if (user_group > BLE_ADV_ACTIVITY_USER_0)
    {
        return false; // currently no other group adv data
    }

    consider_user = user_group_0;
    user_count = ARRAY_SIZE(user_group_0);

    if (!ble_adv_is_allowed())
    {
        return false;
    }

#if defined(IBRT)
    if (!app_ble_check_ibrt_allow_adv(USER_INUSE))
    {
        return false;
    }
#endif

    for (i = 0; i < user_count; i += 1)
    {
        user = consider_user[i];
        if (g->data_fill_func[user])
        {
            g->data_fill_func[user](param);
            if (g->data_fill_enable[user])
            {
                has_user_enable_adv = true;
            }
            // Update to user specific interval
            param->advUserInterval[i] = param->advInterval;
        }
    }

    if (has_user_enable_adv)
    {
        for (i = 0; i < BLE_ADV_USER_NUM; i += 1)
        {
            if (param->advUserInterval[i] && param->advUserInterval[i] < smallest_adv_interval)
            {
                smallest_adv_interval = param->advUserInterval[i];
                has_custom_adv_interval = true;
            }
        }
    }

    if (has_custom_adv_interval)
    {
        adv->custom_adv_interval_ms = smallest_adv_interval;
    }

#if (BLE_APP_HID)
    memcpy(&param->advData[param->advDataLen], APP_HID_ADV_DATA_UUID, APP_HID_ADV_DATA_UUID_LEN);
    param->advDataLen += APP_HID_ADV_DATA_UUID_LEN;
    has_user_enable_adv = true;
#endif

    return has_user_enable_adv;
}

void app_ble_dt_add_adv_data(ble_adv_activity_t *adv, BLE_ADV_PARAM_T *a, const app_ble_adv_data_param_t *b)
{
    gap_dt_buf_t adv_data_uuid_16_list = {0};
    gap_dt_buf_t adv_data_uuid_128_list = {0};
    gap_dt_buf_t scan_rsp_uuid_16_list = {0};
    gap_dt_buf_t scan_rsp_uuid_128_list = {0};
    gap_dt_buf_t *dest_adv_data = &adv->adv_param.adv_data;
    gap_dt_buf_t *dest_scan_rsp = &adv->adv_param.scan_rsp_data;
    gap_dt_buf_t adv_buf_b = {0};
    gap_dt_buf_t scan_buf_b = {0};
    const uint8_t *left_adv_data_a = NULL;
    const uint8_t *left_adv_data_b = NULL;
    const uint8_t *left_scan_rsp_a = NULL;
    const uint8_t *left_scan_rsp_b = NULL;
    uint8_t left_adv_data_len_a = 0;
    uint8_t left_adv_data_len_b = 0;
    uint8_t left_scan_rsp_len_a = 0;
    uint8_t left_scan_rsp_len_b = 0;

    left_adv_data_len_a = app_ble_parse_out_service_uuid(a->advData, a->advDataLen, &adv_data_uuid_16_list, &adv_data_uuid_128_list);
    left_adv_data_a = a->advData;

    left_scan_rsp_len_a = app_ble_parse_out_service_uuid(a->scanRspData, a->scanRspDataLen, &scan_rsp_uuid_16_list, &scan_rsp_uuid_128_list);
    left_scan_rsp_a = a->scanRspData;

    if (b && b->adv_data && b->adv_data_len)
    {
        gap_dt_add_raw_data(&adv_buf_b, b->adv_data, b->adv_data_len);
        left_adv_data_len_b = app_ble_parse_out_service_uuid(ppb_get_data(adv_buf_b.ppb), adv_buf_b.ppb->len, &adv_data_uuid_16_list, &adv_data_uuid_128_list);
        left_adv_data_b = ppb_get_data(adv_buf_b.ppb);
    }

    if (b && b->scan_rsp_data && b->scan_rsp_len)
    {
        gap_dt_add_raw_data(&scan_buf_b, b->scan_rsp_data, b->scan_rsp_len);
        left_scan_rsp_len_b = app_ble_parse_out_service_uuid(ppb_get_data(scan_buf_b.ppb), scan_buf_b.ppb->len, &scan_rsp_uuid_16_list, &scan_rsp_uuid_128_list);
        left_scan_rsp_b = ppb_get_data(scan_buf_b.ppb);
    }

    /**
     * adv data
     *
     */
    if (adv_data_uuid_16_list.ppb && adv_data_uuid_16_list.ppb->len)
    {
        gap_dt_head_t head;
        head.length = adv_data_uuid_16_list.ppb->len + 1;
        head.ad_type = GAP_DT_SRVC_UUID_16_CMPL_LIST;
        gap_dt_add_raw_data(dest_adv_data, (uint8_t *)&head, sizeof(head));
        gap_dt_add_raw_data(dest_adv_data, ppb_get_data(adv_data_uuid_16_list.ppb), adv_data_uuid_16_list.ppb->len);
    }

    if (adv_data_uuid_128_list.ppb && adv_data_uuid_128_list.ppb->len)
    {
        gap_dt_head_t head;
        head.length = adv_data_uuid_128_list.ppb->len + 1;
        head.ad_type = GAP_DT_SRVC_UUID_128_CMPL_LIST;
        gap_dt_add_raw_data(dest_adv_data, (uint8_t *)&head, sizeof(head));
        gap_dt_add_raw_data(dest_adv_data, ppb_get_data(adv_data_uuid_128_list.ppb), adv_data_uuid_128_list.ppb->len);
    }

    if (left_adv_data_a && left_adv_data_len_a)
    {
        gap_dt_add_raw_data(dest_adv_data, left_adv_data_a, left_adv_data_len_a);
    }

    if (left_adv_data_b && left_adv_data_len_b)
    {
        gap_dt_add_raw_data(dest_adv_data, left_adv_data_b, left_adv_data_len_b);
    }

    /**
     * scan rsp data
     *
     */
    if (adv->adv_param.scannable || (adv->adv_param.use_legacy_pdu && adv->adv_param.connectable))
    {
        if (scan_rsp_uuid_16_list.ppb && scan_rsp_uuid_16_list.ppb->len)
        {
            gap_dt_head_t head;
            head.length = scan_rsp_uuid_16_list.ppb->len + 1;
            head.ad_type = GAP_DT_SRVC_UUID_16_CMPL_LIST;
            gap_dt_add_raw_data(dest_scan_rsp, (uint8_t *)&head, sizeof(head));
            gap_dt_add_raw_data(dest_scan_rsp, ppb_get_data(scan_rsp_uuid_16_list.ppb), scan_rsp_uuid_16_list.ppb->len);
        }

        if (scan_rsp_uuid_128_list.ppb && scan_rsp_uuid_128_list.ppb->len)
        {
            gap_dt_head_t head;
            head.length = scan_rsp_uuid_128_list.ppb->len + 1;
            head.ad_type = GAP_DT_SRVC_UUID_128_CMPL_LIST;
            gap_dt_add_raw_data(dest_scan_rsp, (uint8_t *)&head, sizeof(head));
            gap_dt_add_raw_data(dest_scan_rsp, ppb_get_data(scan_rsp_uuid_128_list.ppb), scan_rsp_uuid_128_list.ppb->len);
        }

        if (left_scan_rsp_a && left_scan_rsp_len_a)
        {
            gap_dt_add_raw_data(dest_scan_rsp, left_scan_rsp_a, left_scan_rsp_len_a);
        }

        if (left_scan_rsp_b && left_scan_rsp_len_b)
        {
            gap_dt_add_raw_data(dest_scan_rsp, left_scan_rsp_b, left_scan_rsp_len_b);
        }
    }

    gap_dt_buf_clear(&adv_data_uuid_16_list);
    gap_dt_buf_clear(&adv_data_uuid_128_list);
    gap_dt_buf_clear(&scan_rsp_uuid_16_list);
    gap_dt_buf_clear(&scan_rsp_uuid_128_list);
    gap_dt_buf_clear(&adv_buf_b);
    gap_dt_buf_clear(&scan_buf_b);
}

bool app_ble_stub_adv_activity_prepare(ble_adv_activity_t *adv)
{
    gap_adv_param_t *adv_param = &adv->adv_param;
    BLE_ADV_PARAM_T legacy_param = {0};
    bool adv_legacy_enable = false;

    if (!ble_adv_is_allowed())
    {
        return false;
    }

#if defined(IBRT)
    if (!app_ble_check_ibrt_allow_adv(USER_STUB))
    {
        return false;
    }
#endif

#ifdef CTKD_ENABLE // ctkd needs ble adv no matter whether a mobile bt link has been established or not
    set_rsp_dist_lk_bit_field_func dist_lk_set_cb = app_sec_reg_dist_lk_bit_get_callback();
    if (dist_lk_set_cb && !dist_lk_set_cb())
    {
        CO_LOG_WAR_0(BT_STS_NOT_ALLOW);
        return false;
    }
#else
    ble_global_t *g = ble_get_global();
    if (!g->ble_stub_adv_enable)
    {
        return false;
    }
#endif

    adv_legacy_enable = app_ble_get_user_adv_data(adv, &legacy_param, BLE_ADV_ACTIVITY_USER_0);
    if (!adv_legacy_enable)
    {
        return false;
    }

    adv->user = USER_STUB;
    adv_param->connectable = true;
    adv_param->scannable = true;
    adv_param->use_legacy_pdu = true;
    adv_param->include_tx_power_data = true;

    app_ble_set_adv_tx_power_level(adv, BLE_ADV_TX_POWER_LEVEL_0);

    app_ble_dt_set_flags(adv_param, false);

    app_ble_dt_add_adv_data(adv, &legacy_param, NULL);

    app_ble_dt_set_local_name(adv_param);

    return true;
}

#if (BLE_AUDIO_ENABLED)
static bool app_ble_audio_adv_activity_prepare(ble_adv_activity_t *adv)
{
    ble_global_t *g = ble_get_global();
    gap_adv_param_t *adv_param = &adv->adv_param;
    BLE_ADV_PARAM_T extended_param = {0};
    bool adv_extended_enable = false;
    uint16_t appearance = 0;

    if (!ble_adv_is_allowed())
    {
        return false;
    }

    if (g->data_fill_func[USER_BLE_AUDIO])
    {
        g->data_fill_func[USER_BLE_AUDIO](&extended_param);
        if (g->data_fill_enable[USER_BLE_AUDIO])
        {
            adv_extended_enable = true;
        }
    }

    if (!adv_extended_enable)
    {
        return false;
    }

    adv->user = USER_BLE_AUDIO;
    // Use custom specifc adv interval
    adv->custom_adv_interval_ms = extended_param.advInterval;
    /// TODO:Add custom adv interval into timing
    // BLE AUDIO adv specification param
    adv_param->connectable = true;
    adv_param->scannable = true;
    adv_param->use_legacy_pdu = false;
    adv_param->include_tx_power_data = true;

    if ((gap_filter_list_user_item_exist(BLE_WHITE_LIST_USER_MOBILE)
        || gap_filter_list_user_item_exist(BLE_WHITE_LIST_USER_TWS))
        && gap_resolving_list_curr_size() != 0)
    {
        adv_param->policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS_IN_LIST;
    }
    else
    {
        adv_param->policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    }

    app_ble_set_adv_tx_power_level(adv, BLE_ADV_TX_POWER_LEVEL_0);

    app_ble_dt_set_flags(adv_param, false);

    appearance = co_host_to_uint16_le(APPEARANCE_VALUE);
    if (appearance)
    {
        gap_dt_add_data_type(&adv_param->adv_data, GAP_DT_APPEARANCE, (uint8_t *)&appearance, sizeof(uint16_t));
    }

    app_ble_dt_add_adv_data(adv, &extended_param, NULL);

    app_ble_dt_set_local_name(adv_param);

    return true;
}
#endif /* BLE_AUDIO_ENABLED */

void app_ble_enable_advertising(uint8_t adv_handle)
{
    uint32_t ca = CO_LR_ADDRESS;
    ble_adv_activity_t *adv = NULL;

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return;
    }

    adv = app_ble_get_advertising(adv_handle);
    if (adv == NULL)
    {
        return;
    }

    if (ble_adv_is_allowed())
    {
        CO_LOG_MAIN_S_2(BT_STS_START_ADV, SADV, adv_handle, ca);
        app_ble_set_adv_interval(adv);
        app_ble_refresh_advertising(adv_handle, &adv->adv_param);
    }
}

void app_ble_disable_advertising(uint8_t adv_handle)
{
    uint32_t ca = CO_LR_ADDRESS;
    ble_adv_activity_t *adv = NULL;

    if (adv_handle == GAP_INVALID_ADV_HANDLE)
    {
        return;
    }

    CO_LOG_MAIN_S_2(BT_STS_TERMINATE, TADV, adv_handle, ca);

    gap_disable_advertising(adv_handle);

    adv = app_ble_get_advertising(adv_handle);
    if (adv)
    {
        adv->adv_is_started = false;
    }
}

static void app_ble_impl_refresh_adv(void)
{
    ble_global_t *g = ble_get_global();
    ble_adv_activity_t *adv = NULL;
    int activity_count = ARRAY_SIZE(g->adv);
    bool adv_enable = false;
    int i = 0;

    if (!ble_adv_is_allowed())
    {
        for (i = 0; i < activity_count; i += 1)
        {
            adv = g->adv + i;
            app_ble_disable_advertising(adv->adv_handle);
        }
        return;
    }

    for (i = 0; i < activity_count; i += 1)
    {
        adv = g->adv + i;
        if (adv->adv_activity_func == NULL)
        {
            continue;
        }
        app_ble_clean_adv_param(&adv->adv_param);
        adv_enable = adv->adv_activity_func(adv);
        if (adv_enable)
        {
            CO_LOG_MAIN_S_1(BT_STS_REFRESH_ADV, FAEN, adv->adv_handle);
            app_ble_set_adv_interval(adv);
            app_ble_refresh_advertising(adv->adv_handle, &adv->adv_param);
        }
        else
        {
            CO_LOG_MAIN_S_1(BT_STS_ADV_STATUS, FDIS, adv->adv_handle);
            app_ble_disable_advertising(adv->adv_handle);
        }
    }
}

void app_ble_refresh_adv(void)
{
    CO_LOG_MAIN_S_1(BT_STS_REFRESH_ADV, FADV, CO_LR_ADDRESS);
    app_ble_impl_refresh_adv();
}

void app_ble_start_adv(void)
{
    CO_LOG_MAIN_S_1(BT_STS_START_ADV, FADV, CO_LR_ADDRESS);
    app_ble_impl_refresh_adv();
}

void app_ble_start_connectable_adv(uint16_t advInterval)
{
#ifndef CUSTOMER_DEFINE_ADV_DATA
    CO_LOG_MAIN_S_1(BT_STS_START_CONN_ADV, FADV, CO_LR_ADDRESS);
    app_ble_impl_refresh_adv();
#endif
}

void app_ble_refresh_adv_state(uint16_t advInterval)
{
#ifndef CUSTOMER_DEFINE_ADV_DATA
    CO_LOG_MAIN_S_1(BT_STS_REFRESH_ADV_STATE, FADV, CO_LR_ADDRESS);
    app_ble_impl_refresh_adv();
#endif
}

BLE_ADV_ACTIVITY_USER_E app_ble_param_get_actv_user_from_adv_user(BLE_ADV_USER_E user)
{
    return user;
}

void app_ble_force_switch_adv(enum BLE_ADV_SWITCH_USER_E user, bool enable_adv)
{
    uint32_t ca = CO_LR_ADDRESS;
    ble_global_t *g = ble_get_global();

    if (enable_adv)
    {
        g->adv_force_disabled &= ~(1 << user);
    }
    else
    {
        g->adv_force_disabled |= (1 << user);
    }

    CO_LOG_MAIN_S_3(BT_STS_ADV_STATUS, SWTC, (user<<4)|enable_adv, g->adv_force_disabled, ca);

    app_ble_refresh_adv();
}

void ble_core_enable_stub_adv(void)
{
    ble_global_t *g = ble_get_global();
    CO_LOG_MAIN_S_0(BT_STS_ADV_STATUS, STBE);
    g->ble_stub_adv_enable = true;
    app_ble_refresh_adv();
}

void ble_core_disable_stub_adv(void)
{
    ble_global_t *g = ble_get_global();
    CO_LOG_MAIN_S_0(BT_STS_ADV_STATUS, STBD);
    g->ble_stub_adv_enable = false;
    app_ble_disable_advertising(BLE_BASIC_ADV_HANDLE);
    app_ble_refresh_adv();
}

void app_ble_stub_user_init(void)
{
    // do nothing
}

typedef struct {
    const uint8_t *peer_addr;
    bool connected;
} app_ble_foreach_param_t;

static bool app_ble_check_device_address(gap_conn_item_t *conn, void *priv)
{
    app_ble_foreach_param_t *param = (app_ble_foreach_param_t *)priv;
    if (memcmp(&conn->peer_addr, param->peer_addr, sizeof(bt_bdaddr_t)) == 0)
    {
        param->connected = false;
        return gap_end_loop;
    }
    return gap_continue_loop;
}

bool app_ble_is_connection_on_by_addr(uint8_t *addr)
{
    app_ble_foreach_param_t param = {addr, false};
    gap_conn_foreach(app_ble_check_device_address, &param);
    return param.connected;
}

int8_t app_ble_get_rssi(uint8_t con_idx)
{
    int8_t rssi = 127;
    rx_agc_t tws_agc = {0};
    uint8_t conidx = gap_zero_based_conidx(con_idx);

    if (con_idx != GAP_INVALID_CONIDX)
    {
        rssi = bt_drv_reg_op_read_ble_rssi_in_dbm(conidx, &tws_agc);
        rssi = bt_drv_reg_op_rssi_correction(tws_agc.rssi);
    }

    return rssi;
}

void app_ble_set_tx_rx_pref_phy(uint32_t tx_pref_phy, uint32_t rx_pref_phy)
{
    ble_global_t *g = ble_get_global();
    g->default_rx_pref_phy_bits = (uint8_t)tx_pref_phy;
    g->default_tx_pref_phy_bits = (uint8_t)rx_pref_phy;
}

uint8_t *app_ble_get_dev_name(void)
{
    return (uint8_t *)gap_local_le_name(NULL);
}

#ifdef CFG_SEC_CON
uint8_t ble_public_key[64];
uint8_t ble_private_key[32];
const uint8_t bes_demo_Public_key[64] = { //MSB->LSB
    0x3E,0x08,0x3B,0x0A,0x5C,0x04,0x78,0x84,0xBE,0x41,
    0xBE,0x7E,0x52,0xD1,0x0C,0x68,0x64,0x6C,0x4D,0xB6,
    0xD9,0x20,0x95,0xA7,0x32,0xE9,0x42,0x40,0xAC,0x02,
    0x54,0x48,0x99,0x49,0xDA,0xE1,0x0D,0x9C,0xF5,0xEB,
    0x29,0x35,0x7F,0xB1,0x70,0x55,0xCB,0x8C,0x8F,0xBF,
    0xEB,0x17,0x15,0x3F,0xA0,0xAA,0xA5,0xA2,0xC4,0x3C,
    0x1B,0x48,0x60,0xDA
};
const uint8_t bes_demo_private_key[32]= { //MSB->LSB
     0xCD,0xF8,0xAA,0xC0,0xDF,0x4C,0x93,0x63,0x2F,0x48,
     0x20,0xA6,0xD8,0xAB,0x22,0xF3,0x3A,0x94,0xBF,0x8E,
     0x4C,0x90,0x25,0xB3,0x44,0xD2,0x2E,0xDE,0x0F,0xB7,
     0x22,0x1F
};
#endif

static void app_ble_set_local_sec_levels(void)
{
    POSSIBLY_UNUSED gap_local_info_t *local = gap_local_info();

#if BLE_AUDIO_ENABLED
    /**
     * The security requirements for all characteristics defined in ASCS/PACS/BASS shall be
     *      Security Mode 1 Level 2, Unauthenticated pairing with encryption
     *
     * Access to all characterisitcs defined in ASCS, PACS, and BASS shall require an encryption
     * key with at least 128 bits of entropy, derived from any of the following:
     *      LE Secure Conections
     *      BR/EDR Secure Connections; if CTKD is used
     *      Out-of-band (OOB) method
     */
    local->sec_levels.link_sec_level = GAP_SEC_UNAUTHENTICATED;
#endif
}

void app_ble_init(void)
{
    ble_global_t *g = ble_get_global();
    gap_conn_prefer_params_t params = {0};
    ble_adv_activity_t *adv = NULL;
    int max_size = ARRAY_SIZE(g->adv);
    int i = 0;

    memset(g, 0, sizeof(ble_global_t));

    for (; i < max_size; i += 1)
    {
        adv = g->adv + i;
        memset(adv, 0, sizeof(ble_adv_activity_t));
        adv->adv_handle = GAP_INVALID_ADV_HANDLE;
    }

    g->default_tx_pref_phy_bits = GAP_PHY_BIT_LE_2M;
    g->default_rx_pref_phy_bits = GAP_PHY_BIT_LE_2M;

    app_ble_set_local_sec_levels();

    params.conn_interval_min_1_25ms = 200; // 250ms, connection interal = interval * 1.25ms
    params.conn_interval_max_1_25ms = 960; // 1200ms, connection interal = interval * 1.25ms
    params.max_peripheral_latency = 0x00; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    params.superv_timeout_ms = 30*1000; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
    gap_set_peripheral_prefer_conn_parameters(&params);

    nv_record_blerec_init();

    app_ble_customif_init();

#ifdef CFG_SEC_CON
    // Note: for the product that needs secure connection feature while google
    // fastpair is not included, the ble private/public key should be
    // loaded from custom parameter section
    memcpy(ble_public_key, bes_demo_Public_key, sizeof(ble_public_key));
    memcpy(ble_private_key, bes_demo_private_key, sizeof(ble_private_key));
#endif

    app_ble_register_advertising(BLE_BASIC_ADV_HANDLE, app_ble_stub_adv_activity_prepare);

#if (BLE_AUDIO_ENABLED)
    app_ble_register_advertising(BLE_AUDIO_ADV_HANDLE, app_ble_audio_adv_activity_prepare);
#endif

#if defined(BLE_HID_ENABLE)
    ble_hid_device_init();
#endif

#if defined(BLE_HID_HOST)
    ble_hid_host_init();
#endif

#ifdef CFG_APP_AHP_SERVER
    ble_ahp_init();
#endif

#ifdef ANCS_ENABLED
    ble_ancs_init();
#endif

#if defined(ANCC_ENABLED)
    ble_ancc_init();
#endif

#if defined(BLE_IAS_ENABLED)
    ble_iac_init();
#endif

#if defined(CFG_APP_SAS_SERVER)
    ble_sass_init();
#endif

#if defined(BES_MOBILE_SAS)
    ble_sasc_init();
#endif

#ifdef CFG_APP_GFPS
    ble_gfps_init();
#endif

#ifdef SWIFT_ENABLED
    app_swift_init();
#endif

#if defined(BES_OTA) && !defined(OTA_OVER_TOTA_ENABLED)
    ble_ota_init();
#endif

#ifdef BLE_TOTA_ENABLED
    ble_tota_init();
#endif

#if defined(__AMA_VOICE__)
    ble_ai_ama_init();
#endif

#if defined(__DMA_VOICE__)
    ble_ai_dma_init();
#endif

#if defined(__GMA_VOICE__)
    ble_ai_gma_init();
#endif

#if defined(__SMART_VOICE__)
    ble_ai_smart_voice_init();
#endif

#if defined(__TENCENT_VOICE__)
    ble_ai_tencent_voice_init();
#endif

#if defined(DUAL_MIC_RECORDING)
    ble_ai_recording_init();
#endif

#if defined(__CUSTOMIZE_VOICE__)
    ble_ai_customize_init();
#endif

#ifdef CFG_APP_DATAPATH_SERVER
    ble_datapath_init();
#endif

#ifdef TILE_DATAPATH
    ble_tile_init();
#endif

#ifdef BLE_IAS_ENABLED
    ble_ias_init();
#endif
}

#endif /* BLE_HOST_SUPPORT */