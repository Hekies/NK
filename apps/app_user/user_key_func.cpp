#ifdef JX_29506_KEY_FUNC
#include "user_key_func.h"
#include "app_key.h"
#include "hal_trace.h"
#include "btapp.h"
#include "app_tws_ibrt_conn_api.h"
#include "app_ibrt_middleware.h"
#include "app_media_player.h"
#include "bt_common_define.h"

void usr_key_handle_func_click(uint32_t key_code)
{
    if(key_code == APP_KEY_CODE_FN1)
    {
        bt_key_handle_bt_func_click();
    }
}

void usr_key_handle_func_double(uint32_t key_code)
{
    TRACE(1, "usr_key_handle_func_double, key_code:%d", key_code);
    if(key_code == APP_KEY_CODE_FN1)
    {
        if(app_ibrt_conn_is_tws_connected())
            bt_tws_key_handle_func_doubleclick();
        else
            bt_freeman_key_handle_func_doubleclick();
    }
}

void usr_key_handle_func_triple(uint32_t key_code)
{
    if(key_code == APP_KEY_CODE_FN1)
        bt_key_handle_func_tripleclick();
}

void usr_key_handle_func_longpress(uint32_t key_code)
{
    if(key_code == APP_KEY_CODE_FN1)
        bt_key_handle_func_longpress();
}

void usr_key_handle_func_repeat(uint32_t key_code)
{
    if(key_code == APP_KEY_CODE_FN1 && app_tws_ibrt_tws_link_connected())
        bt_key_handle_func_repeat();
}
#endif //JX_29506_KEY_FUNC