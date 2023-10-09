#ifndef _RATE_TESTS_H_
#define _RATE_TESTS_H_

/**
 ****************************************************************************************
 * @addtogroup RATE_TESTS Datapath Profile Server
 * @ingroup RATE_TEST
 * @brief Datapath Profile Server
 *
 * Datapath Profile Server provides functionalities to upper layer module
 * application. The device using this profile takes the role of Datapath Server.
 *
 * The interface of this role to the Application is:
 *  - Enable the profile role (from APP)
 *  - Disable the profile role (from APP)
 *  - Send data to peer device via notifications  (from APP)
 *  - Receive data from peer device via write no response (from APP)
 *
 *
 * @{
 ****************************************************************************************
 */


/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"
#include "ke_task.h"
#include "ke_msg.h"

#if (BLE_RATE_TEST_SERVER)
#include "prf_types.h"
#include "prf.h"
#include "rate_tests_task.h"
#include "prf_utils.h"


#define BLE_MAXIMUM_CHARACTERISTIC_DESCRIPTION    32

static const char custom_tx_desc[] = "Data Path TX Data";
static const char custom_rx_desc[] = "Data Path RX Data";



/*
 * DEFINES
 ****************************************************************************************
 */

#define RATE_TESTS_MAX_LEN            (509)    // consider the extended data length

#define RATE_TESTS_MANDATORY_MASK             (0x0F)
#define RATE_TESTS_BODY_SENSOR_LOC_MASK       (0x30)
#define RATE_TESTS_HR_CTNL_PT_MASK            (0xC0)

#define HRP_PRF_CFG_PERFORMED_OK        (0x80)

/*
 * MACROS
 ****************************************************************************************
 */

#define RATE_TESTS_IS_SUPPORTED(features, mask) ((features & mask) == mask)


/*
 * DEFINES
 ****************************************************************************************
 */
/// Possible states of the RATE_TESTS task
enum
{
    /// Idle state
    RATE_TESTS_IDLE,
    /// Connected state
    RATE_TESTS_BUSY,

    /// Number of defined states.
    RATE_TESTS_STATE_MAX,
};

///Attributes State Machine
enum
{
    RATE_TESTS_IDX_SVC,

    RATE_TESTS_IDX_TX_CHAR,
    RATE_TESTS_IDX_TX_VAL,
    RATE_TESTS_IDX_TX_NTF_CFG,
    RATE_TESTS_IDX_TX_DESC,

    RATE_TESTS_IDX_RX_CHAR,
    RATE_TESTS_IDX_RX_VAL,

    RATE_TESTS_IDX_RX_DESC,

    RATE_TESTS_IDX_NB,
};


/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Datapath Profile Server environment variable
typedef struct rate_tests_env
{
    prf_hdr_t hdr;
    /// Service Start Handle
    uint16_t    shdl;
    /// flag to mark whether notification is enabled
    uint8_t     isNotificationEnabled[BLE_CONNECTION_MAX];
    /// State of different task instances
    ke_state_t  state;
    /// GATT User local index
    uint8_t     user_lid;
}rate_tests_env_t;


/*
 * GLOBAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */


/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Retrieve HRP service profile interface
 *
 * @return HRP service profile interface
 ****************************************************************************************
 */
const struct prf_task_cbs* rate_tests_prf_itf_get(void);


/*
 * TASK DESCRIPTOR DECLARATIONS
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * Initialize task handler
 *
 * @param task_desc Task descriptor to fill
 ****************************************************************************************
 */
void rate_tests_task_init(struct ke_task_desc *task_desc, void *p_env);



#endif /* #if (BLE_RATE_TEST_SERVER) */

/// @} RATE_TESTS

#endif /* _RATE_TESTS_H_ */

