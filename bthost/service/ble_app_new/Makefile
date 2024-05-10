cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

obj-y += ../../../utils/retention_ram/

ccflags-y += -DBLUETOOTH_BLE_IMPL

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    $(BLE_PROFILES_INCLUDES) \
    $(BLE_STACK_INCLUDES) \
    -I$(BLE_PROFILES_DIR_PATH)/hogp \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogpbh/api \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogpbh/src \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogpd/api \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogpd/src \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogprh/api \
    -I$(BLE_PROFILES_DIR_PATH)/hogp/hogprh/src \
    -I$(BLE_PROFILES_DIR_PATH)/bas/basc/api \
    -I$(BLE_PROFILES_DIR_PATH)/bas/basc/src \
    -I$(BLE_PROFILES_DIR_PATH)/bas/bass/api \
    -I$(BLE_PROFILES_DIR_PATH)/bas/bass/src \
    -I$(BLE_PROFILES_DIR_PATH)/dis/diss/api  \
    -I$(BLE_PROFILES_DIR_PATH)/dis/diss/src  \
    -I$(BLE_PROFILES_DIR_PATH)/sas/api  \
    -I$(BLE_APP_DIR_PATH)/app_dis/ \
    -I$(BLE_APP_DIR_PATH)/app_ahp \
    -I$(BLE_APP_DIR_PATH)/app_sas \
    -Iservices/voicepath/$(VOICE_DATAPATH_TYPE) \
    -Iservices/audio_process \
    -Iapps/audioplayers/a2dp_decoder \
    -Iservices/lea_player/inc \
    -Iservices/fs/fat \
    -Iservices/fs/sd \
    -Iservices/fs/fat/ChaN \
    -Iservices/overlay \
    -Iservices/nvrecord \
    -Iservices/resources \
    -Iservices/voicepath/ \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/retention_ram \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iutils/intersyshci \
    -Iutils/heap \
    -Iutils/hsm \
    -Iutils/crc16 \
    -Iutils/hwtimer_list \
    -Iutils/aes_cmac \
    -Iutils/ \
    -Iapps/battery \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/bt_sync \
    -Iapps/audioplayers \
    -Iapps/factory \
    -Iapps/app_user \
    -Iservices/audio_dump/include \
    -Iservices/bridge/ \
    -Iservices/multimedia/speech/inc \
    -Iservices/audio_bt \
    -Iservices/bt_sync \
    -Iservices/voicepath/gsound/gsound_custom/inc \
    -Iservices/voicepath/gsound/gsound_custom/src \
    -Iservices/voicepath/gsound/gsound_target_api_read_only \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/transport \
    -Iservices/app_ai/inc \
    -Iservices/multimedia/audio/codec/sbc/inc \
    -Iservices/multimedia/audio/codec/lc3/inc \
    -Iservices/ux/common/ibrt/ibrt_middleware/inc \
    -Iservices/ux/common/ibrt/ibrt_core/inc \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/voicepath/gsound/gsound_target \
    -Iservices/nv_section/factory_section \
    -Ithirdparty/tile \
    -Ithirdparty/tile/tile_target \
    -Ithirdparty/tile/tile_common/tile_assert \
    -Ithirdparty/tile/tile_common/tile_features \
    -Ithirdparty/tile/tile_common/tile_gatt_db \
    -Ithirdparty/tile/tile_common/tile_player \
    -Ithirdparty/tile/tile_common/tile_service \
    -Ithirdparty/tile/tile_common/tile_storage \
    -Iservices/ota \
    -Iservices/aob_app/gaf_app \
    -Iservices/audio_manager \
    -Iapps/earbuds/conn \
    -Iutils/encrypt \
    -Iapps/anc/inc \
    -Iservices/multimedia/audio/process/filters/include \
    -Iservices/osif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_PLAYBACK_RESAMPLE
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_CAPTURE_RESAMPLE
endif
ifeq ($(BES_OTA_BASIC),1)
ifeq ($(IBRT_OTA),1)
ccflags-y += -Iservices/ibrt_ota/inc
else
ccflags-y += -Iservices/ota
endif
endif

ifeq ($(IBRT),1)
ifeq ($(IBRT_UI),1)
subdir-ccflags-y += \
    -Iservices/ux/common/ibrt/ibrt_core/inc  \
    -Iservices/ux/common/ibrt/ibrt_ui/inc \
    -Iservices/ux/common/ibrt/app_ibrt/inc \
    -Iservices/ux/product/earbud_tws/inc
endif
endif

ifeq ($(BES_OTA),1)
ccflags-y += -Iservices/ota/bes_ota/inc
endif

ifeq ($(BISTO_ENABLE),1)
ccflags-y += \
    -I$(BLE_APP_DIR_PATH)/app_gfps
endif

ifeq ($(BLE_AUDIO_ENABLED),1)
ccflags-y += \
    -Iservices/audio_manager \
    -Iservices/ux/common/ble_audio_core/inc
endif


ifeq ($(mHDT_LE_SUPPORT),1)
ccflags-y += \
    -I$(BLE_STACK_DIR_PATH)/inc/mhdt
endif
