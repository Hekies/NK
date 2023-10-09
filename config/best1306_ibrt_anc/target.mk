include config/best1306_ibrt/target.mk

#### ANC DEFINE START ######
export ANC_APP ?= 1

#### ANC CONFIG ######
export ANC_FB_CHECK         ?= 0
export ANC_FF_CHECK         ?= 0
export ANC_FF_ENABLED	    ?= 1
export ANC_FB_ENABLED	    ?= 1
export AUDIO_ANC_FB_MC_HW   ?= 1
export ANC_ASSIST_ENABLED   ?= 1
export AUDIO_SECTION_SUPPT  ?= 1
export ASSIST_LOW_RAM_MOD   ?= 1
export VOICE_ASSIST_PROMPT_LEAK_DETECT  ?= 1
export VOICE_ASSIST_NOISE               ?= 1
export VOICE_ASSIST_CUSTOM_LEAK_DETECT  ?= 0
##### ANC DEFINE END ######


AUDIO_HW_LIMITER ?= 0
ifeq ($(AUDIO_HEARING_COMPSATN),1)
AUDIO_HW_LIMITER := 1
endif
export AUDIO_OUTPUT_DAC2 ?= 0

APP_ANC_TEST ?= 0
ifeq ($(APP_ANC_TEST),1)
export TOTA_v2 := 1
endif

ifeq ($(ANC_ASSIST_UNUSED_ON_PHONE_CALL),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_UNUSED_ON_PHONE_CALL
endif

ifeq ($(ANC_APP),1)
KBUILD_CPPFLAGS += \
    -DANC_APP \
    -D__BT_ANC_KEY__
endif

ifeq ($(USE_CYBERON),1)

export THIRDPARTY_LIB ?= cyberon
KBUILD_CPPFLAGS += -D__CYBERON

export KWS_IN_RAM := 0
ifeq ($(KWS_IN_RAM),1)
LDS_CPPFLAGS += -DKWS_IN_RAM
endif #KWS_IN_RAM

endif #USE_CYBERON

export HAS_BT_SYNC = 1

#1306 not support switch anc mode directly
KBUILD_CPPFLAGS += -DSWITCH_MODE_WITHOUT_HW_FADE