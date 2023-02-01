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

#include <vector>

#define GL_GLEXT_PROTOTYPES
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#undef GL_GLEXT_PROTOTYPES

#include "debug.h"
#include "gles2.h"

namespace android {
namespace hardware {
namespace camera {
namespace provider {
namespace implementation {
namespace gles2 {
namespace {
GLuint loadShader(const GLenum type, const char* shaderSrc) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        return FAILURE(0);
    }

    glShaderSource(shader, 1, &shaderSrc, nullptr);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if(infoLen > 1) {
            std::vector<char> msg(infoLen + 1);
            glGetShaderInfoLog(shader, infoLen, nullptr, msg.data());
            msg[infoLen] = 0;
            ALOGE("%s:%d: error compiling shader '%s' (type=%d), msg='%s'",
                  __func__, __LINE__, shaderSrc, type, msg.data());
        }
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}


} // namespace

GLuint createProgram(const char* vertexShaderStr,
                     const char* fragmentShaderStr,
                     const char* const* programAttribs) {
    const GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexShaderStr);
    if (!vertexShader) {
        return 0;
    }

    const GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentShaderStr);
    if (!fragmentShader) {
        glDeleteShader(vertexShader);
        return 0;
    }

    const GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(fragmentShader);
        glDeleteShader(vertexShader);
        return FAILURE(false);
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    for (GLuint index = 0; ; ++index, ++programAttribs) {
        const char* attr = *programAttribs;
        if (attr) {
            glBindAttribLocation(program, index, attr);
        } else {
            break;
        }
    }

    glLinkProgram(program);

    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint infoLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLen);
        if(infoLen > 1) {
            std::vector<char> msg(infoLen + 1);
            glGetProgramInfoLog(program, infoLen, nullptr, msg.data());
            msg[infoLen] = 0;
            ALOGE("%s:%d: error linking shaders '%s' and `%s`, msg='%s'",
                  __func__, __LINE__, vertexShaderStr, fragmentShaderStr,
                  msg.data());
        }

        glDeleteProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(vertexShader);
        return FAILURE(0);
    }

    glDeleteShader(vertexShader);
    glDeleteShader(vertexShader);

    return program;
}

}  // namespace gles2
}  // namespace implementation
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
