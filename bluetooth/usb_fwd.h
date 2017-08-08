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
#ifndef __GOLDFISH_USB_FWD_H
#define __GOLDFISH_USB_FWD_H

#include "usb_device.h"
#include <android-base/macros.h>
#include <atomic>
#include <functional>
#include <stdint.h>
#include <thread>

namespace goldfish {
class IBluetoothModule {
 public:
  virtual ~IBluetoothModule() = default;
  virtual int Open(void* fd_array) = 0;
  virtual bool Close() = 0;
  virtual bool Initialize() = 0;
};

class BluetoothModuleFactory {
 public:
  static IBluetoothModule* create();
};

/**
 * This module is to be used when no bluetooth is available,
 * this will /dev/null all the operations.
 */
class NullModule : public IBluetoothModule {
 public:
  NullModule() = default;
  virtual ~NullModule() = default;

  int Open(void* fd_array) override;
  bool Close() override;
  bool Initialize() override;
};

/**
 * This module will forward all the bluetooth packets
 * to the attached bluetooth usb device. It will forward the
 * HCI packets to the appropriate ctl/transfer port.
 */
class UsbForwardModule : public IBluetoothModule {
 public:
  UsbForwardModule(UsbDevice* device);
  virtual ~UsbForwardModule();

  int Open(void* fd_array) override;
  bool Close() override;
  bool Initialize() override;

 private:
  DISALLOW_COPY_AND_ASSIGN(UsbForwardModule);

  struct BluetoothPacket {
    uint8_t buffer[4096];
    int read_offset;
  };

  enum PacketType { CTRL_PACKET, ACL_PACKET };

  void ToUsbLoop();
  void FromUsbLoop();

  /**
   * Reconstuct a bluetooth packet read from the given fd of the given type.
   * Calls the callback once a complete packet has been reconstructed.
   */
  bool ReadPacket(BluetoothPacket* packet, int fd, PacketType type, data_transfer fwd);

  std::thread read_thread_;
  std::thread write_thread_;
  std::atomic<bool> open_;
  std::unique_ptr<UsbDevice> device_;

  // Various pipes used to move data around
  int ctrl_pipe_[2];
  int event_pipe_[2];
  int acl_in_pipe_[2];
  int acl_out_pipe_[2];
};

}  // namespace goldfish
#endif /* __GOLDFISH_USB_FWD_H */
