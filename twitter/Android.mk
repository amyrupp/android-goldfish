# Build libqemu tests, included from main Android.mk

# The first test program is a simple TCP server that will send back
# anything it receives from the client.
#
# Copyright 2008 The Android Open Source Project

# We're moving the emulator-specific platform libs to
# development.git/tools/emulator/. The following test is to ensure
# smooth builds even if the tree contains both versions.
#

LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)

ifeq ($(HOST_ARCH),$(filter $(HOST_ARCH),x86 x86_64))
LOCAL_CFLAGS += -D__X86__
endif

LOCAL_MODULE := libtwitter
# LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_SRC_FILES := 	pipe_util.c \
			twitter.c

LOCAL_SHARED_LIBRARIES := liblog

include $(BUILD_SHARED_LIBRARY)
