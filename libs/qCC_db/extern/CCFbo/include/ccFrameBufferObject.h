#pragma once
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

// ========== 第一步：优先包含 Qt 核心头文件（解决 qmetatype.h 报错）==========
#include <QtCore/qmetatype.h>    // 强制优先包含，避免 Bool 类型冲突
#include <QObject>
#include <QSize>
#include <QDebug>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLFramebufferObject>
#include <QOpenGLExtensions>     // Qt5.9.5 统一的扩展头（替代单独的 ARB 扩展头）

// ========== 第二步：AArch64 GLES 2.0 头文件（Qt 之后包含）==========
#ifdef __aarch64__
#define GL_GLEXT_PROTOTYPES
// 先包含 EGL/GLES2 基础头（避免 Bool 类型冲突）
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
// 屏蔽 GLES3 头文件
#define GL31_H
#define GL3_H
// 手动定义 Qt 未覆盖的 FBO 扩展函数（替代 QOpenGLExtension_ARB_framebuffer_object）
typedef void (GL_APIENTRYP PFNGLGENFRAMEBUFFERSEXTPROC) (GLsizei n, GLuint *framebuffers);
typedef void (GL_APIENTRYP PFNGLBINDFRAMEBUFFEREXTPROC) (GLenum target, GLuint framebuffer);
typedef void (GL_APIENTRYP PFNGLDELETEFRAMEBUFFERSEXTPROC) (GLsizei n, const GLuint *framebuffers);
typedef GLenum (GL_APIENTRYP PFNGLCHECKFRAMEBUFFERSTATUSEXTPROC) (GLenum target);
typedef void (GL_APIENTRYP PFNGLFRAMEBUFFERTEXTURE2DEXTPROC) (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
#endif

#include "CCFbo.h"

// ========== 第三步：跨平台 GL 函数接口适配 ==========
#if defined(__aarch64__)
// AArch64 平台：GLES 2.0 接口
typedef QOpenGLFunctions_ES2 GLFuncType;
GLFuncType m_glFunc;
// 手动声明 FBO 扩展函数指针（替代 Qt 无效的扩展头）
PFNGLGENFRAMEBUFFERSEXTPROC glGenFramebuffersEXT = nullptr;
PFNGLBINDFRAMEBUFFEREXTPROC glBindFramebufferEXT = nullptr;
PFNGLDELETEFRAMEBUFFERSEXTPROC glDeleteFramebuffersEXT = nullptr;
PFNGLCHECKFRAMEBUFFERSTATUSEXTPROC glCheckFramebufferStatusEXT = nullptr;
PFNGLFRAMEBUFFERTEXTURE2DEXTPROC glFramebufferTexture2DEXT = nullptr;
#else
// 桌面平台：保留原 2.1 接口
#include <QOpenGLFunctions_2_1>
typedef QOpenGLFunctions_2_1 GLFuncType;
GLFuncType m_glFunc;
#endif

//! F.B.O. encapsulation
/** Compared to the QOpenGLFramebufferObject class, this one offers the possibility to:
	- get the attached depth texture ID
	- attach a custom COLOR texture
**/
class CCFBO_LIB_API ccFrameBufferObject : public QObject
{
    Q_OBJECT

public:
    ccFrameBufferObject();
    ~ccFrameBufferObject();

    bool init(unsigned w, unsigned h);
    void reset();
    bool start();
    void stop();

    inline bool isValid() const { return m_fboId; }

    bool initColor(	GLint internalformat = GL_RGBA,
                    GLenum format = GL_RGBA,
                    GLenum type = GL_UNSIGNED_BYTE,
                    GLint minMagFilter = GL_NEAREST,
                    GLenum target = GL_TEXTURE_2D);

    bool attachColor(	GLuint texID,
                        bool ownTexture = false,
                        GLenum target = GL_TEXTURE_2D);

    bool initDepth(	GLint wrapParam = GL_CLAMP_TO_EDGE, // GLES2 仅支持 CLAMP_TO_EDGE
                    GLenum internalFormat = GL_DEPTH_COMPONENT24, // GLES2 支持的格式
                    GLint minMagFilter = GL_NEAREST,
                    GLenum target = GL_TEXTURE_2D);

    bool attachDepth(	GLuint texID,
                        bool ownTexture = false,
                        GLenum target = GL_TEXTURE_2D);

    inline GLuint getID() const { return m_fboId;  }
    inline GLuint getColorTexture() const { return m_colorTexture; }
    inline GLuint getDepthTexture() const { return m_depthTexture; }

    //! Returns width
    inline unsigned width() const { return m_width; }
    //! Returns height
    inline unsigned height() const { return m_height; }

protected: //methods

    //! Deletes/releases the color texture
    void deleteColorTexture();

    //! Deletes/releases the depth texture
    void deleteDepthTexture();

    //! 初始化 FBO 扩展函数（AArch64 专用）
    bool initFboExtensions();

protected: //members

    //! FBO validity
    bool m_isValid;

    //! Width
    unsigned m_width;
    //! Height
    unsigned m_height;

    //! Depth texture GL ID
    GLuint m_depthTexture;

    //! Whether the depth texture is owned by this FBO or not
    bool m_ownDepthTexture;

    //! Color texture GL ID
    GLuint m_colorTexture;

    //! Whether the color texture is owned by this FBO or not
    bool m_ownColorTexture;

    //! ID
    GLuint m_fboId;

    // 跨平台 GL 函数对象
    #if defined(__aarch64__)
    QOpenGLFunctions_ES2 m_glFunc;
    #else
    QOpenGLFunctions_2_1 m_glFunc;
    #endif
};