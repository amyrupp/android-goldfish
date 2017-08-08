/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "usb_fwd.h"
#include "usb_device.h"

#include <android-base/macros.h>
#include <bt_vendor_lib.h>
#include <log/log.h>
#include <poll.h>
#include <unistd.h>

#undef LOG_TAG
#define LOG_TAG "goldfish_usb_fwd"

// Setting this to 0 will give a crazy amount of logging info
//#define LOG_NDEBUG 0

#define USB_CLASS_WIRELESS_CONTROLLER 0xe0
#define USB_CLASS_VENDOR_SPEC 0xff
#define CTRL_HEADER_SIZE 3
#define ACL_HEADER_SIZE 4

using namespace goldfish;

int NullModule::Open(void* param) { 
  int(*fd_array)[] = (int(*)[])param;

  (*fd_array)[CH_CMD] = 0;
  (*fd_array)[CH_EVT] = 0;
  (*fd_array)[CH_ACL_OUT] = 0;
  (*fd_array)[CH_ACL_IN] = 0;
  return CH_MAX; 
};

bool NullModule::Close() { return true; }

bool NullModule::Initialize() { return true; }

IBluetoothModule* BluetoothModuleFactory::create() {
  auto bluetooth_device = [](const usb_device_descriptor* desc) {
    // TODO(jansene): Qemu should give us the proper device info, as
    // qemu really knows what should be a bluetooth device. Some modules will
    // identify as USB_CLASS_VENDOR (wrong?) others as USB_WIRELESS_CONTROLLER
    // See http://www.usb.org/developers/defined_class for spec and what should
    // happen..
    return (desc->bDeviceClass == USB_CLASS_VENDOR_SPEC ||
            desc->bDeviceClass == USB_CLASS_WIRELESS_CONTROLLER) &&
           desc->bDeviceSubClass == 1 && desc->bDeviceProtocol == 1;
  };

  std::unique_ptr<UsbDevice> device(UsbDevice::Find(bluetooth_device));
  if (device == nullptr) {
    ALOGI(
        "BluetoothModuleFactory::Create: No device found, using NullModule..");
    return new NullModule();
  }

  std::unique_ptr<IBluetoothModule> module =
      std::make_unique<UsbForwardModule>(device.release());

  if (!module->Initialize()) {
    ALOGI(
        "BluetoothModuleFactory::Create: Failed to initialize device, "
        "reverting to NullModule");
    module = std::make_unique<NullModule>();
  }

  return module.release();
}

UsbForwardModule::~UsbForwardModule() { Close(); }

UsbForwardModule::UsbForwardModule(UsbDevice* device)
    : open_(false), device_(std::move(device)) {}

/**
 * Initializes the usb device by binding the to bluetooth interface endpoints
 * on the usb device.
 */
bool UsbForwardModule::Initialize() {
  auto bluetooth_interface = [](const struct usb_interface_descriptor* intf) {
    // TODO(jansene): Somehow qemu should give us the proper device info, as
    // qemu really knows what should be a bluetooth device. The interface specs
    // below identify the bluetooth interace endpoints.
    // See http://www.usb.org/developers/defined_class for spec.
    return (intf->bInterfaceClass == USB_CLASS_WIRELESS_CONTROLLER ||
            intf->bInterfaceClass == USB_CLASS_VENDOR_SPEC) &&
           intf->bInterfaceSubClass == 1 && intf->bInterfaceProtocol == 1;
  };

  return device_->Bind(bluetooth_interface);
}

int UsbForwardModule::Open(void* param) {
  ALOGV("UsbForwardModule::Open");

  // Refuse to open the 2nd time.
  if (open_.exchange(true))
    return false;

  int(*fd_array)[] = (int(*)[])param;

  if (pipe(ctrl_pipe_) || pipe(event_pipe_) || pipe(acl_in_pipe_) ||
      pipe(acl_out_pipe_)) {
    ALOGI("Unable top open, failed with: %s", strerror(errno));
    open_.store(false);
    return false;
    ;
  }

  (*fd_array)[CH_CMD] = ctrl_pipe_[1];
  (*fd_array)[CH_EVT] = event_pipe_[0];
  (*fd_array)[CH_ACL_OUT] = acl_out_pipe_[1];
  (*fd_array)[CH_ACL_IN] = acl_in_pipe_[0];
  ALOGV(
      "Opened forwarder with: ctrl_pipe_[0] = %d, ctrl_pipe_[1] = %d, "
      "event_pipe_[0] = %d, event_pipe_[1] = %d, acl_in_pipe_[0] = %d, "
      "acl_in_pipe_[1] = %d, acl_out_pipe_[0] = %d, acl_out_pipe_[1] = %d",
      ctrl_pipe_[0], ctrl_pipe_[1], event_pipe_[0], event_pipe_[1],
      acl_in_pipe_[0], acl_in_pipe_[1], acl_out_pipe_[0], acl_out_pipe_[1]);

  // Kick of the forwarders to/from the usb device.
  read_thread_ = std::thread([&] { FromUsbLoop(); });
  write_thread_ = std::thread([&] { ToUsbLoop(); });

  // We use communication mode "4"
  // 4 - CMD, EVT, ACL-In, ACL-Out are on their individual fd
  ALOGI("UsbForwardModule::Open: connected to %s", device_->Name().c_str());
  return CH_MAX;
}

void UsbForwardModule::ToUsbLoop() {
  ALOGV("UsbForwardModule::ToUsbLoop");
  struct pollfd fds[2] = {{.fd = ctrl_pipe_[0], .events = POLLIN},
                          {.fd = acl_out_pipe_[0], .events = POLLIN}};

  BluetoothPacket ctrl_packet = { .read_offset = 0};
  BluetoothPacket acl_packet = { .read_offset = 0};

  // Bluetooth control packets go to usb control transfer
  auto control_fwd = [&](uint8_t* data, size_t len) {
    return device_->SendCtrl(data, len);
  };

  // Bluetooth acl packets go as bulk to usb
  auto acl_fwd = [&](uint8_t* data, size_t len) {
    return device_->SendBulk(data, len);
  };

  // And we simply forward packets as long as we are open.
  while (open_.load()) {
    int ret = TEMP_FAILURE_RETRY(poll(fds, arraysize(fds), -1));

    if (ret < 0) {
      ALOGE("UsbForwardModule::ToUsbLoop:polling failure: %d", errno);
      break;
    }

    if (fds[0].revents == POLLIN)
      ReadPacket(&ctrl_packet, fds[0].fd, CTRL_PACKET, control_fwd);
    if (fds[1].revents == POLLIN) ReadPacket(&acl_packet, fds[1].fd, ACL_PACKET, acl_fwd);
  }

  ALOGV("UsbForwardModule::ToUsbLoop: Completed");
}

bool UsbForwardModule::ReadPacket(BluetoothPacket* packet, 
                                  int fd,
                                  PacketType type,
                                  data_transfer fwd) {
  int ret;
  int count = read(fd, packet->buffer + packet->read_offset,
                   sizeof(packet->buffer) - packet->read_offset);

  if (count <= 0) {
    ALOGV(
        "UsbForwardModule::ReadPacket, unable to read from fd: %d into buffer: "
        "%d, errno: %d",
        fd, count, errno);
    return false;
  }

  packet->read_offset += count;

  uint8_t* start = packet->buffer;
  uint8_t* end = start + packet->read_offset;

  int packet_length = 0;
  bool complete_packet = false;
  // process all packets between start and end
  while (end > start) {
    switch (type) {
      case CTRL_PACKET:
        if (end - start < CTRL_HEADER_SIZE) {
          // not a complete header
          return true;
        }

        packet_length = start[2] + CTRL_HEADER_SIZE;
        break;

      case ACL_PACKET:
        if (end - start < ACL_HEADER_SIZE) {
          // Not a complete header.
          return true;
        }

        packet_length = start[2] + ((int)start[3] << 8) + ACL_HEADER_SIZE;
        break;

      default:
        ALOGE("Unknown packet type: %d", type);
    }

    complete_packet = (end - start) >= packet_length;

    ALOGV("UsbForwardModule::ReadPacket, packet_length: %d, complete? :%d", packet_length, complete_packet);
    if (complete_packet) {
      ALOGV("UsbForwardModule::ReadPacket, forwarding to handler");
      // We don't care if handlers do not handle the packet properly.
      fwd(start, packet_length);
      start += packet_length;
    }
  }

  // copy any remaining bytes to beginning of buffer
  int remaining = end - start;
  if (UNLIKELY(remaining > 0)) {
    ALOGV("packet_buffer_read: shifting remaining %d bytes to beginning of buffer", remaining);
    memmove(packet->buffer, start, remaining);
  }
  packet->read_offset = remaining;

  return true;
}

void UsbForwardModule::FromUsbLoop() {
  ALOGV("UsbForwardModule::FromUsbLoop");
  auto forward_acls = [&](uint8_t* buf, size_t len) {
    return write(acl_in_pipe_[1], buf, len) >= 0;
  };
  auto forward_events = [&](uint8_t* buf, size_t len) {
    return write(event_pipe_[1], buf, len) >= 0;
  };

  // Keep forwarding acl & event packets while the
  // device is open.
  device_->Poll(forward_acls, forward_events);
  ALOGV("UsbForwardModule::FromUsbLoop: Completed");
}

bool UsbForwardModule::Close() {
  // Only close once..
  if (!open_.exchange(false))
    return false;

  ALOGV("UsbForwardModule::Close");
  device_->Close();

  close(ctrl_pipe_[0]);
  close(ctrl_pipe_[1]);
  close(event_pipe_[0]);
  close(event_pipe_[1]);
  close(acl_in_pipe_[0]);
  close(acl_in_pipe_[1]);
  close(acl_out_pipe_[0]);
  close(acl_out_pipe_[1]);

  read_thread_.join();
  write_thread_.join();
  return true;
}
