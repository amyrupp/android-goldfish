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
#ifndef __GOLDFISH_USB_DEVICE_H
#define __GOLDFISH_USB_DEVICE_H

#include <android-base/macros.h>
#include <functional>
#include <stdint.h>
#include <string>
#include <usbhost/usbhost.h>

namespace goldfish {

using data_transfer = std::function<bool(uint8_t*, size_t)>;
using is_device = std::function<bool(const usb_device_descriptor*)>;
using is_of_interface = std::function<bool(struct usb_interface_descriptor*)>;

class UsbDevice {
 public:
  ~UsbDevice();

  /**
   * Send data using bulk transfer to the usb device
   */
  bool SendBulk(uint8_t* data, size_t length);

  /**
   * Control transfer, usually used for command an status operations.
   */
  bool SendCtrl(uint8_t* data, size_t length);

  /**
   * Blocks and waits for data until the devices is closed. Will
   * call the data_transfer callbacks in case of bulk data or events
   */
  void Poll(data_transfer bulk_receive, data_transfer event_receive);

  /**
   * Binds the bulk, contol and events endpoints of the usb device
   * to the requested interface
   */
  bool Bind(is_of_interface requested_interface);
  void Close();
  std::string Name();

  /**
   * Returns the first device that matches the given device description
   * or nullptr if no such device can be found
   */
  static UsbDevice* Find(is_device requested_device);

 private:
  DISALLOW_COPY_AND_ASSIGN(UsbDevice);
  UsbDevice(struct usb_device* device);

  struct usb_endpoint_descriptor* acl_in_ep_ = nullptr;
  struct usb_endpoint_descriptor* acl_out_ep_ = nullptr;
  struct usb_endpoint_descriptor* event_ep_ = nullptr;
  struct usb_device* device_;
  bool closed_ = false;
};
}  // namespace goldfish
#endif /* __GOLDFISH_USB_DEVICE_H */
