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
#define EGL_EGLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#undef EGL_EGLEXT_PROTOTYPES
#undef GL_GLEXT_PROTOTYPES

#include "abc3d.h"
#include "debug.h"

namespace android {
namespace hardware {
namespace camera {
namespace provider {
namespace implementation {
namespace abc3d {
constexpr char kTag[] = "abc3d";

#define RETURN_CTOR_FAILED(S) \
    ALOGE("%s:%s:%d %s failed", kTag, __func__, __LINE__, S); return;

AutoImageKHR::AutoImageKHR(const EGLDisplay display, const EGLImageKHR eglImage)
        : mEglDisplay(display), mEglImage(eglImage) {}

AutoImageKHR::AutoImageKHR(AutoImageKHR&& rhs)
        : mEglDisplay(rhs.mEglDisplay)
        , mEglImage(std::exchange(rhs.mEglImage, EGL_NO_IMAGE_KHR)) {}

AutoImageKHR& AutoImageKHR::operator=(AutoImageKHR&& rhs) {
    if (this != &rhs) {
        mEglDisplay = rhs.mEglDisplay;
        mEglImage = std::exchange(rhs.mEglImage, EGL_NO_IMAGE_KHR);
    }
    return *this;
}

AutoImageKHR::~AutoImageKHR() {
    if (mEglImage != EGL_NO_IMAGE_KHR) {
        eglDestroyImageKHR(mEglDisplay, mEglImage);
    }
}

AutoImageKHR
EglWeakCurrentContext::createImageKHR(const EGLClientBuffer clientBuf) const {
    static const EGLint imageAttrs[] = {EGL_IMAGE_PRESERVED_KHR, EGL_TRUE, EGL_NONE};

    EGLImageKHR eglImageKHR = eglCreateImageKHR(
        mEglDisplay, EGL_NO_CONTEXT, EGL_NATIVE_BUFFER_ANDROID,
        clientBuf, imageAttrs);
    if (eglImageKHR == EGL_NO_IMAGE_KHR) {
        return AutoImageKHR(mEglDisplay, FAILURE(EGL_NO_IMAGE_KHR));
    } else {
        return AutoImageKHR(mEglDisplay, eglImageKHR);
    }
}

EglCurrentContext::EglCurrentContext(const EGLDisplay display)
        : mEglDisplay(display) {}

EglCurrentContext::EglCurrentContext(EglCurrentContext&& rhs)
        : mEglDisplay(std::exchange(rhs.mEglDisplay, EGL_NO_DISPLAY)) {}

EglCurrentContext& EglCurrentContext::operator=(EglCurrentContext&& rhs) {
    if (this != &rhs) {
        mEglDisplay = std::exchange(rhs.mEglDisplay, EGL_NO_DISPLAY);
    }
    return *this;
}

EglCurrentContext::~EglCurrentContext() {
    if (mEglDisplay != EGL_NO_DISPLAY) {
        LOG_ALWAYS_FATAL_IF(!eglMakeCurrent(mEglDisplay, EGL_NO_SURFACE,
                                            EGL_NO_SURFACE, EGL_NO_CONTEXT));
    }
}

EglContext::EglContext(EglContext&& rhs)
        : mEglDisplay(std::exchange(rhs.mEglDisplay, EGL_NO_DISPLAY))
        , mEglContext(std::exchange(rhs.mEglContext, EGL_NO_CONTEXT))
        , mEglSurface(std::exchange(rhs.mEglSurface, EGL_NO_SURFACE)) {}

EglContext& EglContext::operator=(EglContext&& rhs) {
    if (this != &rhs) {
        mEglDisplay = std::exchange(rhs.mEglDisplay, EGL_NO_DISPLAY);
        mEglContext = std::exchange(rhs.mEglContext, EGL_NO_CONTEXT);
        mEglSurface = std::exchange(rhs.mEglSurface, EGL_NO_SURFACE);
    }
    return *this;
}

EglContext::~EglContext() {
    clear();
}

void EglContext::clear() {
    if (mEglSurface != EGL_NO_SURFACE) {
        eglDestroySurface(mEglDisplay, mEglSurface);
        mEglSurface = EGL_NO_SURFACE;
    }
    if (mEglContext != EGL_NO_CONTEXT) {
        eglDestroyContext(mEglDisplay, mEglContext);
        mEglContext = EGL_NO_CONTEXT;
    }
    if (mEglDisplay != EGL_NO_DISPLAY) {
        eglTerminate(mEglDisplay);
        mEglDisplay = EGL_NO_DISPLAY;
    }
}

EglCurrentContext EglContext::init() {
    if (mEglContext != EGL_NO_CONTEXT) {
        LOG_ALWAYS_FATAL_IF(!eglMakeCurrent(mEglDisplay, mEglSurface,
                                            mEglSurface, mEglContext));
        return EglCurrentContext(mEglDisplay);
    }

    const EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
    }

    EGLint major, minor;
    if (!eglInitialize(display, &major, &minor)) {
        return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
    }
    ALOGD("%s:%d: Initialized EGL, version %d.%d", __func__, __LINE__,
          static_cast<int>(major), static_cast<int>(minor));

    static const EGLint configAttrs[] = {
        EGL_RENDERABLE_TYPE,    EGL_OPENGL_ES2_BIT,
        EGL_CONFIG_CAVEAT,      EGL_NONE,
        EGL_RED_SIZE,           8,
        EGL_GREEN_SIZE,         8,
        EGL_BLUE_SIZE,          8,
        EGL_ALPHA_SIZE,         8,
        EGL_NONE
    };

    EGLint numConfigs = 1;
    EGLConfig config = EGL_NO_CONFIG_KHR;
    if (!eglChooseConfig(display, configAttrs, &config, 1, &numConfigs) ||
            (config == EGL_NO_CONFIG_KHR) || (numConfigs != 1)) {
        eglTerminate(display);
        return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
    }

    static const EGLint contextAttrs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };
    const EGLContext context = eglCreateContext(display, config,
                                                EGL_NO_CONTEXT, contextAttrs);
    if (context == EGL_NO_CONTEXT) {
        eglTerminate(display);
        return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
    }

    EGLSurface surface = EGL_NO_SURFACE;
    if (!eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context)) {
        // EGL_KHR_surfaceless_context is not supported
        const EGLint surfaceAttrs[] = {
            EGL_WIDTH,  1,
            EGL_HEIGHT, 1,
            EGL_NONE
        };
        surface = eglCreatePbufferSurface(display, config, surfaceAttrs);
        if (surface == EGL_NO_SURFACE) {
            eglDestroyContext(display, context);
            eglTerminate(display);
            return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
        }

        if (!eglMakeCurrent(display, surface, surface, context)) {
            eglDestroySurface(display, surface);
            eglDestroyContext(display, context);
            eglTerminate(display);
            return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
        }
    }

    mEglDisplay = display;
    mEglContext = context;
    mEglSurface = surface;

    return EglCurrentContext(display);
}

EglCurrentContext EglContext::getCurrentContext() {
    if (mEglContext == EGL_NO_CONTEXT) {
        return EglCurrentContext(EGL_NO_DISPLAY);
    } else if (eglMakeCurrent(mEglDisplay, mEglSurface, mEglSurface, mEglContext)) {
        return EglCurrentContext(mEglDisplay);
    } else {
        return EglCurrentContext(FAILURE(EGL_NO_DISPLAY));
    }
}

AutoTexture::AutoTexture(const GLenum target) {
    glGenTextures(1, &mTex);
    if (mTex) {
        glBindTexture(target, mTex);
    } else {
        RETURN_CTOR_FAILED("glGenTextures");
    }
}

AutoTexture::AutoTexture(const GLenum target,
                         const GLint internalformat,
                         const GLsizei width,
                         const GLsizei height,
                         const GLenum format,
                         const GLenum type,
                         const void* data) {
    glGenTextures(1, &mTex);
    if (mTex) {
        glBindTexture(target, mTex);
        glTexImage2D(target, 0, internalformat, width, height, 0, format, type, data);
    } else {
        RETURN_CTOR_FAILED("glGenTextures");
    }
}

AutoTexture::AutoTexture(AutoTexture&& rhs)
        : mTex(std::exchange(rhs.mTex, 0)) {}

AutoTexture& AutoTexture::operator=(AutoTexture&& rhs) {
    if (this != &rhs) {
        mTex = std::exchange(rhs.mTex, 0);
    }
    return *this;
}

AutoTexture::~AutoTexture() {
    clear();
}

void AutoTexture::clear() {
    if (mTex) {
        glDeleteTextures(1, &mTex);
        mTex = 0;
    }
}

AutoFrameBuffer::AutoFrameBuffer() {
    glGenFramebuffers(1, &mFBO);
    if (mFBO) {
        glBindFramebuffer(GL_FRAMEBUFFER, mFBO);
    } else {
        RETURN_CTOR_FAILED("glGenFramebuffers");
    }
}

AutoFrameBuffer::~AutoFrameBuffer() {
    if (mFBO) {
        glDeleteFramebuffers(1, &mFBO);
    }
}

AutoShader::AutoShader(AutoShader&& rhs)
        : mShader(std::exchange(rhs.mShader, 0)) {}

AutoShader& AutoShader::operator=(AutoShader&& rhs) {
    if (this != &rhs) {
        mShader = std::exchange(rhs.mShader, 0);
    }
    return *this;
}

AutoShader::~AutoShader() {
    if (mShader) {
        glDeleteShader(mShader);
    }
}

GLuint AutoShader::compile(const GLenum type, const char* text) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        return FAILURE(0);
    }

    glShaderSource(shader, 1, &text, nullptr);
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
            ALOGE("%s:%d: error compiling shader '%s' (type=%d): '%s'",
                  __func__, __LINE__, text, type, msg.data());
        }
        glDeleteShader(shader);
        return FAILURE(0);
    }

    if (mShader) {
        glDeleteShader(mShader);
    }

    mShader = shader;
    return shader;
}

AutoProgram::AutoProgram(AutoProgram&& rhs)
        : mProgram(std::exchange(rhs.mProgram, 0)) {}

AutoProgram& AutoProgram::operator=(AutoProgram&& rhs) {
    if (this != &rhs) {
        mProgram = std::exchange(rhs.mProgram, 0);
    }
    return *this;
}

AutoProgram::~AutoProgram() {
    clear();
}

void AutoProgram::clear() {
    if (mProgram) {
        glDeleteProgram(mProgram);
        mProgram = 0;
    }
}

bool AutoProgram::link(const GLuint vertexShader,
                         const GLuint fragmentShader) {
    const GLuint program = glCreateProgram();
    if (!program) {
        return FAILURE(false);
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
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
            ALOGE("%s:%d: error linking shaders: '%s'",
                  __func__, __LINE__, msg.data());
        }

        glDeleteProgram(program);
        return FAILURE(false);
    }

    if (mProgram) {
        glDeleteProgram(mProgram);
    }

    mProgram = program;
    return true;
}

GLint AutoProgram::getAttribLocation(const char* name) const {
    if (mProgram > 0) {
        const GLint result = glGetAttribLocation(mProgram, name);
        return (result >= 0) ? result : FAILURE(-1);
    } else {
        return FAILURE(-1);
    }
}

GLint AutoProgram::getUniformLocation(const char* name) const {
    if (mProgram > 0) {
        const GLint result = glGetUniformLocation(mProgram, name);
        return (result >= 0) ? result : FAILURE(-1);
    } else {
        return FAILURE(-1);
    }
}

}  // namespace abc3d
}  // namespace implementation
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
