#ifndef USER_KEY_FUNC_H
#define USER_KEY_FUNC_H

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef JX_29506_KEY_FUNC

#include "stdio.h"
#include "stdint.h"
#include "stdlib.h"

void usr_key_handle_func_click(uint32_t key_code);
void usr_key_handle_func_double(uint32_t key_code);
void usr_key_handle_func_triple(uint32_t key_code);
void usr_key_handle_func_longpress(uint32_t key_code);
void usr_key_handle_func_longlongpress(uint32_t key_code);
void usr_key_handle_func_repeat(uint32_t key_code);
#endif //JX_29506_KEY_FUNC

#ifdef __cplusplus
}
#endif

#endif