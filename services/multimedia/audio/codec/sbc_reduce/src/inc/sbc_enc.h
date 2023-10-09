#pragma once
#ifndef __SBC_ENC_H__
#define __SBC_ENC_H__

#include "sbc_com.h"

/** get the size of sbc encoder instance
 * @return: return the size of sbc encoder instance
 */
EXTERNC int sbc_encoder_get_size();

/** reset the sbc encoder
 * @param handle[in]:the encoder instance
 * @param info[in]:set encoder paramer
 */
EXTERNC bool sbc_encoder_init(void*handle, sbc_info_t* info);

/** sbc decode process
 *@param handle[in]: the decoder instance
 *@param pcm[in]: the input pcm
 *@param output[in]: the vlc output buff
 *@param max[in]: the vlc output buff size

 *@return: the vlc size
 */
EXTERNC int sbc_encode(void*handle,pcm_s16_t*pcm,void*output,int max);

/** sbc get info from decoder handle
 * @param handle[in]
 * @param info[out]
 */
EXTERNC void sbc_encoder_get_info(void*handle,sbc_info_t*info);
#endif
