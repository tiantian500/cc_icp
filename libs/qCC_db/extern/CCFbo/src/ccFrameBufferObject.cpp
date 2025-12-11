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

// Qt
#include <QOpenGLContext>
#include <QDebug>

// system
#include <assert.h>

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
	// 提前初始化 GL 上下文（AArch64 关键）
	QOpenGLContext* ctx = QOpenGLContext::currentContext();
	if (!ctx) {
		qWarning() << "ccFrameBufferObject: 无活跃的 OpenGL 上下文！";
		m_isValid = false;
		return;
	}

	// 预初始化 GL 函数（避免 init 时重复初始化）
	#if defined(Q_OS_LINUX) && (defined(__arm__) || defined(__aarch64__))
	m_isValid = m_glFunc.initializeOpenGLFunctions() && m_glExtFunc.initializeOpenGLFunctions();
	#else
	m_isValid = m_glFunc.initializeOpenGLFunctions() && m_glExtFunc.initializeOpenGLFunctions();
	#endif

	if (!m_isValid) {
		qCritical() << "ccFrameBufferObject: GL 函数初始化失败！";
	}
}

ccFrameBufferObject::~ccFrameBufferObject()
{
	reset();
}

void ccFrameBufferObject::reset()
{
	if (!m_isValid)
	{
		return;
	}
	
	deleteDepthTexture();
	deleteColorTexture();

	if (m_fboId != 0)
	{
		// AArch64 兼容：使用扩展函数删除 FBO
		if (m_glExtFunc.hasOpenGLFeature(QOpenGLExtension_ARB_framebuffer_object::glDeleteFramebuffersARB)) {
			m_glExtFunc.glDeleteFramebuffersARB(1, &m_fboId);
		}
		m_fboId = 0;
	}

	m_width = m_height = 0;
	m_isValid = false; // 重置有效性，init 时重新初始化
}

bool ccFrameBufferObject::init(unsigned w, unsigned h)
{
	// 重新初始化 GL 函数（支持重复 init）
	if (!m_isValid)
	{
		QOpenGLContext* ctx = QOpenGLContext::currentContext();
		if (!ctx) {
			qCritical() << "init: 无活跃的 OpenGL 上下文！";
			return false;
		}

		#if defined(Q_OS_LINUX) && (defined(__arm__) || defined(__aarch64__))
		m_isValid = m_glFunc.initializeOpenGLFunctions() && m_glExtFunc.initializeOpenGLFunctions();
		#else
		m_isValid = m_glFunc.initializeOpenGLFunctions() && m_glExtFunc.initializeOpenGLFunctions();
		#endif

		if (!m_isValid)
		{
			qCritical() << "init: GL 函数初始化失败！";
			return false;
		}
	}
	else
	{
		// 支持重新初始化
		reset();
	}

	m_width = w;
	m_height = h;

	// 创建 FBO（AArch64 兼容：使用 ARB 扩展接口）
	m_glExtFunc.glGenFramebuffersARB(1, &m_fboId);

	// 验证 FBO 创建成功
	if (m_fboId == 0) {
		qCritical() << "init: FBO 创建失败 (w=" << w << ", h=" << h << ")";
		m_isValid = false;
		return false;
	}

	m_isValid = true;

	return m_fboId != 0;
}

bool ccFrameBufferObject::start()
{
	if (m_isValid && m_fboId != 0)
	{
		// AArch64 兼容：使用 ARB 扩展绑定 FBO
		m_glExtFunc.glBindFramebufferARB(GL_FRAMEBUFFER_ARB, m_fboId);
		return true;
	}
	else
	{
		return false;
	}
}

void ccFrameBufferObject::stop()
{
	if (m_isValid && m_fboId != 0)
	{
		// 解绑 FBO，恢复默认帧缓冲
		m_glExtFunc.glBindFramebufferARB(GL_FRAMEBUFFER_ARB, 0);
	}
}

void ccFrameBufferObject::deleteColorTexture()
{
	if (m_isValid && m_ownColorTexture && m_colorTexture != 0)
	{
		// AArch64 兼容：先检查纹理有效性
		if (m_glFunc.glIsTexture(m_colorTexture)) {
			m_glFunc.glDeleteTextures(1, &m_colorTexture);
		}
	}
	m_colorTexture = 0;
	m_ownColorTexture = false;
}

void ccFrameBufferObject::deleteDepthTexture()
{
	if (m_isValid && m_ownDepthTexture && m_depthTexture != 0)
	{
		// AArch64 兼容：先检查纹理有效性
		if (m_glFunc.glIsTexture(m_depthTexture)) {
			m_glFunc.glDeleteTextures(1, &m_depthTexture);
		}
	}
	m_depthTexture = 0;
	m_ownDepthTexture = false;
}

bool ccFrameBufferObject::initColor(GLint internalformat/*=GL_RGBA*/,
									GLenum format/*=GL_RGBA*/,
									GLenum type/*=GL_UNSIGNED_BYTE*/,
									GLint minMagFilter/*=GL_NEAREST*/,
									GLenum target/*=GL_TEXTURE_2D*/)
{
	if (!m_isValid || m_fboId == 0)
	{
		assert(false);
		return false;
	}

	// 创建颜色纹理（AArch64 GLES 2.0 兼容）
	m_glFunc.glPushAttrib(GL_ENABLE_BIT);
	m_glFunc.glEnable(GL_TEXTURE_2D);

	GLuint texID = 0;
	m_glFunc.glGenTextures(1, &texID);
	m_glFunc.glBindTexture(target, texID);
	
	// GLES 2.0 兼容：纹理参数设置
	m_glFunc.glTexParameteri(target, GL_TEXTURE_MAG_FILTER, minMagFilter);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minMagFilter);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	
	// AArch64 兼容：避免传递 nullptr（部分 GLES 驱动不支持）
	m_glFunc.glTexImage2D(target, 0, internalformat, m_width, m_height, 0, format, type, (void*)0);
	m_glFunc.glBindTexture(target, 0);

	m_glFunc.glPopAttrib();

	if (attachColor(texID, true, target))
	{
		return true;
	}
	else
	{
		m_glFunc.glDeleteTextures(1, &texID);
		return false;
	}
}

bool ccFrameBufferObject::attachColor(	GLuint texID,
										bool ownTexture/*=false*/,
										GLenum target/*=GL_TEXTURE_2D*/)
{
	if (!m_isValid || m_fboId == 0)
	{
		assert(false);
		return false;
	}

	if (texID != 0 && !m_glFunc.glIsTexture(texID))
	{
		qWarning() << "attachColor: 无效的纹理 ID (" << texID << ")";
		assert(false);
		return false;
	}

	if (!start())
	{
		return false;
	}

	// AArch64 兼容：使用 ARB 扩展附加颜色纹理
	m_glExtFunc.glFramebufferTexture2DARB(
		GL_FRAMEBUFFER_ARB, 
		GL_COLOR_ATTACHMENT0_ARB, 
		target, 
		texID, 
		0
	);
	
	// 检查 FBO 状态
	GLenum status = m_glExtFunc.glCheckFramebufferStatusARB(GL_FRAMEBUFFER_ARB);

	stop();

	bool success = true;
	switch (status)
	{
	case GL_FRAMEBUFFER_COMPLETE_ARB:
		// 删除旧纹理，保存新纹理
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

bool ccFrameBufferObject::initDepth(GLint wrapParam/*=GL_CLAMP_TO_EDGE*/, // GLES2 无 CLAMP_TO_BORDER
	GLenum internalFormat/*=GL_DEPTH_COMPONENT24*/,
	GLint minMagFilter/*=GL_NEAREST*/,
	GLenum target/*=GL_TEXTURE_2D*/)
{
	if (!m_isValid || m_fboId == 0)
	{
		assert(false);
		return false;
	}

	if (!start())
	{
		return false;
	}

	// 创建深度纹理（AArch64 GLES 2.0 兼容）
	m_glFunc.glPushAttrib(GL_ENABLE_BIT);
	m_glFunc.glEnable(GL_TEXTURE_2D);

	GLuint texID = 0;
	m_glFunc.glGenTextures(1, &texID);
	m_glFunc.glBindTexture(target, texID);
	
	// GLES 2.0 兼容：调整深度纹理参数
	m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_S, wrapParam);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_WRAP_T, wrapParam);
	
	// AArch64 兼容：GLES 2.0 不支持 GL_DEPTH_TEXTURE_MODE，跳过该参数
	#if !defined(Q_OS_LINUX) || (!defined(__arm__) && !defined(__aarch64__))
	m_glFunc.glTexParameteri(target, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_COMPARE_MODE, GL_NONE);
	#endif
	
	m_glFunc.glTexParameteri(target, GL_TEXTURE_MIN_FILTER, minMagFilter);
	m_glFunc.glTexParameteri(target, GL_TEXTURE_MAG_FILTER, minMagFilter);
	
	// AArch64 兼容：调整深度纹理格式（GLES 2.0 仅支持 GL_DEPTH_COMPONENT16/24）
	GLenum glesInternalFormat = internalFormat;
	#if defined(Q_OS_LINUX) && (defined(__arm__) || defined(__aarch64__))
	if (internalFormat == GL_DEPTH_COMPONENT32F) {
		glesInternalFormat = GL_DEPTH_COMPONENT24; // GLES 2.0 兼容格式
	}
	#endif
	
	// AArch64 兼容：避免传递 nullptr
	m_glFunc.glTexImage2D(
		target, 
		0, 
		glesInternalFormat, 
		m_width, 
		m_height, 
		0, 
		GL_DEPTH_COMPONENT, 
		GL_UNSIGNED_INT, 
		(void*)0
	);
	
	m_glFunc.glBindTexture(target, 0);
	m_glFunc.glPopAttrib();

	if (attachDepth(texID, true, target))
	{
		return true;
	}
	else
	{
		m_glFunc.glDeleteTextures(1, &texID);
		return false;
	}
}

bool ccFrameBufferObject::attachDepth(	GLuint texID,
										bool ownTexture/*=false*/,
										GLenum target/*=GL_TEXTURE_2D*/)
{
	if (!m_isValid || m_fboId == 0)
	{
		assert(false);
		return false;
	}

	if (texID != 0 && !m_glFunc.glIsTexture(texID))
	{
		qWarning() << "attachDepth: 无效的纹理 ID (" << texID << ")";
		assert(false);
		return false;
	}

	if (!start())
	{
		return false;
	}

	// AArch64 兼容：使用 ARB 扩展附加深度纹理
	m_glExtFunc.glFramebufferTexture2DARB(
		GL_FRAMEBUFFER_ARB, 
		GL_DEPTH_ATTACHMENT_ARB, 
		target, 
		texID, 
		0
	);
	
	// 检查 FBO 状态
	GLenum status = m_glExtFunc.glCheckFramebufferStatusARB(GL_FRAMEBUFFER_ARB);

	stop();

	bool success = true;
	switch (status)
	{
	case GL_FRAMEBUFFER_COMPLETE_ARB:
		// 删除旧纹理，保存新纹理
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