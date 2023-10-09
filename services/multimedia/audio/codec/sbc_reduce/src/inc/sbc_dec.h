/*
 * sbc_dec.h
 *
 *  Created on: 2021Äê2ÔÂ28ÈÕ
 *      Author: DELL
 */
#pragma once
#ifndef __SBC_DEC_H__
#define __SBC_DEC_H__

#include "sbc_com.h"

/** get the size of sbc decoder instance
 * @return: return the size of sbc decoder instance
 */
EXTERNC int sbc_decoder_get_size();

/** reset the sbc decoder
 * @param handle[in]:the decoder instance
 */
EXTERNC bool sbc_decoder_init(void*handle);

/** sbc decode process
 *@param handle[in]: the decoder instance
 *@param input[in]: the vlc input data
 *@param size[in]: the vlc input data size
 *@param pcm[out]: the output pcm
 *@return: the input data used size
 */
EXTERNC int sbc_decode(void*handle,void*input,int size,pcm_s16_t*pcm);

/** sbc get info from decoder handle
 * @param handle[in]
 * @param info[out]
 */
EXTERNC void sbc_decoder_get_info(void*handle,sbc_info_t*info);

EXTERNC const sbc_info_t* sbc_decoder_get_pinfo(void*handle);

#endif /*  */
