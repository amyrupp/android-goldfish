//
// Copyright 2015-2017 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <android-base/macros.h>
#include <bt_vendor_lib.h>
#include <log/log.h>
#include <unistd.h>
#include <memory>

#include "usb_fwd.h"

#undef LOG_TAG
#define LOG_TAG "goldfish_bt_vendor"

// Setting this to 1 will give a crazy amount of logging info
#undef LOG_NDEBUG
#define LOG_NDEBUG 0

namespace goldfish {

class BtVendor {
 public:
  // Initializes vendor goldfish forward controller. Returns 0 on success, -1 on
  // error.
  static int Initialize(const bt_vendor_callbacks_t* p_cb,
                        unsigned char* /* local_bdaddr */) {
    ALOGV("BtVendor::Initialize: VInitializing goldfish bluetooth controller.");
    if (!p_cb) return -1;

    vendor_callbacks_ = *p_cb;

    bluetooth_module_.reset(BluetoothModuleFactory::create());
    ALOGI("BTVendor::Initialize goldfish module ready");
    return 0;
  }

  // Vendor specific operations. |opcode| is the opcode for Bluedroid's vendor
  // op definitions. |param| points to operation specific arguments. Return
  // value is dependent on the operation invoked, or -1 on error.
  static int Op(bt_vendor_opcode_t opcode, void* param) {
    ALOGV("BtVendor::Op: Opcode received in vendor library: %d", opcode);

    switch (opcode) {
      case BT_VND_OP_POWER_CTRL: {
        ALOGV("BtVendor::Op: BT_VND_OP_POWER_CTRL");
        int* state = static_cast<int*>(param);
        if (*state == BT_VND_PWR_OFF)
          ALOGV("BtVendor::Op: Turning Bluetooth off.");
        else if (*state == BT_VND_PWR_ON)
          ALOGV("BtVendor::Op: Turning Bluetooth on.");
        return 0;
      }

      case BT_VND_OP_USERIAL_OPEN: {
        ALOGI("BtVendor::Op: BT_VND_OP_USERIAL_OPEN");
        return bluetooth_module_->Open(param);
      }

      case BT_VND_OP_USERIAL_CLOSE:
        ALOGI("BtVendor::Op: BT_VND_OP_USERIAL_CLOSE");
        return bluetooth_module_->Close();

      case BT_VND_OP_FW_CFG:
        ALOGV("BtVendor::Op: BT_VND_OP_FW_CFG (Does nothing)");
        vendor_callbacks_.fwcfg_cb(BT_VND_OP_RESULT_SUCCESS);
        return 0;

      case BT_VND_OP_SCO_CFG:
        ALOGV("BtVendor::Op: BT_VND_OP_SCO_CFG (Does nothing)");
        vendor_callbacks_.scocfg_cb(BT_VND_OP_RESULT_SUCCESS);
        return 0;

      case BT_VND_OP_GET_LPM_IDLE_TIMEOUT:
        ALOGV("BtVendor::Op: BT_VND_OP_SCO_CFG");
        *((uint32_t*)param) = 1000;
        return 0;

      case BT_VND_OP_LPM_SET_MODE:
        ALOGV("BtVendor::Op: BT_VND_OP_LPM_SET_MODE (Does nothing)");
        vendor_callbacks_.lpm_cb(BT_VND_OP_RESULT_SUCCESS);
        return 0;

      case BT_VND_OP_LPM_WAKE_SET_STATE:
        ALOGV("BtVendor::Op: BT_VND_OP_LPM_WAKE_SET_STATE (Does nothing)");
        return 0;

      case BT_VND_OP_SET_AUDIO_STATE:
        ALOGV("BtVendor::Op: BT_VND_OP_SET_AUDIO_STATE (Does nothing)");
        return 0;

      case BT_VND_OP_EPILOG:
        ALOGV("BtVendor::Op: BT_VND_OP_EPILOG (Does nothing)");
        vendor_callbacks_.epilog_cb(BT_VND_OP_RESULT_SUCCESS);
        return 0;

      default:
        ALOGV("BtVendor::Op: Op not recognized.");
        return -1;
    }
    return 0;
  }

  // Closes the vendor interface and cleans up the global vendor manager object.
  static void CleanUp(void) {
    ALOGV("BtVendor::CleanUp: Cleaning up vendor library.");
    bluetooth_module_.reset();
  }

 private:
  static std::unique_ptr<IBluetoothModule> bluetooth_module_;
  static bt_vendor_callbacks_t vendor_callbacks_;
};

// Definition of static class members
std::unique_ptr<IBluetoothModule> BtVendor::bluetooth_module_;
bt_vendor_callbacks_t BtVendor::vendor_callbacks_;

}  // namespace goldfish

// Entry point of DLib.
const bt_vendor_interface_t BLUETOOTH_VENDOR_LIB_INTERFACE = {
    sizeof(bt_vendor_interface_t), goldfish::BtVendor::Initialize,
    goldfish::BtVendor::Op, goldfish::BtVendor::CleanUp};


