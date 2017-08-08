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
#include "usb_device.h"
#include <android-base/macros.h>
#include <log/log.h>
#include <sstream>

#undef LOG_TAG
#define LOG_TAG "goldfish_usb_device"

// Setting this to 0 will give a crazy amount of logging info
//#define LOG_NDEBUG 0

#define USB_COMM_TIMEOUT 100

using namespace goldfish;

UsbDevice::~UsbDevice() {
  Close();
}

UsbDevice::UsbDevice(struct usb_device* device) : device_(device) {
}

void UsbDevice::Close() {
  ALOGV("UsbDevice::Close");
  if (!closed_) usb_device_close(device_);

  closed_ = true;
}

bool UsbDevice::SendBulk(uint8_t* data, size_t length) {
  ALOGV("UsbDevice::SendBulk: length: %d", length);
  if (closed_) return false;

  int ret;
  do {
    ret = usb_device_bulk_transfer(device_, acl_out_ep_->bEndpointAddress, data,
                                   length, USB_COMM_TIMEOUT);
    data += ret;
    length -= ret;
  } while (ret > 0 && length != 0);

  if (ret < 0) {
    ALOGV("UsbDevice::SendBulk: usb_device_bulk_transfer failed, ret: %d, err: %s", ret,
          strerror(errno));
  }

  return ret == 0;
}

bool UsbDevice::SendCtrl(uint8_t* data, size_t length) {
  ALOGV("UsbDevice::SendCtrl: length: %d", length);
  if (closed_) return false;

  int ret = usb_device_control_transfer(
      device_, USB_TYPE_CLASS | USB_RECIP_DEVICE | USB_DIR_OUT, 0, 0, 0, data,
      length, USB_COMM_TIMEOUT);
  if (ret < 0) {
    ALOGV("UsbDevice::SendCtrl: usb_device_control_transfer failed, ret: %d, err: %s",
          ret, strerror(errno));
  }
  return ret;
}

bool UsbDevice::Bind(is_of_interface requested_interface) {
  ALOGV("UsbDevice::Bind");
  if (closed_) return false;

  struct usb_descriptor_iter iter;
  struct usb_descriptor_header* desc;
  struct usb_interface_descriptor* usb_iface = NULL;

  // Let's find the interface..
  usb_descriptor_iter_init(device_, &iter);
  while ((desc = usb_descriptor_iter_next(&iter)) != NULL) {
    struct usb_interface_descriptor* intf =
        (struct usb_interface_descriptor*)desc;
    if (requested_interface(intf) &&
        desc->bDescriptorType == USB_DT_INTERFACE) {
      usb_iface = intf;
      break;
    }
  }

  if (!usb_iface) {
    ALOGE("UsbDevice::Bind: interface of requested type cannot be found.");
    return false;
  }

  // Now find the endpoints.
  usb_descriptor_iter_init(device_, &iter);
  while ((desc = usb_descriptor_iter_next(&iter)) != NULL) {
    if (desc->bDescriptorType == USB_DT_ENDPOINT) {
      struct usb_endpoint_descriptor* ep_desc =
          (struct usb_endpoint_descriptor*)desc;
      int xferType = ep_desc->bmAttributes & USB_ENDPOINT_XFERTYPE_MASK;
      int direction = ep_desc->bEndpointAddress & USB_ENDPOINT_DIR_MASK;

      if (xferType == USB_ENDPOINT_XFER_INT) {
        event_ep_ = ep_desc;
      } else if (xferType == USB_ENDPOINT_XFER_BULK) {
        if (direction == USB_DIR_IN) {
          acl_in_ep_ = ep_desc;
        } else {
          acl_out_ep_ = ep_desc;
        }
      }
    }
  }

  if (usb_device_claim_interface(device_, 0)) {
    // Try to load kernel drivers and connect again.
    usb_device_connect_kernel_driver(device_, 0, 1);

    if (usb_device_claim_interface(device_, 0)) {
      ALOGE("UsbDevice::Bind: unable to claim interface: %s", strerror(errno));
      return false;
    }
  }

  return acl_in_ep_ && acl_out_ep_ && event_ep_;
}

std::string UsbDevice::Name() {
  std::ostringstream str;
  str << "Device " << usb_device_get_name(device_) << " ID [" << std::hex
      << usb_device_get_vendor_id(device_) << ":"
      << usb_device_get_product_id(device_) << "]";
  return str.str();
}

UsbDevice* UsbDevice::Find(is_device requested_device) {
  ALOGV("UsbDevice::Find");
  struct usb_device* device = nullptr;
  struct usb_host_context* ctx = usb_host_init();
  if (!ctx) {
    return nullptr;
  }

  auto discover = std::make_pair(requested_device, &device);
  usb_host_run(
      ctx,
      [](const char* name, void* data) {
        ALOGV("UsbDevice::Find: considering %s", name);
        struct usb_device* dev = usb_device_open(name);
        if (!dev) return 0;
        auto desc = usb_device_get_device_descriptor(dev);
        auto pair =
            reinterpret_cast<std::pair<is_device, struct usb_device**>*>(data);
        if (pair->first(desc)) {
          ALOGV("UsbDevice::Find: match for: %s", name);
          *(pair->second) = dev;
          return 1;
        }
        usb_device_close(dev);
        return 0;
      },
      [](const char* name ATTRIBUTE_UNUSED, void* data ATTRIBUTE_UNUSED) { return 1; },
      [](void* data ATTRIBUTE_UNUSED) { return 1; },
      &discover);

  return device ? new UsbDevice(device) : nullptr;
}

void UsbDevice::Poll(data_transfer bulk_receive, data_transfer event_receive) {
  ALOGV("UsbDevice::Poll");
  // Do we need more request buffers?
  struct usb_request* bulk_req = usb_request_new(device_, acl_in_ep_);
  struct usb_request* event_req = usb_request_new(device_, event_ep_);
  char bulk_buffer[512];
  char event_buffer[512];
  struct usb_request* req;

  bulk_req->buffer = bulk_buffer;
  bulk_req->buffer_length = sizeof(bulk_buffer);
  event_req->buffer = event_buffer;
  event_req->buffer_length = sizeof(event_buffer);

  usb_request_queue(bulk_req);
  usb_request_queue(event_req);

  while (!closed_) {
    req = usb_request_wait(device_, USB_COMM_TIMEOUT);
    if (req) {
      if (req == bulk_req) {
        ALOGV("UsbDevice::Poll: received bulk request");
        bulk_receive((uint8_t*) req->buffer, req->actual_length);
      } else {
        ALOGV("UsbDevice::Poll: received event request");
        event_receive((uint8_t*) req->buffer, req->actual_length);
      }

      usb_request_queue(req);
    }
  }

  usb_request_free(bulk_req);
  usb_request_free(event_req);
}
