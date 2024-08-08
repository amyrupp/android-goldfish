/*
* Copyright 2024 The Android Open Source Project
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
* http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*/

#pragma once
#include <gralloc_cb_bp.h>
#include "PlaneLayout.h"

const uint32_t CB_HANDLE_MAGIC_5 = CB_HANDLE_MAGIC_BASE | 0x5;

struct CbExternalMetadata {
    static constexpr uint64_t kMagicValue = 0x247439A87E42E932LLU;

    struct Smpte2086 {
        struct XyColor {
            float x;
            float y;
        };

        XyColor primaryRed;
        XyColor primaryGreen;
        XyColor primaryBlue;
        XyColor whitePoint;
        float maxLuminance;
        float minLuminance;
    };

    struct Cta861_3 {
        float maxContentLightLevel;
        float maxFrameAverageLightLevel;
    };

    uint64_t    magic;
    uint64_t    bufferID;
    PlaneLayout planeLayout[3];
    PlaneLayoutComponent planeLayoutComponent[4];
    Smpte2086   smpte2086;
    Cta861_3    cta861_3;
    int32_t     dataspace;
    int32_t     blendMode;

    uint8_t     planeLayoutSize;
    uint8_t     nameSize;
    bool        has_smpte2086;
    bool        has_cta861_3;

    char        name[127];
    char        unused[5];
};

static_assert((sizeof(CbExternalMetadata) % 16) == 0);

struct CbHandle : public cb_handle_t {
    CbHandle(int p_bufferFd,
             int p_hostHandleRefCountFd,
             uint32_t p_hostHandle,
             uint64_t p_usage,
             uint32_t p_width, uint32_t p_height,
             uint32_t p_format, uint32_t p_drmformat,
             uint32_t p_glFormat, uint32_t p_glType,
             uint32_t p_stride, uint32_t p_bufSize,
             void* p_bufPtr, uint32_t p_mmapedSize, uint64_t p_mmapedOffset,
             uint32_t p_externalMetadataOffset,
             uint32_t p_reservedRegionSize)
             : cb_handle_t(CB_HANDLE_MAGIC_5,
                           p_bufferFd, p_hostHandleRefCountFd, p_hostHandle,
                           p_format, p_drmformat, p_usage,
                           p_stride, p_bufSize, p_mmapedOffset)
             , bufferPtr64(reinterpret_cast<uintptr_t>(p_bufPtr))
             , width(p_width), height(p_height)
             , glFormat(p_glFormat), glType(p_glType)
             , mmapedSize(p_mmapedSize)
             , externalMetadataOffset(p_externalMetadataOffset)
             , reservedRegionSize(p_reservedRegionSize) {
        numFds = (p_hostHandleRefCountFd >= 0) ? 2 : 1;
        numInts = CB_HANDLE_NUM_INTS(numFds);
    }

    bool isValid() const {
        return (version == sizeof(native_handle_t)) &&
               (sizeof(*this) == ((numFds + numInts) * sizeof(int) + sizeof(native_handle_t))) &&
               (magic == CB_HANDLE_MAGIC_5);
    }

    char* getBufferPtr() const {
        return reinterpret_cast<char*>(static_cast<uintptr_t>(bufferPtr64));
    }

    void setBufferPtr(void* ptr) {
        bufferPtr64 = reinterpret_cast<uintptr_t>(ptr);
    }

    CbExternalMetadata& getExternalMetadata() const {
        CbExternalMetadata& m = *reinterpret_cast<CbExternalMetadata*>(
            getBufferPtr() + externalMetadataOffset);
        LOG_ALWAYS_FATAL_IF(m.magic != CbExternalMetadata::kMagicValue);
        return m;
    }

    uint64_t getID() const {
        return getExternalMetadata().bufferID;
    }

    char* getReservedRegion() const {
        return (getBufferPtr() + externalMetadataOffset + sizeof(CbExternalMetadata));
    }

    static CbHandle* from(void* p) {
        if (!p) { return nullptr; }
        CbHandle* cb = static_cast<CbHandle*>(p);
        return cb->isValid() ? cb : nullptr;
    }

    static const CbHandle* from(const void* p) {
        return from(const_cast<void*>(p));
    }

    static CbHandle* from_unconst(const void* p) {
        return from(const_cast<void*>(p));
    }

    uint64_t        bufferPtr64;

    const uint32_t  width;                  // buffer width
    const uint32_t  height;                 // buffer height
    const uint32_t  glFormat;               // OpenGL format enum used for host h/w color buffer
    const uint32_t  glType;                 // OpenGL type enum used when uploading to host

    const uint32_t  mmapedSize;             // real allocation side
    const uint32_t  externalMetadataOffset; // relative to bufferPtr
    const uint32_t  reservedRegionSize;     // gralloc5 reserved area

    uint32_t        lockedLeft;
    uint32_t        lockedTop;
    uint32_t        lockedWidth;
    uint32_t        lockedHeight;

    uint8_t         lockedUsage;
    uint8_t         unused[2];
};
