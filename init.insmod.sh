#!/vendor/bin/sh -e

# Copyright (C) 2020 The Android Open Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

gf_insmod() {
  local m="$1"
  insmod "/vendor/lib/modules/$m.ko"
}

# see kernel/out/android-5.4/staging/lib/modules/5..../modules.dep for the order
gf_insmod "ac97_bus"
gf_insmod "dm-log"
gf_insmod "dm-region-hash"
gf_insmod "dm-mirror"
gf_insmod "dm-zero"
gf_insmod "dummy-cpufreq"
gf_insmod "dummy_hcd"
gf_insmod "failover"
gf_insmod "goldfish_address_space"
gf_insmod "goldfish_battery"
gf_insmod "goldfish_pipe"
gf_insmod "goldfish_rotary"
gf_insmod "goldfish_sync"
gf_insmod "mac80211_hwsim"
gf_insmod "net_failover"
gf_insmod "snd-ac97-codec"
gf_insmod "snd-hda-core"
gf_insmod "snd-hda-codec"
gf_insmod "snd-hda-codec-generic"
gf_insmod "snd-hda-codec-realtek"
gf_insmod "snd-intel-nhlt"
gf_insmod "snd-hda-intel"
gf_insmod "snd-intel8x0"
gf_insmod "ttm"
gf_insmod "veth"
gf_insmod "virtio-gpu"
gf_insmod "virtio-rng"
gf_insmod "virtio_console"
gf_insmod "virtio_input"
gf_insmod "virtio_net"
