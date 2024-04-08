#ifdef JX_29506_KEY_FUNC
#include <stdint.h>
#include <stdlib.h>
#include "user_key.h"
#include "hal_trace.h"
#include "app_key.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_keyboard.h"
#include "audio_policy.h"
#include "app_ibrt_internal.h"
#include "app_media_player.h"

uint16_t keyval_first_outbox_giveup = 0;

void app_tws_ibrt_key_search_ui(APP_KEY_STATUS *status, void *param);
void app_play_touch_tone(APP_KEY_STATUS *status, void *param);

const APP_KEY_HANDLE user_ibrt_key_cfg[] = {
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOWN},"app_ibrt_service_test_key", app_play_touch_tone, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_UP},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_TRIPLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGLONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_REPEAT},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},

    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOWN},"app_ibrt_service_test_key", app_play_touch_tone, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_UP},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_TRIPLECLICK},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGLONGPRESS},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_REPEAT},"app_ibrt_service_test_key", app_tws_ibrt_key_search_ui, NULL},
};

void app_play_touch_tone(APP_KEY_STATUS *status, void *param)
{
    media_PlayAudio(AUD_ID_BT_TOUCH, 0);
}

void app_tws_ibrt_key_search_ui(APP_KEY_STATUS *status, void *param)
{
    TRACE(0, "app_tws_ibrt_key_search_ui");
    uint8_t device_id = app_bt_audio_get_device_for_user_action();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if(keyval_first_outbox_giveup)
    {
        return;
    }

    if (IBRT_SLAVE == app_tws_get_ibrt_role(&curr_device->remote) && (status->event != HAL_KEY_EVENT_LONGLONGPRESS))
    {
        app_ibrt_if_keyboard_notify_v2(&curr_device->remote, status, param);
    }
    else
    {
        user_ibrt_struct.is_peer_key = false;
        app_ibrt_normal_ui_handle_key_v2(&curr_device->remote, status, param);
    }
}

void usr_key_func_init(void)
{
    TRACE(0, "user_key_ibrt_handle_init");
    app_key_handle_clear();
    for (uint8_t i = 0; i < ARRAY_SIZE(user_ibrt_key_cfg); i++)
    {
        app_key_handle_registration(&user_ibrt_key_cfg[i]);
    }
}
#endif
