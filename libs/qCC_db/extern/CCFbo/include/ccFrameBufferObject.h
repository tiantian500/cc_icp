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

#include "CCFbo.h"

// Qt
#include <QOpenGLExtensions>
#include <QOpenGLContext>
#include <QOpenGLFunctions>

// 跨平台 GL 函数接口适配（核心修复 AArch64 兼容性）
#if defined(Q_OS_LINUX) && (defined(__arm__) || defined(__aarch64__))
// AArch64/ARM 平台：使用 GLES 2.0 接口 + FBO 扩展
#include <QOpenGLFunctions_ES2>
#include <QOpenGLExtension_ARB_framebuffer_object>
#else
// 桌面平台（x86）：保留原 2.1 接口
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
					GLenum internalFormat = GL_DEPTH_COMPONENT32F,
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

	//! 初始化 GL 函数接口（跨平台适配）
	bool initGLFunctions();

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

	// 跨平台 GL 函数对象（核心修改）
	#if defined(Q_OS_LINUX) && (defined(__arm__) || defined(__aarch64__))
	// AArch64/ARM 平台：GLES 2.0 函数对象
	QOpenGLFunctions_ES2 m_glFunc;
	#else
	// 桌面平台：保留原 2.1 函数对象
	QOpenGLFunctions_2_1 m_glFunc;
	#endif

	// FBO 扩展函数（跨平台兼容）
	QOpenGLExtension_ARB_framebuffer_object	m_glExtFunc;
};