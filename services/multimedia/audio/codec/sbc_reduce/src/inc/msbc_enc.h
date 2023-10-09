#pragma once
#ifndef __MSBC_ENC_H__
#define __MSBC_ENC_H__

#include "sbc_com.h"

/** get the size of msbc encoder instance
 * @return: return the size of msbc encoder instance
 */
EXTERNC int msbc_encoder_get_size();

/** reset the msbc encoder
 * @param handle[in]:the encoder instance
 */
EXTERNC bool msbc_encoder_init(void*handle);

/** msbc decode process
 *@param handle[in]: the decoder instance
 *@param pcm[in]: the input pcm
 *@param output[in]: the vlc output buff
 *@param max[in]: the vlc output buff size

 *@return: the vlc size
 */
EXTERNC int msbc_encode(void*handle,pcm_s16_t*pcm,void*output,int max);

/** msbc get info from decoder handle
 * @param handle[in]
 * @param info[out]
 */
EXTERNC void msbc_encoder_get_info(void*handle,sbc_info_t*info);
#endif

