//##########################################################################
//#                                                                        #
//#                               CCFBO                                    #
//#                                                                        #
//#  This program is free software; you can redistribute it and/or modify  #
//#  it under the terms of the GNU Library General Public License as       #
//#  published by the Free Software Foundation; version 2 or later of the License.  #
//#                                                                        #
//#  This program is distributed in the hope that it will be useful,       #
//#  but WITHOUT ANY WARRANTY; without even the implied warranty of        #
//#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the          #
//#  GNU General Public License for more details.                          #
//#                                                                        #
//#          COPYRIGHT: EDF R&D / TELECOM ParisTech (ENST-TSI)             #
//#                                                                        #
//##########################################################################

#include "ccFrameBufferObject.h"

// system
#include <assert.h>
#include <dlfcn.h> // AArch64 加载动态库函数

ccFrameBufferObject::ccFrameBufferObject()
    : m_isValid(false)
    , m_width(0)
    , m_height(0)
    , m_depthTexture(0)
    , m_ownDepthTexture(false)
    , m_colorTexture(0)
    , m_ownColorTexture(false)
    , m_fboId(0)
{
    // 第一步：初始化 Qt GL 函数
    QOpenGLContext* ctx = QOpenGLContext::currentContext();
    if (!ctx) {
        qCritical() << "无活跃的 OpenGL 上下文！";
        return;
    }

    #if defined(__aarch64__)
    m_isValid = m_glFunc.initializeOpenGLFunctions();
    // 第二步：初始化 FBO 扩展函数（AArch64 专用）
    if (m_isValid) {
        m_isValid = initFboExtensions();
    }
    #else
    m_isValid = m_glFunc.initializeOpenGLFunctions();
    #endif

    if (!m_isValid) {
        qCritical() << "GL 函数初始化失败！";
    }
}

ccFrameBufferObject::~ccFrameBufferObject()
{
    reset();
}

// AArch64 手动加载 FBO 扩展函数
bool ccFrameBufferObject::initFboExtensions()
{
    // 加载 GLES2 动态库
    void* glesHandle = dlopen("libGLESv2.so", RTLD_LAZY);
    if (!glesHandle) {
        qCritical() << "加载 libGLESv2.so 失败：" << dlerror();
        return false;
    }

    // 获取 FBO 扩展函数指针
    glGenFramebuffersEXT = (PFNGLGENFRAMEBUFFERSEXTPROC)dlsym(glesHandle, "glGenFramebuffersEXT");
    glBindFramebufferEXT = (PFNGLBINDFRAMEBUFFEREXTPROC)dlsym(glesHandle, "glBindFramebufferEXT");
    glDeleteFramebuffersEXT = (PFNGLDELETEFRAMEBUFFERSEXTPROC)dlsym(glesHandle, "glDeleteFramebuffersEXT");
    glCheckFramebufferStatusEXT = (PFNGLCHECKFRAMEBUFFERSTATUSEXTPROC)dlsym(glesHandle, "glCheckFramebufferStatusEXT");
    glFramebufferTexture2DEXT = (PFNGLFRAMEBUFFERTEXTURE2DEXTPROC)dlsym(glesHandle, "glFramebufferTexture2DEXT");

    // 检查函数是否加载成功
    bool success = true;
    if (!glGenFramebuffersEXT) { success = false; qCritical() << "glGenFramebuffersEXT 加载失败"; }
    if (!glBindFramebufferEXT) { success = false; qCritical() << "glBindFramebufferEXT 加载失败"; }
    if (!glDeleteFramebuffersEXT) { success = false; qCritical() << "glDeleteFramebuffersEXT 加载失败"; }
    if (!glCheckFramebufferStatusEXT) { success = false; qCritical() << "glCheckFramebufferStatusEXT 加载失败"; }
    if (!glFramebufferTexture2DEXT) { success = false; qCritical() << "glFramebufferTexture2DEXT 加载失败"; }

    dlclose(glesHandle);
    return success;
}

void ccFrameBufferObject::reset()
{
    if (!m_isValid) {
        return;
    }

    deleteDepthTexture();
    deleteColorTexture();

    if (m_fboId != 0) {
        #if defined(__aarch64__)
        if (glDeleteFramebuffersEXT) {
            glDeleteFramebuffersEXT(1, &m_fboId);
        }
        #else
        m_glFunc.glDeleteFramebuffers(1, &m_fboId);
        #endif
        m_fboId = 0;
    }

    m_width = m_height = 0;
    m_isValid = false;
}

bool ccFrameBufferObject::init(unsigned w, unsigned h)
{
    if (!m_isValid) {
        // 重新初始化 GL 函数
        QOpenGLContext* ctx = QOpenGLContext::currentContext();
        if (!ctx) {
            qCritical() << "init: 无活跃的 OpenGL 上下文！";
            return false;
        }

        #if defined(__aarch64__)
        m_isValid = m_glFunc.initializeOpenGLFunctions() && initFboExtensions();
        #else
        m_isValid = m_glFunc.initializeOpenGLFunctions();
        #endif

        if (!m_isValid) {
            qCritical() << "init: GL 函数初始化失败！";
            return false;
        }
    } else {
        reset();
    }

    m_width = w;
    m_height = h;

    // 创建 FBO
    #if defined(__aarch64__)
    if (!glGenFramebuffersEXT) {
        qCritical() << "glGenFramebuffersEXT 未加载！";
        return false;
    }
    glGenFramebuffersEXT(1, &m_fboId);
    #else
    m_glFunc.glGenFramebuffers(1, &m_fboId);
    #endif

    m_isValid = (m_fboId != 0);
    return m_isValid;
}

bool ccFrameBufferObject::start()
{
    if (m_isValid && m_fboId != 0) {
        #if defined(__aarch64__)
        if (glBindFramebufferEXT) {
            glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_fboId);
            return true;
        }
        #else
        m_glFunc.glBindFramebuffer(GL_FRAMEBUFFER, m_fboId);
        return true;
        #endif
    }
    return false;
}

void ccFrameBufferObject::stop()
{
    if (m_isValid && m_fboId != 0) {
        #if defined(__aarch64__)
        if (glBindFramebufferEXT) {
            glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
        }
        #else
        m_glFunc.glBindFramebuffer(GL_FRAMEBUFFER, 0);
        #endif
    }
}

void ccFrameBufferObject::deleteColorTexture()
{
    if (m_isValid && m_ownColorTexture && m_colorTexture != 0) {
        if (m_glFunc.glIsTexture(m_colorTexture)) {
            m_glFunc.glDeleteTextures(1, &m_colorTexture);
        }
    }
    m_colorTexture = 0;
    m_ownColorTexture = false;
}

void ccFrameBufferObject::deleteDepthTexture()
{
    if (m_isValid && m_ownDepthTexture && m_depthTexture != 0) {
        if (m_glFunc.glIsTexture(m_depthTexture)) {
            m_glFunc.glDeleteTextures(1, &m_depthTexture);
        }
    }
    m_depthTexture = 0;
    m_ownDepthTexture = false;
}

bool ccFrameBufferObject::initColor(GLint internalformat,
                                    GLenum format,
                                    GLenum type,
                                    GLint minMagFilter,
                                    GLenum target)
{
    if (!m_isValid || m_fboId == 0) {
        assert(false);
        return false;
    }

    m_glFunc.glPushAttrib(GL_ENABLE_BIT);
    m_glFunc.glEnable(GL_TEXTURE_2D);

    GLuint texID = 0;
    m_glFunc.glGenTextures(1, &texID);
    m_glFunc.glBindTexture(target, texID);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_MAG_FILTER, minMagFilter);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minMagFilter);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_glFunc.glTexImage2D(target, 0, internalformat, m_width, m_height, 0, format, type, (void*)0);
    m_glFunc.glBindTexture(target, 0);

    m_glFunc.glPopAttrib();

    if (attachColor(texID, true, target)) {
        return true;
    } else {
        m_glFunc.glDeleteTextures(1, &texID);
        return false;
    }
}

bool ccFrameBufferObject::attachColor(GLuint texID,
                                      bool ownTexture,
                                      GLenum target)
{
    if (!m_isValid || m_fboId == 0) {
        assert(false);
        return false;
    }

    if (texID != 0 && !m_glFunc.glIsTexture(texID)) {
        qWarning() << "attachColor: 无效的纹理 ID (" << texID << ")";
        assert(false);
        return false;
    }

    if (!start()) {
        return false;
    }

    // 附加颜色纹理
    #if defined(__aarch64__)
    if (glFramebufferTexture2DEXT) {
        glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, target, texID, 0);
    } else {
        qCritical() << "glFramebufferTexture2DEXT 未加载！";
        stop();
        return false;
    }
    #else
    m_glFunc.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, target, texID, 0);
    #endif

    // 检查 FBO 状态
    GLenum status = 0;
    #if defined(__aarch64__)
    if (glCheckFramebufferStatusEXT) {
        status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
    }
    #else
    status = m_glFunc.glCheckFramebufferStatus(GL_FRAMEBUFFER);
    #endif

    stop();

    bool success = true;
    switch (status) {
        case GL_FRAMEBUFFER_COMPLETE_EXT:
        case GL_FRAMEBUFFER_COMPLETE:
            deleteColorTexture();
            m_colorTexture = texID;
            m_ownColorTexture = ownTexture;
            break;
        default:
            qDebug("[%s line %d] OpenGL Error: FBO 状态码 = %d", __FILE__, __LINE__, status);
            success = false;
            break;
    }

    return success;
}

bool ccFrameBufferObject::initDepth(GLint wrapParam,
                                    GLenum internalFormat,
                                    GLint minMagFilter,
                                    GLenum target)
{
    if (!m_isValid || m_fboId == 0) {
        assert(false);
        return false;
    }

    if (!start()) {
        return false;
    }

    m_glFunc.glPushAttrib(GL_ENABLE_BIT);
    m_glFunc.glEnable(GL_TEXTURE_2D);

    GLuint texID = 0;
    m_glFunc.glGenTextures(1, &texID);
    m_glFunc.glBindTexture(target, texID);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_S, wrapParam);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_T, wrapParam);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minMagFilter);
    m_glFunc.glTexParameteri(target, GL_TEXTURE_MAG_FILTER, minMagFilter);
    m_glFunc.glTexImage2D(target, 0, internalFormat, m_width, m_height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, (void*)0);
    m_glFunc.glBindTexture(target, 0);

    m_glFunc.glPopAttrib();

    if (attachDepth(texID, true, target)) {
        return true;
    } else {
        m_glFunc.glDeleteTextures(1, &texID);
        return false;
    }
}

bool ccFrameBufferObject::attachDepth(EGLuint texID,
                                      bool ownTexture,
                                      EGLenum target)
{
    if (!m_isValid || m_fboId == 0) {
        assert(false);
        return false;
    }

    if (texID != 0 && !m_glFunc.glIsTexture(texID)) {
        qWarning() << "attachDepth: 无效的纹理 ID (" << texID << ")";
        assert(false);
        return false;
    }

    if (!start()) {
        return false;
    }

    // 附加深度纹理
    #if defined(__aarch64__)
    if (glFramebufferTexture2DEXT) {
        glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, target, texID, 0);
    } else {
        qCritical() << "glFramebufferTexture2DEXT 未加载！";
        stop();
        return false;
    }
    #else
    m_glFunc.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, target, texID, 0);
    #endif

    // 检查 FBO 状态
    GLenum status = 0;
    #if defined(__aarch64__)
    if (glCheckFramebufferStatusEXT) {
        status = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
    }
    #else
    status = m_glFunc.glCheckFramebufferStatus(GL_FRAMEBUFFER);
    #endif

    stop();

    bool success = true;
    switch (status) {
        case GL_FRAMEBUFFER_COMPLETE_EXT:
        case GL_FRAMEBUFFER_COMPLETE:
            deleteDepthTexture();
            m_depthTexture = texID;
            m_ownDepthTexture = ownTexture;
            break;
        default:
            qDebug("[%s line %d] OpenGL Error: FBO 状态码 = %d", __FILE__, __LINE__, status);
            success = false;
            break;
    }

    return success;
}