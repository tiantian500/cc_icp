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

// ========== AArch64 GLES 2.0 基础类型定义（必须放在最前面）==========
#ifdef __aarch64__
#define GL_GLEXT_PROTOTYPES
#include <GLES2/gl2.h>          // 核心：定义 GLenum/GLuint/GLsizei 等基础类型
#include <GLES2/gl2ext.h>       // GLES2 扩展
#include <EGL/egl.h>            // EGL 上下文（AArch64 必需）
// 屏蔽 GLES3 头文件，避免冲突
#define GL31_H
#define GL3_H
#endif

#include "CCFbo.h"

// Qt
#include <QOpenGLExtensions>
#include <QOpenGLContext>
#include <QOpenGLFunctions>

// 跨平台 GL 函数接口适配
#if defined(__aarch64__)
// AArch64 平台：GLES 2.0 接口
#include <QOpenGLFunctions_ES2>
#include <QOpenGLExtension_ARB_framebuffer_object>
#else
// 桌面平台：保留原 2.1 接口
#include <QOpenGLFunctions_2_1>
#endif

//! F.B.O. encapsulation
/** Compared to the QOpenGLFramebufferObject class, this one offers the possibility to:
	- get the attached depth texture ID
	- attach a custom COLOR texture
**/
class CCFBO_LIB_API ccFrameBufferObject
{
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

	bool initDepth(	GLint wrapParam = GL_CLAMP_TO_BORDER,
					GLenum internalFormat = GL_DEPTH_COMPONENT24, // 替换为 GLES2 支持的格式
					GLint minMagFilter = GL_NEAREST,
					GLenum textureTarget = GL_TEXTURE_2D);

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

	// FBO 扩展函数
	QOpenGLExtension_ARB_framebuffer_object	m_glExtFunc;
};