cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iplatform/drivers/ana \
                    $(BLUETOOTH_ADAPTER_INCLUDES)


ifeq ($(VOICE_PROMPT),1)
CFLAGS_app_battery.o += -DMEDIA_PLAYER_SUPPORT
endif

ifeq ($(IBRT),1)
ifeq ($(IBRT_UI),1)
subdir-ccflags-y += \
    -Iservices/ux/common/ibrt/app_ibrt/inc \
    -Iservices/ux/common/ibrt/ibrt_core/inc 
endif
endif

ifeq ($(CHARGER_1802),1)
CFLAGS_app_battery.o += -DCHARGER_1802
endif

ifeq ($(ROM_UTILS_ON)-$(CHIP),1-best1306)
subdir-ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc_rom_adapter/inc
else
ifeq ($(SBC_REDUCE_SIZE),1)
subdir-ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc_reduce/inc \
	-Iservices/multimedia/audio/codec/sbc_reduce/src/inc
else
subdir-ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc/inc \
	-Iservices/multimedia/audio/codec/sbc/src/inc
endif
endif
subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iutils/cqueue \
    -Iapps/app_user \
    -Iplatform/drivers/ana/best1306 \
    -Iservices/nv_section/userdata_section \
    -Iplatform/drivers/bt \
    -Iapps/earbuds/conn \
    -Iservices/audio_bt

subdir-ccflags-y += -Iservices/ux/common/ibrt/ibrt_middleware/inc \
					-Iservices/ux/product/earbud_tws/inc  \
					-Iservices/communication \
					-Iservices/norflash_api \
					-Iservices/nv_section/factory_section \
					-Iservices/ux/common/ibrt/app_ibrt/inc \
					-Iservices/ux/common/ibrt/ibrt_ui/inc \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iservices/ota/bes_ota/inc \
					-Iapps/factory \
					-Ibthost/services/bt_app/inc \
					-Ibthost/adapter/inc/bt/common \
					-Iservices/multimedia/audio/codec/lc3/fixed_point/inc \
					-Iplatform/hal \
					-Iplatform/drivers/ana \
					-Iservices/multimedia/rbcodec \
                    -Iservices/multimedia/audio/process/resample/include \
                    -Iservices/multimedia/audio/process/filters/include \
                    -Iservices/multimedia/audio/process/drc/include \
					-Ispps/audioplayers \
					-Iservices/audio_manager \
					-Iplatform/hal/best1306 \
					-Iutils/hsm
