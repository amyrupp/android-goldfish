/*
* Copyright (C) 2011 The Android Open Source Project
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
#ifndef __COMMON_HOST_CONNECTION_H
#define __COMMON_HOST_CONNECTION_H

#include "IOStream.h"
#include "renderControl_enc.h"

class GLESv1Encoder;
class gles1_client_context_t;
class GLESv2Encoder;
class gles2_client_context_t;

class HostConnection
{
public:
    static HostConnection *get();
    ~HostConnection();

    GLESv1Encoder *gles1Encoder();
    GLESv2Encoder *gles2Encoder();
    renderControl_encoder_context_t *rcEncoder();

    void flush() {
        if (m_stream) {
            m_stream->flush();
        }
    }

private:
    HostConnection();
    static gles1_client_context_t *s_getGLESv1Context();
    static gles2_client_context_t *s_getGLESv2Context();

private:
    IOStream *m_stream;
    GLESv1Encoder  *m_gles1Enc;
    GLESv2Encoder  *m_gles2Enc;
    renderControl_encoder_context_t *m_rcEnc;
};

#endif
