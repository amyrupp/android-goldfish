ifeq ($(AB_OTA_UPDATER),true)
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_C_INCLUDES += hardware/libhardware/include
LOCAL_C_INCLUDES += system/core/libsystem/include
LOCAL_CFLAGS += -Wno-unused-parameter
LOCAL_SHARED_LIBRARIES += liblog libcutils
LOCAL_SRC_FILES := bootcontrol.cpp
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_MODULE := bootctrl.ranchu
LOCAL_MODULE_OWNER := goldfish
LOCAL_VENDOR_MODULE := true
include $(BUILD_SHARED_LIBRARY)
endif
