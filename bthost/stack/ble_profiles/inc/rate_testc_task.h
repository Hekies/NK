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

#ifndef _RATE_TESTC_TASK_H_
#define _RATE_TESTC_TASK_H_

/**
 ****************************************************************************************
 * @addtogroup RATE_TESTCTASK Task
 * @ingroup RATE_TESTC
 * @brief Heart Rate Profile Task.
 *
 * The RATE_TESTCTASK is responsible for handling the messages coming in and out of the
 * @ref RATE_TESTC collector block of the BLE Host.
 *
 * @{
 ****************************************************************************************
 */


/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <stdint.h>
#include "rwip_task.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/// Messages for Data Path client Profile
enum rate_testc_msg_id
{
    RATE_TESTC_TX_CCC_CHANGED = TASK_FIRST_MSG(TASK_ID_RATE_TESTC),

    RATE_TESTC_TX_DATA_SENT,

    RATE_TESTC_RX_DATA_RECEIVED,

    RATE_TESTC_NOTIFICATION_RECEIVED,

    RATE_TESTC_SEND_DATA_VIA_WRITE_COMMAND,

    RATE_TESTC_SEND_DATA_VIA_WRITE_REQUEST,

    RATE_TESTC_CONTROL_NOTIFICATION,

    RATE_TESTC_DISCOVER,

};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */



/// @} RATE_TESTCTASK

#endif /* _RATE_TESTC_TASK_H_ */
