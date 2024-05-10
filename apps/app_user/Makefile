cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += -Iservices/ux/common/ibrt/ibrt_middleware/inc \
					-Iservices/multimedia/audio/codec/sbc/inc \
					-Iservices/ux/common/ibrt/ibrt_core/inc  \
					-Iservices/ux/product/earbud_tws/inc  \
					-Iservices/communication \
					-Iservices/norflash_api \
					-Iservices/nv_section/factory_section \
					-Iservices/tota_v2 \
					-Iplatform/drivers/bt \
					-Iservices/ux/common/ibrt/ibrt_middleware/inc \
					-Iservices/ux/common/ibrt/app_ibrt/inc \
					-Iservices/ux/common/ibrt/ibrt_ui/inc \
					-Iservices/ux/common/ibrt/ibrt_core/inc \
					-Iservices/ota/bes_ota/inc \
					-Iapps/earbuds/conn \
					-Iapps/factory \
					-Iapps/battery \
					-Iutils/cqueue \
					-Ibthost/services/bt_app/inc \
					-Ibthost/adapter/inc/bt/common \
					-Iservices/multimedia/audio/codec/lc3/fixed_point/inc \
					-Iplatform/hal \
					-Iplatform/drivers/ana \
					-Iservices/multimedia/rbcodec \
                    -Iservices/multimedia/audio/process/resample/include \
                    -Iservices/multimedia/audio/process/filters/include \
                    -Iservices/multimedia/audio/process/drc/include \
					-Iservices/nv_section/userdata_section \
					-Ispps/audioplayers \
					-Iservices/audio_manager \
					-Iservices/audio_bt \
					-Ibthost/services/bt_app/inc \
					-Iplatform/drivers/ana/best1306 \
					-Iplatform/hal/best1306 \
					-Ibthost/service/ble_app_new/inc \
					-Iservices/audio_process \
					-Iutils/crc16 \
					-Iutils/hsm \
					-Iapps/main
