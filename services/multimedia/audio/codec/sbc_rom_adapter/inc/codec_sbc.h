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
#ifndef _CODEC_SBC_H
#define _CODEC_SBC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "bluetooth_bt_api.h"

typedef S32 REAL;

typedef U8 btif_sbc_sample_freq_t;
#define BTIF_SBC_CHNL_SAMPLE_FREQ_16    0
#define BTIF_SBC_CHNL_SAMPLE_FREQ_32    1
#define BTIF_SBC_CHNL_SAMPLE_FREQ_44_1  2
#define BTIF_SBC_CHNL_SAMPLE_FREQ_48    3

typedef U8 btif_sbc_channel_mode_t;
#define BTIF_SBC_CHNL_MODE_MONO          0
#define BTIF_SBC_CHNL_MODE_DUAL_CHNL     1
#define BTIF_SBC_CHNL_MODE_STEREO        2
#define BTIF_SBC_CHNL_MODE_JOINT_STEREO  3

typedef U8 btif_sbc_alloc_method_t;
#define BTIF_SBC_ALLOC_METHOD_LOUDNESS   0
#define BTIF_SBC_ALLOC_METHOD_SNR        1

#define BTIF_SBC_MAX_NUM_BLK             16
#define BTIF_SBC_MAX_NUM_SB              8
#define BTIF_SBC_MAX_NUM_CHNL            2
#define BTIF_SBC_MAX_PCM_DATA            512

#define BTIF_SBC_DEC_ALL                 0
#define BTIF_SBC_DEC_LEFT                1
#define BTIF_SBC_DEC_RIGHT               2

#define BTIF_SBC_SPLIT_LEFT              1
#define BTIF_SBC_SPLIT_RIGHT             2

#define BTIF_MSBC_BLOCKS	15

typedef U8 btif_sbc_alloc_method_t;
#define BTIF_SBC_ALLOC_METHOD_LOUDNESS   0
#define BTIF_SBC_ALLOC_METHOD_SNR        1

typedef struct {
    U8 bitPool;
    btif_sbc_sample_freq_t sampleFreq;
    btif_sbc_channel_mode_t channelMode;
    btif_sbc_alloc_method_t allocMethod;
    U8 numBlocks;
    U8 numSubBands;
    U8 numChannels;
    U8 mSbcFlag;
} btif_sbc_stream_info_t;

typedef struct {
    U8 bitPool;
    uint8_t sampleFreq;
    uint8_t channelMode;
    uint8_t allocMethod;
    U8 numBlocks;
    U8 numSubBands;
    U8 numChannels;
    U8 mSbcFlag;
} btif_sbc_stream_info_short_t;

typedef struct {
    btif_sbc_stream_info_t streamInfo;
    char reserved[2096];
} btif_sbc_encoder_t;

typedef enum {
    BTIF_SBC_DECODER_CHANNEL_SELECT_SELECT_STEREO = 0,
    BTIF_SBC_DECODER_CHANNEL_SELECT_SELECT_LRMERGE,
    BTIF_SBC_DECODER_CHANNEL_SELECT_LCHNL,
    BTIF_SBC_DECODER_CHANNEL_SELECT_RCHNL,
} BTIF_SBC_DECODER_CHANNEL_SELECT_E;

typedef struct {
    btif_sbc_stream_info_t streamInfo;
    char reserved[5340];
    int maxPcmLen;
} btif_sbc_decoder_t;

typedef struct {
    list_entry_t node;
    uint16_t reserved_data_size;
    uint16_t reserved_header_size;
    uint8_t *data;
    uint16_t dataLen;
    uint16_t frameSize;
    btif_bt_packet_t packet;
    uint16_t dataSent;
    uint16_t frmDataSent;
} btif_a2dp_sbc_packet_t;

typedef struct  {
    btif_sbc_sample_freq_t  sampleFreq;
    uint8_t             numChannels;
    uint16_t            dataLen;
    uint8_t            *data;
} btif_sbc_pcm_data_t;

void btif_sbc_init_decoder(btif_sbc_decoder_t *Decoder);

bt_status_t btif_sbc_decode_frames(
    btif_sbc_decoder_t *Decoder, uint8_t *Buff, uint16_t Len,
    uint16_t *BytesParsed, btif_sbc_pcm_data_t *PcmData, uint16_t MaxPcmData,
    float* gains);

bt_status_t btif_sbc_decode_frames_select_channel(
    btif_sbc_decoder_t *Decoder, uint8_t *Buff, uint16_t Len,
    uint16_t *BytesParsed, btif_sbc_pcm_data_t *PcmData, uint16_t MaxPcmData,
    float* gains, BTIF_SBC_DECODER_CHANNEL_SELECT_E channel);

bt_status_t btif_sbc_decode_frames_parser(
    btif_sbc_decoder_t *Decoder, uint8_t *Buff, uint16_t Len,
    uint16_t *BytesParsed);

void btif_sbc_init_encoder(btif_sbc_encoder_t *Encoder);

bt_status_t btif_sbc_encode_frames(
    btif_sbc_encoder_t *Encoder, btif_sbc_pcm_data_t *PcmData,
    uint16_t *BytesEncoded, uint8_t *Buff, uint16_t *Len, uint16_t MaxSbcData);

void btif_plc_update_sbc_decoder_state(
    btif_sbc_encoder_t *Encoder, btif_sbc_pcm_data_t *PcmData,
    btif_sbc_decoder_t *Decoder, float *gain);

#ifdef __cplusplus
}
#endif

#endif /* CODEC_SBC */
