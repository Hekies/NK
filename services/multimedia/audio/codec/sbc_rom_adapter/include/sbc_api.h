/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __SBC_API__
#define __SBC_API__

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;

void sbc_decoder_init(void *Decoder);

int sbc_frames_decode_select_channel(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesDecoded,
    void *PcmData, uint16_t MaxPcmData, float* gains, int channel_select);

int sbc_frames_parser(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesDecoded);

void sbc_encoder_init(void *Encoder);

int sbc_frames_encode(
    void *Encoder, void *PcmData, uint16_t *BytesEncoded, uint8_t *Buff,
    uint16_t *Len, uint16_t MaxSbcData);

int sbc_frames_decode(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesParsed,
    void *PcmData, uint16_t MaxPcmData, float* gains);

void btif_sbc_init_decoder_real(void *Decoder);

int btif_sbc_decode_frames_real(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesParsed,
    void *PcmData, uint16_t MaxPcmData, float* gains);

int btif_sbc_decode_frames_select_channel_real(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesParsed,
    void *PcmData, uint16_t MaxPcmData, float* gains, int channel);

int btif_sbc_decode_frames_parser_real(
    void *Decoder, uint8_t *Buff, uint16_t Len, uint16_t *BytesParsed);

void btif_sbc_init_encoder_real(void *Encoder);

int btif_sbc_encode_frames_real(
    void *Encoder, void *PcmData, uint16_t *BytesEncoded, uint8_t *Buff,
    uint16_t *Len, uint16_t MaxSbcData);

void btif_plc_update_sbc_decoder_state_real(
    void *Encoder, void *PcmData, void *Decoder, float *gain);

#ifdef __cplusplus
}
#endif

#endif