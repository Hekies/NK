ifeq ($(MALLEUS_SECP_ENABLE), 1)

LIB_BIN_DIR := malleus/secp/
obj-y := libsecp_V1.0.1_017029_1.a

ifeq ($(MALLEUS_SECP_OTA_EFFECT), 1)
obj-y += SECP_Effect.o
endif

endif