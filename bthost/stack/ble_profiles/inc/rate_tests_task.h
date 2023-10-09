#ifndef _RATE_TESTS_TASK_H_
#define _RATE_TESTS_TASK_H_

/**
 ****************************************************************************************
 * @addtogroup RATE_TESTSTASK Task
 * @ingroup RATE_TESTS
 * @brief Heart Rate Profile Task.
 *
 * The RATE_TESTSTASK is responsible for handling the messages coming in and out of the
 * @ref RATE_TESTS collector block of the BLE Host.
 *
 * @{
 ****************************************************************************************
 */


/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <stdint.h>
#include "rwip_task.h" // Task definitions
#include "rate_test_common.h"

/*
 * DEFINES
 ****************************************************************************************
 */
/// Messages for Data Path Server Profile
enum rate_tests_msg_id
{
    RATE_TESTS_TX_CCC_CHANGED = TASK_FIRST_MSG(TASK_ID_RATE_TESTS),

    RATE_TESTS_TX_DATA_SENT,

    RATE_TESTS_RX_DATA_RECEIVED,

    RATE_TESTS_SEND_DATA_VIA_NOTIFICATION,

    RATE_TESTS_SEND_DATA_VIA_INDICATION,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// @} RATE_TESTSTASK

#endif /* _RATE_TESTS_TASK_H_ */
