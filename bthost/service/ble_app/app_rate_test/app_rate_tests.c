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
/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */

#include "rwip_config.h"     // SW configuration
#include "app_ble_cmd_handler.h"

#if (BLE_RATE_TEST_SERVER)

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "gapc_msg.h"
#include "app.h"
#include "app_rate_tests.h"
#include "app_task.h"
#include "rate_tests_task.h"
#include "co_bt.h"
#include "prf_types.h"
#include "prf_utils.h"
#include "arch.h"                    // Platform Definitions
#include "prf.h"
#include "string.h"
#if defined(IBRT) && defined(IBRT_UI_V1)
#include "app_ibrt_ui.h"
#endif

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// health thermometer application environment structure
struct app_rate_test_server_env_tag app_rate_test_server_env =
{
    BLE_INVALID_CONNECTION_INDEX,
    false
};

static app_rate_test_server_disconnected_done_t disconnected_done_callback = NULL;
static app_rate_test_server_connected_done_t connected_done_callback = NULL;
static app_rate_test_server_conn_param_update_done_t conn_param_update_done_callback = NULL;
static app_rate_test_server_tx_done_t tx_done_callback = NULL;

/*
 * GLOBAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */
void app_rate_test_server_mtu_exchanged_handler(uint8_t conidx, uint16_t mtu)
{

}

void app_rate_test_server_connected_evt_handler(uint8_t conidx)
{
    TRACE(0,"app rate_test server connected.");
    app_rate_test_server_env.connectionIndex = conidx;

    if (NULL != connected_done_callback)
    {
        connected_done_callback(conidx);
    }
}

void app_rate_test_server_conn_param_updated_evt_handler(uint8_t conidx, uint16_t interval)
{
    TRACE(0,"app rate_test server conn param updated.");
    app_rate_test_server_env.connectionIndex = conidx;

    if (NULL != conn_param_update_done_callback)
    {
        conn_param_update_done_callback(conidx, interval);
    }

}

void app_rate_test_server_disconnected_evt_handler(uint8_t conidx)
{
    if (conidx == app_rate_test_server_env.connectionIndex)
    {
        TRACE(0,"app rate_test server dis-connected.");
        app_rate_test_server_env.connectionIndex = BLE_INVALID_CONNECTION_INDEX;
        app_rate_test_server_env.isNotificationEnabled = false;

    }
    if (NULL != disconnected_done_callback)
    {
        disconnected_done_callback(conidx);
    }
    tx_done_callback = NULL;

}

void app_rate_test_server_init(void)
{
    // Reset the environment
    app_rate_test_server_env.connectionIndex =  BLE_INVALID_CONNECTION_INDEX;
    app_rate_test_server_env.isNotificationEnabled = false;
}

void app_add_rate_tests(void)
{
    TRACE(1, "app_rate_test_add_rate_tests %d", TASK_ID_RATE_TESTS);
    struct gapm_profile_task_add_cmd *req = KE_MSG_ALLOC_DYN(GAPM_PROFILE_TASK_ADD_CMD,
                                                  TASK_GAPM, TASK_APP,
                                                  gapm_profile_task_add_cmd, 0);

    // Fill message
    req->operation = GAPM_PROFILE_TASK_ADD;
    req->sec_lvl = SVC_SEC_LVL(NOT_ENC);
    req->user_prio = 0;
    req->app_task = TASK_APP;
    req->start_hdl = 0;

    req->prf_api_id = TASK_ID_RATE_TESTS;

    // Send the message
    ke_msg_send(req);
}

void app_rate_test_server_send_data_via_notification(uint8_t* ptrData, uint32_t length)
{
    struct ble_rate_test_send_data_req_t * req = KE_MSG_ALLOC_DYN(RATE_TESTS_SEND_DATA_VIA_NOTIFICATION,
                                                prf_get_task_from_id(TASK_ID_RATE_TESTS),
                                                TASK_APP,
                                                ble_rate_test_send_data_req_t,
                                                length);
    req->connecionIndex = app_rate_test_server_env.connectionIndex;
    req->length = length;
    memcpy(req->value, ptrData, length);

    ke_msg_send(req);
}

void app_rate_test_server_send_data_via_indication(uint8_t* ptrData, uint32_t length)
{
    struct ble_rate_test_send_data_req_t * req = KE_MSG_ALLOC_DYN(RATE_TESTS_SEND_DATA_VIA_INDICATION,
                                                prf_get_task_from_id(TASK_ID_RATE_TESTS),
                                                TASK_APP,
                                                ble_rate_test_send_data_req_t,
                                                length);
    req->connecionIndex = app_rate_test_server_env.connectionIndex;
    req->length = length;
    memcpy(req->value, ptrData, length);

    ke_msg_send(req);
}

/**
 ****************************************************************************************
 * @brief Handles health thermometer timer
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int app_rate_test_server_msg_handler(ke_msg_id_t const msgid,
                              void const *param,
                              ke_task_id_t const dest_id,
                              ke_task_id_t const src_id)
{
    // Do nothing

    return (KE_MSG_CONSUMED);
}

bool app_rate_test_server_is_ccc_enabled(void)
{
    return app_rate_test_server_env.isNotificationEnabled;
}

static int app_rate_test_server_tx_ccc_changed_handler(ke_msg_id_t const msgid,
        struct ble_rate_test_tx_notif_config_t *param,
        ke_task_id_t const dest_id,
        ke_task_id_t const src_id)
{
    app_rate_test_server_env.isNotificationEnabled = param->isNotificationEnabled;

    if (app_rate_test_server_env.isNotificationEnabled)
    {
        // the app rate_test server is connected when receiving the first enable CCC request
        if (BLE_INVALID_CONNECTION_INDEX == app_rate_test_server_env.connectionIndex)
        {
            uint8_t conidx = KE_IDX_GET(src_id);
            app_rate_test_server_connected_evt_handler(conidx);
        }
    }

    return (KE_MSG_CONSUMED);
}

static int app_rate_test_server_tx_data_sent_handler(ke_msg_id_t const msgid,
                              struct ble_rate_test_tx_sent_ind_t *param,
                              ke_task_id_t const dest_id,
                              ke_task_id_t const src_id)
{
    // TRACE(0,"[%s] 0x%x",__func__, param->status);

    // if(param->status)
    //     return (KE_MSG_CONSUMED);

    if (NULL != tx_done_callback)
    {
        tx_done_callback();
    }

    return (KE_MSG_CONSUMED);
}

static int app_rate_test_server_rx_data_received_handler(ke_msg_id_t const msgid,
                              struct ble_rate_test_rx_data_ind_t *param,
                              ke_task_id_t const dest_id,
                              ke_task_id_t const src_id)
{
    // loop back the received data
    //app_rate_test_server_send_data_via_notification(param->data, param->length);

    return (KE_MSG_CONSUMED);
}

void app_rate_test_server_register_disconnected_done(app_rate_test_server_disconnected_done_t callback)
{
    disconnected_done_callback = callback;
}

void app_rate_test_server_register_connected_done(app_rate_test_server_connected_done_t callback)
{
    connected_done_callback = callback;
}

void app_rate_test_server_register_conn_param_update_done(app_rate_test_server_conn_param_update_done_t callback)
{
    conn_param_update_done_callback = callback;
}

void app_rate_test_server_register_tx_done(app_rate_test_server_tx_done_t callback)
{
    tx_done_callback = callback;
}
/*
 * LOCAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// Default State handlers definition
const struct ke_msg_handler app_rate_test_server_msg_handler_list[] =
{
    // Note: first message is latest message checked by kernel so default is put on top.
    {KE_MSG_DEFAULT_HANDLER,        (ke_msg_func_t)app_rate_test_server_msg_handler},

    {RATE_TESTS_TX_CCC_CHANGED,     (ke_msg_func_t)app_rate_test_server_tx_ccc_changed_handler},
    {RATE_TESTS_TX_DATA_SENT,       (ke_msg_func_t)app_rate_test_server_tx_data_sent_handler},
    {RATE_TESTS_RX_DATA_RECEIVED,   (ke_msg_func_t)app_rate_test_server_rx_data_received_handler},
};

const struct app_subtask_handlers app_rate_test_server_table_handler =
    {&app_rate_test_server_msg_handler_list[0], (sizeof(app_rate_test_server_msg_handler_list)/sizeof(struct ke_msg_handler))};

#endif //BLE_APP_RATE_TEST_SERVER

/// @} APP
