#include <stdint.h>
#include <stdlib.h>
#include "user_factory.h"
#include "earbud_ux_api.h"
#include "app_spp_tota.h"
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "user_factory_flash.h"

#define COMMU_TAIL   0x5C
#define COMMU_LENGTH 0x05

static COMMU_ERROR_CODE_T commu_set_talk_mic_ns9_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth);
static COMMU_ERROR_CODE_T commu_set_sn_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth);
static COMMU_ERROR_CODE_T commu_get_sn_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth);
typedef COMMU_ERROR_CODE_T (*COMMU_CALLBACK)(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth);

struct commu_handle_type {
    COMMU_CMD_T cmd;
    COMMU_CALLBACK callback;
};

const commu_handle_type commu_handle[] = {
    {SET_TALK_MIC_NS9_CMD, commu_set_talk_mic_ns9_handle},
    {SET_SN_CMD, commu_set_sn_handle},
    {GET_SN_CMD, commu_get_sn_handle},
};

static COMMU_ERROR_CODE_T app_commu_cmd_send(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth)
{
    TRACE(0, "%s", __func__);
    uint8_t ret = 0;
    uint8_t *buf = (uint8_t *)malloc(lenth + 8);
    if (buf == NULL) {
        return POINT_NULL_ERROR;
    }

    *buf = EARBUD_RESPONSE;
    *(buf + 1) = (uint8_t)(lenth + 4);
    *(buf + 2) = cmd;
    *(buf + 4) = COMMU_TAIL;

    if (lenth != 0) {
        memcpy(buf + 3, payload, lenth);
    }

    ret = (uint8_t)app_spp_tota_send_data(buf, lenth + 4);

    free(buf);

    if (ret != 0) {
        return SEND_ERROR;
    }
    
    return COMMU_SUCCESS;
}

static COMMU_ERROR_CODE_T commu_set_talk_mic_ns9_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth)
{
    TRACE(0, "%s", __func__);
    uint8_t mic_type = 0;
    if (payload == NULL) {
        return LENTH_ERROR;
    }

    mic_type = *payload;

    DUMP8("%02x ", payload, 1);

    if (mic_type == 0) {
        user_ibrt_struct.factory_set_NS9_flag = MIC_TEST_NS9_OPEN;
    } else {
        user_ibrt_struct.factory_set_NS9_flag = MIC_TEST_NS9_CLOSE;
    }
    return app_commu_cmd_send(cmd, payload, 1);
}

static COMMU_ERROR_CODE_T commu_set_sn_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth)
{
    TRACE(0, "%s", __func__);
    if (payload == NULL) {
        return LENTH_ERROR;
    }

    DUMP8("%02x", payload, SN_LENTH);
    user_flash_set_sn_handle(payload);

    return app_commu_cmd_send(cmd, payload, SN_LENTH);
}

static COMMU_ERROR_CODE_T commu_get_sn_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth)
{
    TRACE(0, "%s", __func__);
    payload = user_flash_get_sn_handle();
    return app_commu_cmd_send(cmd, payload, SN_LENTH);
}

static COMMU_ERROR_CODE_T app_commu_cmd_handle(COMMU_CMD_T cmd, uint8_t *payload, uint16_t lenth)
{
    TRACE(0, "%s", __func__);
    DUMP8("%02x ", payload, 1);
    COMMU_ERROR_CODE_T res = COMMAND_NOT_SUPPORTED_ERROR;
    for (uint8_t i = 0; i < (sizeof(commu_handle) / sizeof(commu_handle_type)); i++)
    {
        if(cmd == commu_handle[i].cmd)
        {
            if (cmd > GET_FACTORY_MODE_CMD) {
                return res;
            }

            if (commu_handle[i].callback != NULL) {
                res = commu_handle[i].callback(cmd, payload, lenth);
                return res;
            }
        }
    }
    return res;
}

uint8_t user_commu_parse(uint8_t *buf, uint16_t len)
{
    uint8_t *p_buf = buf;
    COMMU_ERROR_CODE_T ret = COMMU_SUCCESS;
    uint16_t lenth = 0;
    COMMU_CMD_T cmd = RESERVED_0;

    if (buf == NULL) {
        ret = POINT_NULL_ERROR;
        goto error;
    }

    if (len < COMMU_LENGTH) {
        ret = LENTH_ERROR;
        goto error;
    }
    
    if (*p_buf != EARBUD_COMMAND) {
        ret = TYPE_ERROR;
        goto error;
    }

    lenth = *(p_buf + 1);

    if(len == 5)
    {
        if( *(p_buf + 4) != COMMU_TAIL)
        {
            ret = TAIL_ERROR;
            goto error;
        }
    }
    else if(len == 22)
    {
        if( *(p_buf + 21) != COMMU_TAIL)
        {
            ret = TAIL_ERROR;
            goto error;
        }
    }

    cmd = (COMMU_CMD_T)(*(p_buf + 2));
    ret = app_commu_cmd_handle(cmd, p_buf + 3, lenth);

error:
    TRACE(0, "%s ret:%d", __func__, ret);
    if (ret >= IN_PROGRESS_ERROR) {
        ret = app_commu_cmd_send(cmd, (uint8_t *)(&ret), 1);
    }
    return (uint8_t)ret;
}
