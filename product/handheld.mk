#
# Copyright (C) 2023 The Android Open Source Project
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

# The handheld specific parts of generic.mk should be moved here to prevent
# adding them to non-handheld devices (which will add generic.mk).
#
# Then handheld.mk will be split later even further into phone.mk and tablet.mk,
# this way wear or tablet products will not get phone stuff.
#
# If wear needs radio, they will have to add it explicitly, e.g. by adding
# device/generic/goldfish/product/radio.mk.

$(call inherit-product, device/generic/goldfish/product/generic.mk)
