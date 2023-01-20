/*
 * Copyright (C) 2023 The Android Open Source Project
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

#define FAILURE_DEBUG_PREFIX "exif"

#include <android-base/properties.h>
#include <system/camera_metadata.h>

#include "exif.h"
#include "debug.h"

namespace android {
namespace hardware {
namespace camera {
namespace provider {
namespace implementation {
namespace exif {
namespace {

struct ExifMemDeleter {
    void operator()(ExifMem* allocator) const {
        exif_mem_unref(allocator);
    }
};

typedef std::unique_ptr<ExifMem, ExifMemDeleter> ExifMemPtr;

ExifEntry* allocateEntry(ExifMem* mem, const ExifTag tag, const ExifFormat format,
                         const size_t numComponents) {
    ExifEntry* e = exif_entry_new_mem(mem);
    const size_t size = numComponents * exif_format_get_size(format);
    e->data = static_cast<unsigned char*>(exif_mem_alloc(mem, size));
    e->size = size;
    e->tag = tag;
    e->components = numComponents;
    e->format = format;
    return e;
}

void appendEntry(ExifData* edata, ExifMem* mem,
                 const ExifIfd ifd, const ExifTag tag) {
    ExifEntry* e = exif_entry_new_mem(mem);
    exif_entry_initialize(e, tag);
    exif_content_add_entry(edata->ifd[ifd], e);
    exif_entry_unref(e);
}

void appendEntryU16(ExifData* edata, ExifMem* mem,
                    const ExifIfd ifd, const ExifTag tag,
                    const uint32_t value) {
    ExifEntry* e = allocateEntry(mem, tag, EXIF_FORMAT_SHORT, 1);
    exif_set_long(e->data, exif_data_get_byte_order(edata), value);
    exif_content_add_entry(edata->ifd[ifd], e);
    exif_entry_unref(e);
}

void appendEntryU32(ExifData* edata, ExifMem* mem,
                    const ExifIfd ifd, const ExifTag tag,
                    const uint32_t value) {
    ExifEntry* e = allocateEntry(mem, tag, EXIF_FORMAT_LONG, 1);
    exif_set_long(e->data, exif_data_get_byte_order(edata), value);
    exif_content_add_entry(edata->ifd[ifd], e);
    exif_entry_unref(e);
}

void appendEntryR32(ExifData* edata, ExifMem* mem,
                    const ExifIfd ifd, const ExifTag tag,
                    const uint32_t num, const uint32_t dem) {
    const ExifRational value = { num, dem };
    ExifEntry* e = allocateEntry(mem, tag, EXIF_FORMAT_RATIONAL, 1);
    exif_set_rational(e->data, exif_data_get_byte_order(edata), value);
    exif_content_add_entry(edata->ifd[ifd], e);
    exif_entry_unref(e);
}

void appendEntryS(ExifData* edata, ExifMem* mem,
                  const ExifIfd ifd, const ExifTag tag,
                  const char* value, const size_t size) {
    ExifEntry* e = allocateEntry(mem, tag, EXIF_FORMAT_ASCII, size);
    memcpy(e->data, value, size);
    exif_content_add_entry(edata->ifd[ifd], e);
    exif_entry_unref(e);
}

}  // namespace

ExifDataPtr createExifData(const CameraMetadata& metadata,
                           const Rect<uint16_t> size) {
    const camera_metadata_t* const rawMetadata =
        reinterpret_cast<const camera_metadata_t*>(metadata.metadata.data());
    camera_metadata_ro_entry_t metadataEntry;

    ExifMemPtr allocator(exif_mem_new_default());
    ExifDataPtr exifData(exif_data_new_mem(allocator.get()));

    exif_data_set_option(exifData.get(), EXIF_DATA_OPTION_FOLLOW_SPECIFICATION);
    exif_data_set_data_type(exifData.get(), EXIF_DATA_TYPE_COMPRESSED);
    exif_data_set_byte_order(exifData.get(), EXIF_BYTE_ORDER_INTEL);
    exif_data_fix(exifData.get());

    {
        const std::string v = base::GetProperty("ro.product.manufacturer", "");
        appendEntryS(exifData.get(), allocator.get(), EXIF_IFD_0, EXIF_TAG_MAKE,
                     v.c_str(), v.size() + 1);
    }
    {
        const std::string v = base::GetProperty("ro.product.model", "");
        appendEntryS(exifData.get(), allocator.get(), EXIF_IFD_0, EXIF_TAG_MODEL,
                     v.c_str(), v.size() + 1);
    }

    appendEntry(exifData.get(), allocator.get(), EXIF_IFD_0, EXIF_TAG_DATE_TIME);
    appendEntry(exifData.get(), allocator.get(), EXIF_IFD_EXIF, EXIF_TAG_DATE_TIME_DIGITIZED);

    if ((size.width > 0) && (size.height > 0)) {
        appendEntryU32(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_PIXEL_X_DIMENSION, size.width);
        appendEntryU32(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_PIXEL_Y_DIMENSION, size.width);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_JPEG_ORIENTATION,
                                       &metadataEntry)) {
        unsigned v;
        switch (metadataEntry.data.i32[0]) {
        default:
        case 0:     v = 1; break;
        case 90:    v = 6; break;
        case 180:   v = 3; break;
        case 270:   v = 8; break;
        }

        appendEntryU16(exifData.get(), allocator.get(), EXIF_IFD_0,
                       EXIF_TAG_ORIENTATION, v);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_LENS_APERTURE,
                                       &metadataEntry)) {
        const float v = metadataEntry.data.f[0];
        appendEntryR32(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_FNUMBER, uint32_t(v * 1000U), 1000U);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_LENS_FOCAL_LENGTH,
                                       &metadataEntry)) {
        const float v = metadataEntry.data.f[0];
        appendEntryR32(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_FOCAL_LENGTH, uint32_t(v * 1000U), 1000U);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_FLASH_MODE,
                                       &metadataEntry)) {
        const unsigned v =
            (metadataEntry.data.i32[0] == ANDROID_FLASH_MODE_OFF) ? 0 : 1;
        appendEntryU16(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_FLASH, v);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_SENSOR_EXPOSURE_TIME,
                                       &metadataEntry)) {
        int64_t num = metadataEntry.data.i64[0];
        uint32_t dem = 1000000000U;
        while (num > std::numeric_limits<uint32_t>::max()) {
            num /= 10;
            dem /= 10;
        }

        appendEntryR32(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_EXPOSURE_TIME, uint32_t(num), dem);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_SENSOR_SENSITIVITY,
                                       &metadataEntry)) {
        appendEntryU16(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_ISO_SPEED_RATINGS, metadataEntry.data.i32[0]);
    }

    if (!find_camera_metadata_ro_entry(rawMetadata, ANDROID_CONTROL_AWB_MODE,
                                       &metadataEntry)) {
        const unsigned v =
            (metadataEntry.data.i32[0] == ANDROID_CONTROL_AWB_MODE_AUTO) ? 0 : 1;

        appendEntryU16(exifData.get(), allocator.get(), EXIF_IFD_EXIF,
                       EXIF_TAG_WHITE_BALANCE, v);
    }




    return exifData;
}

void* exifDataAllocThumbnail(ExifData* const edata, const size_t size) {
    // WARNING: maloc and free must match the functions that are used in
    // exif_mem_new_default (see above) to manage memory. They will be used in
    // exif_data_free to deallocate memory allocated here.
    void* mem = malloc(size);
    if (mem) {
        if (edata->data) {
            free(edata->data);
        }
        edata->size = size;
        edata->data = static_cast<uint8_t*>(mem);
    }
    return mem;
}

void ExifDataDeleter::operator()(ExifData* p) const {
    exif_data_free(p);
}

}  // namespace exif
}  // namespace implementation
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
