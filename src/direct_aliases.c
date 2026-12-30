/* Typed compatibility aliases from Gladio; see tools/upstream_api.json. */
#include "direct_api.h"
#include "desktop_types.h"
void alias_glActiveTexture(GLenum texture) __asm__("glActiveTexture");
API(void,glActiveTextureARB,(GLenum texture)){alias_glActiveTexture(texture);}
GLboolean alias_glAreTexturesResident(GLsizei n, const GLuint* textures, GLboolean* residences) __asm__("glAreTexturesResident");
API(GLboolean,glAreTexturesResidentEXT,(GLsizei n, const GLuint* textures, GLboolean* residences)){return alias_glAreTexturesResident(n, textures, residences);}
void alias_glArrayElement(GLint i) __asm__("glArrayElement");
API(void,glArrayElementEXT,(GLint i)){alias_glArrayElement(i);}
void alias_glAttachShader(GLuint program, GLuint shader) __asm__("glAttachShader");
API(void,glAttachObjectARB,(GLhandleARB containerObj, GLhandleARB obj)){alias_glAttachShader(containerObj, obj);}
void alias_glBeginQuery(GLenum target, GLuint id) __asm__("glBeginQuery");
API(void,glBeginQueryARB,(GLenum target, GLuint id)){alias_glBeginQuery(target, id);}
void alias_glBeginQuery(GLenum target, GLuint id) __asm__("glBeginQuery");
API(void,glBeginQueryEXT,(GLenum target, GLuint id)){alias_glBeginQuery(target, id);}
void alias_glBeginTransformFeedback(GLenum primitiveMode) __asm__("glBeginTransformFeedback");
API(void,glBeginTransformFeedbackEXT,(GLenum primitiveMode)){alias_glBeginTransformFeedback(primitiveMode);}
void alias_glBindAttribLocation(GLuint program, GLuint index, const GLchar* name) __asm__("glBindAttribLocation");
API(void,glBindAttribLocationARB,(GLhandleARB programObj, GLuint index, const GLcharARB* name)){alias_glBindAttribLocation(programObj, index, name);}
void alias_glBindBuffer(GLenum target, GLuint buffer) __asm__("glBindBuffer");
API(void,glBindBufferARB,(GLenum target, GLuint buffer)){alias_glBindBuffer(target, buffer);}
void alias_glBindBufferBase(GLenum target, GLuint index, GLuint buffer) __asm__("glBindBufferBase");
API(void,glBindBufferBaseEXT,(GLenum target, GLuint index, GLuint buffer)){alias_glBindBufferBase(target, index, buffer);}
void alias_glBindBufferRange(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size) __asm__("glBindBufferRange");
API(void,glBindBufferRangeEXT,(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size)){alias_glBindBufferRange(target, index, buffer, offset, size);}
void alias_glBindFragDataLocation(GLuint program, GLuint color, const GLchar* name) __asm__("glBindFragDataLocation");
API(void,glBindFragDataLocationEXT,(GLuint program, GLuint color, const GLchar* name)){alias_glBindFragDataLocation(program, color, name);}
void alias_glBindFramebuffer(GLenum target, GLuint framebuffer) __asm__("glBindFramebuffer");
API(void,glBindFramebufferEXT,(GLenum target, GLuint framebuffer)){alias_glBindFramebuffer(target, framebuffer);}
void alias_glBindRenderbuffer(GLenum target, GLuint renderbuffer) __asm__("glBindRenderbuffer");
API(void,glBindRenderbufferEXT,(GLenum target, GLuint renderbuffer)){alias_glBindRenderbuffer(target, renderbuffer);}
void alias_glBindTexture(GLenum target, GLuint texture) __asm__("glBindTexture");
API(void,glBindTextureEXT,(GLenum target, GLuint texture)){alias_glBindTexture(target, texture);}
void alias_glBlendColor(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glBlendColor");
API(void,glBlendColorEXT,(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha)){alias_glBlendColor(red, green, blue, alpha);}
void alias_glBlendEquation(GLenum mode) __asm__("glBlendEquation");
API(void,glBlendEquationEXT,(GLenum mode)){alias_glBlendEquation(mode);}
void alias_glBlendEquationSeparate(GLenum modeRGB, GLenum modeAlpha) __asm__("glBlendEquationSeparate");
API(void,glBlendEquationSeparateEXT,(GLenum modeRGB, GLenum modeAlpha)){alias_glBlendEquationSeparate(modeRGB, modeAlpha);}
void alias_glBlendEquationSeparatei(GLuint buf, GLenum modeRGB, GLenum modeAlpha) __asm__("glBlendEquationSeparatei");
API(void,glBlendEquationSeparateiEXT,(GLuint buf, GLenum modeRGB, GLenum modeAlpha)){alias_glBlendEquationSeparatei(buf, modeRGB, modeAlpha);}
void alias_glBlendEquationi(GLuint buf, GLenum mode) __asm__("glBlendEquationi");
API(void,glBlendEquationiEXT,(GLuint buf, GLenum mode)){alias_glBlendEquationi(buf, mode);}
void alias_glBlendFuncSeparate(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha) __asm__("glBlendFuncSeparate");
API(void,glBlendFuncSeparateEXT,(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha)){alias_glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha);}
void alias_glBlendFuncSeparatei(GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha) __asm__("glBlendFuncSeparatei");
API(void,glBlendFuncSeparateiEXT,(GLuint buf, GLenum srcRGB, GLenum dstRGB, GLenum srcAlpha, GLenum dstAlpha)){alias_glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha);}
void alias_glBlendFunci(GLuint buf, GLenum src, GLenum dst) __asm__("glBlendFunci");
API(void,glBlendFunciEXT,(GLuint buf, GLenum src, GLenum dst)){alias_glBlendFunci(buf, src, dst);}
void alias_glBlitFramebuffer(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter) __asm__("glBlitFramebuffer");
API(void,glBlitFramebufferEXT,(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter)){alias_glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter);}
void alias_glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) __asm__("glBufferData");
API(void,glBufferDataARB,(GLenum target, GLsizeiptrARB size, const void* data, GLenum usage)){alias_glBufferData(target, size, data, usage);}
void alias_glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data) __asm__("glBufferSubData");
API(void,glBufferSubDataARB,(GLenum target, GLintptrARB offset, GLsizeiptrARB size, const void* data)){alias_glBufferSubData(target, offset, size, data);}
GLenum alias_glCheckFramebufferStatus(GLenum target) __asm__("glCheckFramebufferStatus");
API(GLenum,glCheckFramebufferStatusEXT,(GLenum target)){return alias_glCheckFramebufferStatus(target);}
void alias_glClientActiveTexture(GLenum texture) __asm__("glClientActiveTexture");
API(void,glClientActiveTextureARB,(GLenum texture)){alias_glClientActiveTexture(texture);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3b,(GLbyte red, GLbyte green, GLbyte blue)){alias_glColor4f((GLfloat)red / INT8_MAX, (GLfloat)green / INT8_MAX, (GLfloat)blue / INT8_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3bv,(const GLbyte* v)){alias_glColor4f((GLfloat)v[0] / INT8_MAX, (GLfloat)v[1] / INT8_MAX, (GLfloat)v[2] / INT8_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3d,(GLdouble red, GLdouble green, GLdouble blue)){alias_glColor4f((GLfloat)red, (GLfloat)green, (GLfloat)blue, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3dv,(const GLdouble* v)){alias_glColor4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3fv,(const GLfloat* v)){alias_glColor4f(v[0], v[1], v[2], 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3i,(GLint red, GLint green, GLint blue)){alias_glColor4f((GLfloat)red / INT32_MAX, (GLfloat)green / INT32_MAX, (GLfloat)blue / INT32_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3iv,(const GLint* v)){alias_glColor4f((GLfloat)v[0] / INT32_MAX, (GLfloat)v[1] / INT32_MAX, (GLfloat)v[2] / INT32_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3s,(GLshort red, GLshort green, GLshort blue)){alias_glColor4f((GLfloat)red / INT16_MAX, (GLfloat)green / INT16_MAX, (GLfloat)blue / INT16_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3sv,(const GLshort* v)){alias_glColor4f((GLfloat)v[0] / INT16_MAX, (GLfloat)v[1] / INT16_MAX, (GLfloat)v[2] / INT16_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3ub,(GLubyte red, GLubyte green, GLubyte blue)){alias_glColor4f((GLfloat)red / UINT8_MAX, (GLfloat)green / UINT8_MAX, (GLfloat)blue / UINT8_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3ubv,(const GLubyte* v)){alias_glColor4f((GLfloat)v[0] / UINT8_MAX, (GLfloat)v[1] / UINT8_MAX, (GLfloat)v[2] / UINT8_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3ui,(GLuint red, GLuint green, GLuint blue)){alias_glColor4f((GLfloat)red / UINT32_MAX, (GLfloat)green / UINT32_MAX, (GLfloat)blue / UINT32_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3uiv,(const GLuint* v)){alias_glColor4f((GLfloat)v[0] / UINT32_MAX, (GLfloat)v[1] / UINT32_MAX, (GLfloat)v[2] / UINT32_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3us,(GLushort red, GLushort green, GLushort blue)){alias_glColor4f((GLfloat)red / UINT16_MAX, (GLfloat)green / UINT16_MAX, (GLfloat)blue / UINT16_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor3usv,(const GLushort* v)){alias_glColor4f((GLfloat)v[0] / UINT16_MAX, (GLfloat)v[1] / UINT16_MAX, (GLfloat)v[2] / UINT16_MAX, 1.0f);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4b,(GLbyte red, GLbyte green, GLbyte blue, GLbyte alpha)){alias_glColor4f((GLfloat)red / INT8_MAX, (GLfloat)green / INT8_MAX, (GLfloat)blue / INT8_MAX, (GLfloat)alpha / INT8_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4bv,(const GLbyte* v)){alias_glColor4f((GLfloat)v[0] / INT8_MAX, (GLfloat)v[1] / INT8_MAX, (GLfloat)v[2] / INT8_MAX, (GLfloat)v[3] / INT8_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4d,(GLdouble red, GLdouble green, GLdouble blue, GLdouble alpha)){alias_glColor4f((GLfloat)red, (GLfloat)green, (GLfloat)blue, (GLfloat)alpha);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4dv,(const GLdouble* v)){alias_glColor4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4i,(GLint red, GLint green, GLint blue, GLint alpha)){alias_glColor4f((GLfloat)red / INT32_MAX, (GLfloat)green / INT32_MAX, (GLfloat)blue / INT32_MAX, (GLfloat)alpha / INT32_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4iv,(const GLint* v)){alias_glColor4f((GLfloat)v[0] / INT32_MAX, (GLfloat)v[1] / INT32_MAX, (GLfloat)v[2] / INT32_MAX, (GLfloat)v[3] / INT32_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4s,(GLshort red, GLshort green, GLshort blue, GLshort alpha)){alias_glColor4f((GLfloat)red / INT16_MAX, (GLfloat)green / INT16_MAX, (GLfloat)blue / INT16_MAX, (GLfloat)alpha / INT16_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4sv,(const GLshort* v)){alias_glColor4f((GLfloat)v[0] / INT16_MAX, (GLfloat)v[1] / INT16_MAX, (GLfloat)v[2] / INT16_MAX, (GLfloat)v[3] / INT16_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4ubv,(const GLubyte* v)){alias_glColor4f((GLfloat)v[0] / UINT8_MAX, (GLfloat)v[1] / UINT8_MAX, (GLfloat)v[2] / UINT8_MAX, (GLfloat)v[3] / UINT8_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4ui,(GLuint red, GLuint green, GLuint blue, GLuint alpha)){alias_glColor4f((GLfloat)red / UINT32_MAX, (GLfloat)green / UINT32_MAX, (GLfloat)blue / UINT32_MAX, (GLfloat)alpha / UINT32_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4uiv,(const GLuint* v)){alias_glColor4f((GLfloat)v[0] / UINT32_MAX, (GLfloat)v[1] / UINT32_MAX, (GLfloat)v[2] / UINT32_MAX, (GLfloat)v[3] / UINT32_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4us,(GLushort red, GLushort green, GLushort blue, GLushort alpha)){alias_glColor4f((GLfloat)red / UINT16_MAX, (GLfloat)green / UINT16_MAX, (GLfloat)blue / UINT16_MAX, (GLfloat)alpha / UINT16_MAX);}
void alias_glColor4f(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha) __asm__("glColor4f");
API(void,glColor4usv,(const GLushort* v)){alias_glColor4f((GLfloat)v[0] / UINT16_MAX, (GLfloat)v[1] / UINT16_MAX, (GLfloat)v[2] / UINT16_MAX, (GLfloat)v[3] / UINT16_MAX);}
void alias_glColorMaski(GLuint index, GLboolean r, GLboolean g, GLboolean b, GLboolean a) __asm__("glColorMaski");
API(void,glColorMaskiEXT,(GLuint index, GLboolean r, GLboolean g, GLboolean b, GLboolean a)){alias_glColorMaski(index, r, g, b, a);}
void alias_glColorPointer(GLint size, GLenum type, GLsizei stride, const void* pointer) __asm__("glColorPointer");
API(void,glColorPointerEXT,(GLint size, GLenum type, GLsizei stride, GLsizei count, const void* pointer)){alias_glColorPointer(size, type, stride, pointer);}
void alias_glCompileShader(GLuint shader) __asm__("glCompileShader");
API(void,glCompileShaderARB,(GLhandleARB shaderObj)){alias_glCompileShader(shaderObj);}
void alias_glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data) __asm__("glCompressedTexImage2D");
API(void,glCompressedTexImage1D,(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLint border, GLsizei imageSize, const void* data)){alias_glCompressedTexImage2D(target, level, internalformat, width, 1, border, imageSize, data);}
void alias_glCompressedTexImage1D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLint border, GLsizei imageSize, const void* data) __asm__("glCompressedTexImage1D");
API(void,glCompressedTexImage1DARB,(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLint border, GLsizei imageSize, const void* data)){alias_glCompressedTexImage1D(target, level, internalformat, width, border, imageSize, data);}
void alias_glCompressedTexImage2D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data) __asm__("glCompressedTexImage2D");
API(void,glCompressedTexImage2DARB,(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void* data)){alias_glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, data);}
void alias_glCompressedTexImage3D(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void* data) __asm__("glCompressedTexImage3D");
API(void,glCompressedTexImage3DARB,(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void* data)){alias_glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, data);}
void alias_glCompressedTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void* data) __asm__("glCompressedTexSubImage2D");
API(void,glCompressedTexSubImage1D,(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLsizei imageSize, const void* data)){alias_glCompressedTexSubImage2D(target, level, xoffset, 0, width, 1, format, imageSize, data);}
void alias_glCompressedTexSubImage1D(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLsizei imageSize, const void* data) __asm__("glCompressedTexSubImage1D");
API(void,glCompressedTexSubImage1DARB,(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLsizei imageSize, const void* data)){alias_glCompressedTexSubImage1D(target, level, xoffset, width, format, imageSize, data);}
void alias_glCompressedTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void* data) __asm__("glCompressedTexSubImage2D");
API(void,glCompressedTexSubImage2DARB,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void* data)){alias_glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data);}
void alias_glCompressedTexSubImage3D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void* data) __asm__("glCompressedTexSubImage3D");
API(void,glCompressedTexSubImage3DARB,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void* data)){alias_glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data);}
void alias_glCopyTexImage2D(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border) __asm__("glCopyTexImage2D");
API(void,glCopyTexImage1D,(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLint border)){alias_glCopyTexImage2D(target, level, internalformat, x, y, width, 1, border);}
void alias_glCopyTexImage1D(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLint border) __asm__("glCopyTexImage1D");
API(void,glCopyTexImage1DEXT,(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLint border)){alias_glCopyTexImage1D(target, level, internalformat, x, y, width, border);}
void alias_glCopyTexImage2D(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border) __asm__("glCopyTexImage2D");
API(void,glCopyTexImage2DEXT,(GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border)){alias_glCopyTexImage2D(target, level, internalformat, x, y, width, height, border);}
void alias_glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height) __asm__("glCopyTexSubImage2D");
API(void,glCopyTexSubImage1D,(GLenum target, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width)){alias_glCopyTexSubImage2D(target, level, xoffset, 0, x, y, width, 1);}
void alias_glCopyTexSubImage1D(GLenum target, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width) __asm__("glCopyTexSubImage1D");
API(void,glCopyTexSubImage1DEXT,(GLenum target, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width)){alias_glCopyTexSubImage1D(target, level, xoffset, x, y, width);}
void alias_glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height) __asm__("glCopyTexSubImage2D");
API(void,glCopyTexSubImage2DEXT,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height)){alias_glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);}
void alias_glCopyTexSubImage3D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height) __asm__("glCopyTexSubImage3D");
API(void,glCopyTexSubImage3DEXT,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height)){alias_glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height);}
GLuint alias_glCreateProgram(void) __asm__("glCreateProgram");
API(GLuint,glCreateProgramObjectARB,(void)){return alias_glCreateProgram();}
GLuint alias_glCreateShader(GLenum type) __asm__("glCreateShader");
API(GLuint,glCreateShaderObjectARB,(GLenum shaderType)){return alias_glCreateShader(shaderType);}
void alias_glDeleteBuffers(GLsizei n, const GLuint* buffers) __asm__("glDeleteBuffers");
API(void,glDeleteBuffersARB,(GLsizei n, const GLuint* buffers)){alias_glDeleteBuffers(n, buffers);}
void alias_glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers) __asm__("glDeleteFramebuffers");
API(void,glDeleteFramebuffersEXT,(GLsizei n, const GLuint* framebuffers)){alias_glDeleteFramebuffers(n, framebuffers);}
void alias_glDeleteQueries(GLsizei n, const GLuint* ids) __asm__("glDeleteQueries");
API(void,glDeleteQueriesARB,(GLsizei n, const GLuint* ids)){alias_glDeleteQueries(n, ids);}
void alias_glDeleteQueries(GLsizei n, const GLuint* ids) __asm__("glDeleteQueries");
API(void,glDeleteQueriesEXT,(GLsizei n, const GLuint* ids)){alias_glDeleteQueries(n, ids);}
void alias_glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers) __asm__("glDeleteRenderbuffers");
API(void,glDeleteRenderbuffersEXT,(GLsizei n, const GLuint* renderbuffers)){alias_glDeleteRenderbuffers(n, renderbuffers);}
void alias_glDeleteTextures(GLsizei n, const GLuint* textures) __asm__("glDeleteTextures");
API(void,glDeleteTexturesEXT,(GLsizei n, const GLuint* textures)){alias_glDeleteTextures(n, textures);}
void alias_glDetachShader(GLuint program, GLuint shader) __asm__("glDetachShader");
API(void,glDetachObjectARB,(GLhandleARB containerObj, GLhandleARB attachedObj)){alias_glDetachShader(containerObj, attachedObj);}
void alias_glDisableVertexAttribArray(GLuint index) __asm__("glDisableVertexAttribArray");
API(void,glDisableVertexAttribArrayARB,(GLuint index)){alias_glDisableVertexAttribArray(index);}
void alias_glDisablei(GLenum target, GLuint index) __asm__("glDisablei");
API(void,glDisableiEXT,(GLenum target, GLuint index)){alias_glDisablei(target, index);}
void alias_glDrawArrays(GLenum mode, GLint first, GLsizei count) __asm__("glDrawArrays");
API(void,glDrawArraysEXT,(GLenum mode, GLint first, GLsizei count)){alias_glDrawArrays(mode, first, count);}
void alias_glDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instancecount) __asm__("glDrawArraysInstanced");
API(void,glDrawArraysInstancedARB,(GLenum mode, GLint first, GLsizei count, GLsizei primcount)){alias_glDrawArraysInstanced(mode, first, count, primcount);}
void alias_glDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instancecount) __asm__("glDrawArraysInstanced");
API(void,glDrawArraysInstancedEXT,(GLenum mode, GLint start, GLsizei count, GLsizei primcount)){alias_glDrawArraysInstanced(mode, start, count, primcount);}
void alias_glDrawBuffers(GLsizei n, const GLenum* bufs) __asm__("glDrawBuffers");
API(void,glDrawBuffersARB,(GLsizei n, const GLenum* bufs)){alias_glDrawBuffers(n, bufs);}
void alias_glDrawBuffers(GLsizei n, const GLenum* bufs) __asm__("glDrawBuffers");
API(void,glDrawBuffersEXT,(GLsizei n, const GLenum* bufs)){alias_glDrawBuffers(n, bufs);}
void alias_glDrawElementsBaseVertex(GLenum mode, GLsizei count, GLenum type, const void* indices, GLint basevertex) __asm__("glDrawElementsBaseVertex");
API(void,glDrawElementsBaseVertexEXT,(GLenum mode, GLsizei count, GLenum type, const void* indices, GLint basevertex)){alias_glDrawElementsBaseVertex(mode, count, type, indices, basevertex);}
void alias_glDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount) __asm__("glDrawElementsInstanced");
API(void,glDrawElementsInstancedARB,(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei primcount)){alias_glDrawElementsInstanced(mode, count, type, indices, primcount);}
void alias_glDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount) __asm__("glDrawElementsInstanced");
API(void,glDrawElementsInstancedEXT,(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei primcount)){alias_glDrawElementsInstanced(mode, count, type, indices, primcount);}
void alias_glDrawElementsInstancedBaseVertex(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount, GLint basevertex) __asm__("glDrawElementsInstancedBaseVertex");
API(void,glDrawElementsInstancedBaseVertexEXT,(GLenum mode, GLsizei count, GLenum type, const void* indices, GLsizei instancecount, GLint basevertex)){alias_glDrawElementsInstancedBaseVertex(mode, count, type, indices, instancecount, basevertex);}
void alias_glDrawRangeElements(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void* indices) __asm__("glDrawRangeElements");
API(void,glDrawRangeElementsEXT,(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void* indices)){alias_glDrawRangeElements(mode, start, end, count, type, indices);}
void alias_glDrawRangeElementsBaseVertex(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void* indices, GLint basevertex) __asm__("glDrawRangeElementsBaseVertex");
API(void,glDrawRangeElementsBaseVertexEXT,(GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void* indices, GLint basevertex)){alias_glDrawRangeElementsBaseVertex(mode, start, end, count, type, indices, basevertex);}
void alias_glEnableVertexAttribArray(GLuint index) __asm__("glEnableVertexAttribArray");
API(void,glEnableVertexAttribArrayARB,(GLuint index)){alias_glEnableVertexAttribArray(index);}
void alias_glEnablei(GLenum target, GLuint index) __asm__("glEnablei");
API(void,glEnableiEXT,(GLenum target, GLuint index)){alias_glEnablei(target, index);}
void alias_glEndQuery(GLenum target) __asm__("glEndQuery");
API(void,glEndQueryARB,(GLenum target)){alias_glEndQuery(target);}
void alias_glEndQuery(GLenum target) __asm__("glEndQuery");
API(void,glEndQueryEXT,(GLenum target)){alias_glEndQuery(target);}
void alias_glEndTransformFeedback(void) __asm__("glEndTransformFeedback");
API(void,glEndTransformFeedbackEXT,(void)){alias_glEndTransformFeedback();}
void alias_glFlushMappedBufferRange(GLenum target, GLintptr offset, GLsizeiptr length) __asm__("glFlushMappedBufferRange");
API(void,glFlushMappedBufferRangeEXT,(GLenum target, GLintptr offset, GLsizeiptr length)){alias_glFlushMappedBufferRange(target, offset, length);}
void alias_glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) __asm__("glFramebufferRenderbuffer");
API(void,glFramebufferRenderbufferEXT,(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)){alias_glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer);}
void alias_glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) __asm__("glFramebufferTexture2D");
API(void,glFramebufferTexture1D,(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)){alias_glFramebufferTexture2D(target, attachment, textarget, texture, level);}
void alias_glFramebufferTexture1D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) __asm__("glFramebufferTexture1D");
API(void,glFramebufferTexture1DEXT,(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)){alias_glFramebufferTexture1D(target, attachment, textarget, texture, level);}
void alias_glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) __asm__("glFramebufferTexture2D");
API(void,glFramebufferTexture2DEXT,(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)){alias_glFramebufferTexture2D(target, attachment, textarget, texture, level);}
void alias_glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) __asm__("glFramebufferTexture2D");
API(void,glFramebufferTexture3D,(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLint zoffset)){alias_glFramebufferTexture2D(target, attachment, textarget, texture, level);}
void alias_glFramebufferTexture3D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLint zoffset) __asm__("glFramebufferTexture3D");
API(void,glFramebufferTexture3DEXT,(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLint zoffset)){alias_glFramebufferTexture3D(target, attachment, textarget, texture, level, zoffset);}
void alias_glFramebufferTextureLayer(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer) __asm__("glFramebufferTextureLayer");
API(void,glFramebufferTextureLayerARB,(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer)){alias_glFramebufferTextureLayer(target, attachment, texture, level, layer);}
void alias_glFramebufferTextureLayer(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer) __asm__("glFramebufferTextureLayer");
API(void,glFramebufferTextureLayerEXT,(GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer)){alias_glFramebufferTextureLayer(target, attachment, texture, level, layer);}
void alias_glGenBuffers(GLsizei n, GLuint* buffers) __asm__("glGenBuffers");
API(void,glGenBuffersARB,(GLsizei n, GLuint* buffers)){alias_glGenBuffers(n, buffers);}
void alias_glGenFramebuffers(GLsizei n, GLuint* framebuffers) __asm__("glGenFramebuffers");
API(void,glGenFramebuffersEXT,(GLsizei n, GLuint* framebuffers)){alias_glGenFramebuffers(n, framebuffers);}
void alias_glGenQueries(GLsizei n, GLuint* ids) __asm__("glGenQueries");
API(void,glGenQueriesARB,(GLsizei n, GLuint* ids)){alias_glGenQueries(n, ids);}
void alias_glGenQueries(GLsizei n, GLuint* ids) __asm__("glGenQueries");
API(void,glGenQueriesEXT,(GLsizei n, GLuint* ids)){alias_glGenQueries(n, ids);}
void alias_glGenRenderbuffers(GLsizei n, GLuint* renderbuffers) __asm__("glGenRenderbuffers");
API(void,glGenRenderbuffersEXT,(GLsizei n, GLuint* renderbuffers)){alias_glGenRenderbuffers(n, renderbuffers);}
void alias_glGenTextures(GLsizei n, GLuint* textures) __asm__("glGenTextures");
API(void,glGenTexturesEXT,(GLsizei n, GLuint* textures)){alias_glGenTextures(n, textures);}
void alias_glGenerateMipmap(GLenum target) __asm__("glGenerateMipmap");
API(void,glGenerateMipmapEXT,(GLenum target)){alias_glGenerateMipmap(target);}
void alias_glGetActiveAttrib(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name) __asm__("glGetActiveAttrib");
API(void,glGetActiveAttribARB,(GLhandleARB programObj, GLuint index, GLsizei maxLength, GLsizei* length, GLint* size, GLenum* type, GLcharARB* name)){alias_glGetActiveAttrib(programObj, index, maxLength, length, size, type, name);}
void alias_glGetActiveUniform(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type, GLchar* name) __asm__("glGetActiveUniform");
API(void,glGetActiveUniformARB,(GLhandleARB programObj, GLuint index, GLsizei maxLength, GLsizei* length, GLint* size, GLenum* type, GLcharARB* name)){alias_glGetActiveUniform(programObj, index, maxLength, length, size, type, name);}
void alias_glGetAttachedShaders(GLuint program, GLsizei maxCount, GLsizei* count, GLuint* shaders) __asm__("glGetAttachedShaders");
API(void,glGetAttachedObjectsARB,(GLhandleARB containerObj, GLsizei maxCount, GLsizei* count, GLhandleARB* obj)){alias_glGetAttachedShaders(containerObj, maxCount, count, obj);}
GLint alias_glGetAttribLocation(GLuint program, const GLchar* name) __asm__("glGetAttribLocation");
API(GLint,glGetAttribLocationARB,(GLhandleARB programObj, const GLcharARB* name)){return alias_glGetAttribLocation(programObj, name);}
void alias_glGetBufferParameteriv(GLenum target, GLenum pname, GLint* params) __asm__("glGetBufferParameteriv");
API(void,glGetBufferParameterivARB,(GLenum target, GLenum pname, GLint* params)){alias_glGetBufferParameteriv(target, pname, params);}
void alias_glGetBufferPointerv(GLenum target, GLenum pname, void** params) __asm__("glGetBufferPointerv");
API(void,glGetBufferPointervARB,(GLenum target, GLenum pname, void** params)){alias_glGetBufferPointerv(target, pname, params);}
void alias_glGetBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, void* data) __asm__("glGetBufferSubData");
API(void,glGetBufferSubDataARB,(GLenum target, GLintptrARB offset, GLsizeiptrARB size, void* data)){alias_glGetBufferSubData(target, offset, size, data);}
void alias_glGetCompressedTexImage(GLenum target, GLint level, void* img) __asm__("glGetCompressedTexImage");
API(void,glGetCompressedTexImageARB,(GLenum target, GLint level, void* img)){alias_glGetCompressedTexImage(target, level, img);}
GLint alias_glGetFragDataLocation(GLuint program, const GLchar* name) __asm__("glGetFragDataLocation");
API(GLint,glGetFragDataLocationEXT,(GLuint program, const GLchar* name)){return alias_glGetFragDataLocation(program, name);}
void alias_glGetFramebufferAttachmentParameteriv(GLenum target, GLenum attachment, GLenum pname, GLint* params) __asm__("glGetFramebufferAttachmentParameteriv");
API(void,glGetFramebufferAttachmentParameterivEXT,(GLenum target, GLenum attachment, GLenum pname, GLint* params)){alias_glGetFramebufferAttachmentParameteriv(target, attachment, pname, params);}
void alias_glGetInteger64v(GLenum pname, GLint64* data) __asm__("glGetInteger64v");
API(void,glGetInteger64vEXT,(GLenum pname, GLint64* data)){alias_glGetInteger64v(pname, data);}
void alias_glGetIntegeri_v(GLenum target, GLuint index, GLint* data) __asm__("glGetIntegeri_v");
API(void,glGetIntegeri_vEXT,(GLenum target, GLuint index, GLint* data)){alias_glGetIntegeri_v(target, index, data);}
void alias_glGetPointerv(GLenum pname, void** params) __asm__("glGetPointerv");
API(void,glGetPointervEXT,(GLenum pname, void** params)){alias_glGetPointerv(pname, params);}
void alias_glGetQueryObjectiv(GLuint id, GLenum pname, GLint* params) __asm__("glGetQueryObjectiv");
API(void,glGetQueryObjectivARB,(GLuint id, GLenum pname, GLint* params)){alias_glGetQueryObjectiv(id, pname, params);}
void alias_glGetQueryObjectiv(GLuint id, GLenum pname, GLint* params) __asm__("glGetQueryObjectiv");
API(void,glGetQueryObjectivEXT,(GLuint id, GLenum pname, GLint* params)){alias_glGetQueryObjectiv(id, pname, params);}
void alias_glGetQueryObjectuiv(GLuint id, GLenum pname, GLuint* params) __asm__("glGetQueryObjectuiv");
API(void,glGetQueryObjectuivARB,(GLuint id, GLenum pname, GLuint* params)){alias_glGetQueryObjectuiv(id, pname, params);}
void alias_glGetQueryObjectuiv(GLuint id, GLenum pname, GLuint* params) __asm__("glGetQueryObjectuiv");
API(void,glGetQueryObjectuivEXT,(GLuint id, GLenum pname, GLuint* params)){alias_glGetQueryObjectuiv(id, pname, params);}
void alias_glGetQueryiv(GLenum target, GLenum pname, GLint* params) __asm__("glGetQueryiv");
API(void,glGetQueryivARB,(GLenum target, GLenum pname, GLint* params)){alias_glGetQueryiv(target, pname, params);}
void alias_glGetQueryiv(GLenum target, GLenum pname, GLint* params) __asm__("glGetQueryiv");
API(void,glGetQueryivEXT,(GLenum target, GLenum pname, GLint* params)){alias_glGetQueryiv(target, pname, params);}
void alias_glGetRenderbufferParameteriv(GLenum target, GLenum pname, GLint* params) __asm__("glGetRenderbufferParameteriv");
API(void,glGetRenderbufferParameterivEXT,(GLenum target, GLenum pname, GLint* params)){alias_glGetRenderbufferParameteriv(target, pname, params);}
void alias_glGetSamplerParameteriv(GLuint sampler, GLenum pname, GLint* params) __asm__("glGetSamplerParameteriv");
API(void,glGetSamplerParameterIiv,(GLuint sampler, GLenum pname, GLint* params)){alias_glGetSamplerParameteriv(sampler, pname, params);}
void alias_glGetSamplerParameterIiv(GLuint sampler, GLenum pname, GLint* params) __asm__("glGetSamplerParameterIiv");
API(void,glGetSamplerParameterIivEXT,(GLuint sampler, GLenum pname, GLint* params)){alias_glGetSamplerParameterIiv(sampler, pname, params);}
void alias_glGetSamplerParameteriv(GLuint sampler, GLenum pname, GLint* params) __asm__("glGetSamplerParameteriv");
API(void,glGetSamplerParameterIuiv,(GLuint sampler, GLenum pname, GLuint* params)){alias_glGetSamplerParameteriv(sampler, pname, (GLint*)params);}
void alias_glGetSamplerParameterIuiv(GLuint sampler, GLenum pname, GLuint* params) __asm__("glGetSamplerParameterIuiv");
API(void,glGetSamplerParameterIuivEXT,(GLuint sampler, GLenum pname, GLuint* params)){alias_glGetSamplerParameterIuiv(sampler, pname, params);}
void alias_glGetShaderSource(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* source) __asm__("glGetShaderSource");
API(void,glGetShaderSourceARB,(GLhandleARB obj, GLsizei maxLength, GLsizei* length, GLcharARB* source)){alias_glGetShaderSource(obj, maxLength, length, source);}
void alias_glGetTexParameterIiv(GLenum target, GLenum pname, GLint* params) __asm__("glGetTexParameterIiv");
API(void,glGetTexParameterIivEXT,(GLenum target, GLenum pname, GLint* params)){alias_glGetTexParameterIiv(target, pname, params);}
void alias_glGetTexParameterIuiv(GLenum target, GLenum pname, GLuint* params) __asm__("glGetTexParameterIuiv");
API(void,glGetTexParameterIuivEXT,(GLenum target, GLenum pname, GLuint* params)){alias_glGetTexParameterIuiv(target, pname, params);}
void alias_glGetTransformFeedbackVarying(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLsizei* size, GLenum* type, GLchar* name) __asm__("glGetTransformFeedbackVarying");
API(void,glGetTransformFeedbackVaryingEXT,(GLuint program, GLuint index, GLsizei bufSize, GLsizei* length, GLsizei* size, GLenum* type, GLchar* name)){alias_glGetTransformFeedbackVarying(program, index, bufSize, length, size, type, name);}
GLint alias_glGetUniformLocation(GLuint program, const GLchar* name) __asm__("glGetUniformLocation");
API(GLint,glGetUniformLocationARB,(GLhandleARB programObj, const GLcharARB* name)){return alias_glGetUniformLocation(programObj, name);}
void alias_glGetUniformfv(GLuint program, GLint location, GLfloat* params) __asm__("glGetUniformfv");
API(void,glGetUniformfvARB,(GLhandleARB programObj, GLint location, GLfloat* params)){alias_glGetUniformfv(programObj, location, params);}
void alias_glGetUniformiv(GLuint program, GLint location, GLint* params) __asm__("glGetUniformiv");
API(void,glGetUniformivARB,(GLhandleARB programObj, GLint location, GLint* params)){alias_glGetUniformiv(programObj, location, params);}
void alias_glGetUniformuiv(GLuint program, GLint location, GLuint* params) __asm__("glGetUniformuiv");
API(void,glGetUniformuivEXT,(GLuint program, GLint location, GLuint* params)){alias_glGetUniformuiv(program, location, params);}
void alias_glGetVertexAttribIiv(GLuint index, GLenum pname, GLint* params) __asm__("glGetVertexAttribIiv");
API(void,glGetVertexAttribIivEXT,(GLuint index, GLenum pname, GLint* params)){alias_glGetVertexAttribIiv(index, pname, params);}
void alias_glGetVertexAttribIuiv(GLuint index, GLenum pname, GLuint* params) __asm__("glGetVertexAttribIuiv");
API(void,glGetVertexAttribIuivEXT,(GLuint index, GLenum pname, GLuint* params)){alias_glGetVertexAttribIuiv(index, pname, params);}
void alias_glGetVertexAttribPointerv(GLuint index, GLenum pname, void** pointer) __asm__("glGetVertexAttribPointerv");
API(void,glGetVertexAttribPointervARB,(GLuint index, GLenum pname, void** pointer)){alias_glGetVertexAttribPointerv(index, pname, pointer);}
void alias_glGetVertexAttribdv(GLuint index, GLenum pname, GLdouble* params) __asm__("glGetVertexAttribdv");
API(void,glGetVertexAttribdvARB,(GLuint index, GLenum pname, GLdouble* params)){alias_glGetVertexAttribdv(index, pname, params);}
void alias_glGetVertexAttribfv(GLuint index, GLenum pname, GLfloat* params) __asm__("glGetVertexAttribfv");
API(void,glGetVertexAttribfvARB,(GLuint index, GLenum pname, GLfloat* params)){alias_glGetVertexAttribfv(index, pname, params);}
void alias_glGetVertexAttribiv(GLuint index, GLenum pname, GLint* params) __asm__("glGetVertexAttribiv");
API(void,glGetVertexAttribivARB,(GLuint index, GLenum pname, GLint* params)){alias_glGetVertexAttribiv(index, pname, params);}
GLboolean alias_glIsBuffer(GLuint buffer) __asm__("glIsBuffer");
API(GLboolean,glIsBufferARB,(GLuint buffer)){return alias_glIsBuffer(buffer);}
GLboolean alias_glIsEnabledi(GLenum target, GLuint index) __asm__("glIsEnabledi");
API(GLboolean,glIsEnablediEXT,(GLenum target, GLuint index)){return alias_glIsEnabledi(target, index);}
GLboolean alias_glIsFramebuffer(GLuint framebuffer) __asm__("glIsFramebuffer");
API(GLboolean,glIsFramebufferEXT,(GLuint framebuffer)){return alias_glIsFramebuffer(framebuffer);}
GLboolean alias_glIsProgram(GLuint program) __asm__("glIsProgram");
API(GLboolean,glIsProgramARB,(GLuint program)){return alias_glIsProgram(program);}
GLboolean alias_glIsQuery(GLuint id) __asm__("glIsQuery");
API(GLboolean,glIsQueryARB,(GLuint id)){return alias_glIsQuery(id);}
GLboolean alias_glIsQuery(GLuint id) __asm__("glIsQuery");
API(GLboolean,glIsQueryEXT,(GLuint id)){return alias_glIsQuery(id);}
GLboolean alias_glIsRenderbuffer(GLuint renderbuffer) __asm__("glIsRenderbuffer");
API(GLboolean,glIsRenderbufferEXT,(GLuint renderbuffer)){return alias_glIsRenderbuffer(renderbuffer);}
GLboolean alias_glIsTexture(GLuint texture) __asm__("glIsTexture");
API(GLboolean,glIsTextureEXT,(GLuint texture)){return alias_glIsTexture(texture);}
void alias_glLinkProgram(GLuint program) __asm__("glLinkProgram");
API(void,glLinkProgramARB,(GLhandleARB programObj)){alias_glLinkProgram(programObj);}
void* alias_glMapBuffer(GLenum target, GLenum access) __asm__("glMapBuffer");
API(void*,glMapBufferARB,(GLenum target, GLenum access)){return alias_glMapBuffer(target, access);}
void* alias_glMapBufferRange(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access) __asm__("glMapBufferRange");
API(void*,glMapBufferRangeEXT,(GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access)){return alias_glMapBufferRange(target, offset, length, access);}
void alias_glMultiDrawArrays(GLenum mode, const GLint* first, const GLsizei* count, GLsizei drawcount) __asm__("glMultiDrawArrays");
API(void,glMultiDrawArraysEXT,(GLenum mode, const GLint* first, const GLsizei* count, GLsizei primcount)){alias_glMultiDrawArrays(mode, first, count, primcount);}
void alias_glMultiDrawElements(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei drawcount) __asm__("glMultiDrawElements");
API(void,glMultiDrawElementsEXT,(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei primcount)){alias_glMultiDrawElements(mode, count, type, indices, primcount);}
void alias_glMultiDrawElementsBaseVertex(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei drawcount, const GLint* basevertex) __asm__("glMultiDrawElementsBaseVertex");
API(void,glMultiDrawElementsBaseVertexEXT,(GLenum mode, const GLsizei* count, GLenum type, const void* const* indices, GLsizei drawcount, const GLint* basevertex)){alias_glMultiDrawElementsBaseVertex(mode, count, type, indices, drawcount, basevertex);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1d,(GLenum target, GLdouble s)){alias_glMultiTexCoord4f(target, (GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1d(GLenum target, GLdouble s) __asm__("glMultiTexCoord1d");
API(void,glMultiTexCoord1dARB,(GLenum target, GLdouble s)){alias_glMultiTexCoord1d(target, s);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1dv,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1dv(GLenum target, const GLdouble* v) __asm__("glMultiTexCoord1dv");
API(void,glMultiTexCoord1dvARB,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord1dv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1f,(GLenum target, GLfloat s)){alias_glMultiTexCoord4f(target, s, 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1f(GLenum target, GLfloat s) __asm__("glMultiTexCoord1f");
API(void,glMultiTexCoord1fARB,(GLenum target, GLfloat s)){alias_glMultiTexCoord1f(target, s);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1fv,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord4f(target, v[0], 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1fv(GLenum target, const GLfloat* v) __asm__("glMultiTexCoord1fv");
API(void,glMultiTexCoord1fvARB,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord1fv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1i,(GLenum target, GLint s)){alias_glMultiTexCoord4f(target, (GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1i(GLenum target, GLint s) __asm__("glMultiTexCoord1i");
API(void,glMultiTexCoord1iARB,(GLenum target, GLint s)){alias_glMultiTexCoord1i(target, s);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1iv,(GLenum target, const GLint* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1iv(GLenum target, const GLint* v) __asm__("glMultiTexCoord1iv");
API(void,glMultiTexCoord1ivARB,(GLenum target, const GLint* v)){alias_glMultiTexCoord1iv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1s,(GLenum target, GLshort s)){alias_glMultiTexCoord4f(target, (GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1s(GLenum target, GLshort s) __asm__("glMultiTexCoord1s");
API(void,glMultiTexCoord1sARB,(GLenum target, GLshort s)){alias_glMultiTexCoord1s(target, s);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord1sv,(GLenum target, const GLshort* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glMultiTexCoord1sv(GLenum target, const GLshort* v) __asm__("glMultiTexCoord1sv");
API(void,glMultiTexCoord1svARB,(GLenum target, const GLshort* v)){alias_glMultiTexCoord1sv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2d,(GLenum target, GLdouble s, GLdouble t)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glMultiTexCoord2d(GLenum target, GLdouble s, GLdouble t) __asm__("glMultiTexCoord2d");
API(void,glMultiTexCoord2dARB,(GLenum target, GLdouble s, GLdouble t)){alias_glMultiTexCoord2d(target, s, t);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2dv,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glMultiTexCoord2dv(GLenum target, const GLdouble* v) __asm__("glMultiTexCoord2dv");
API(void,glMultiTexCoord2dvARB,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord2dv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2f,(GLenum target, GLfloat s, GLfloat t)){alias_glMultiTexCoord4f(target, s, t, 0.0f, 1.0f);}
void alias_glMultiTexCoord2f(GLenum target, GLfloat s, GLfloat t) __asm__("glMultiTexCoord2f");
API(void,glMultiTexCoord2fARB,(GLenum target, GLfloat s, GLfloat t)){alias_glMultiTexCoord2f(target, s, t);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2fv,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord4f(target, v[0], v[1], 0.0f, 1.0f);}
void alias_glMultiTexCoord2fv(GLenum target, const GLfloat* v) __asm__("glMultiTexCoord2fv");
API(void,glMultiTexCoord2fvARB,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord2fv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2i,(GLenum target, GLint s, GLint t)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glMultiTexCoord2i(GLenum target, GLint s, GLint t) __asm__("glMultiTexCoord2i");
API(void,glMultiTexCoord2iARB,(GLenum target, GLint s, GLint t)){alias_glMultiTexCoord2i(target, s, t);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2iv,(GLenum target, const GLint* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glMultiTexCoord2iv(GLenum target, const GLint* v) __asm__("glMultiTexCoord2iv");
API(void,glMultiTexCoord2ivARB,(GLenum target, const GLint* v)){alias_glMultiTexCoord2iv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2s,(GLenum target, GLshort s, GLshort t)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glMultiTexCoord2s(GLenum target, GLshort s, GLshort t) __asm__("glMultiTexCoord2s");
API(void,glMultiTexCoord2sARB,(GLenum target, GLshort s, GLshort t)){alias_glMultiTexCoord2s(target, s, t);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord2sv,(GLenum target, const GLshort* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glMultiTexCoord2sv(GLenum target, const GLshort* v) __asm__("glMultiTexCoord2sv");
API(void,glMultiTexCoord2svARB,(GLenum target, const GLshort* v)){alias_glMultiTexCoord2sv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3d,(GLenum target, GLdouble s, GLdouble t, GLdouble r)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glMultiTexCoord3d(GLenum target, GLdouble s, GLdouble t, GLdouble r) __asm__("glMultiTexCoord3d");
API(void,glMultiTexCoord3dARB,(GLenum target, GLdouble s, GLdouble t, GLdouble r)){alias_glMultiTexCoord3d(target, s, t, r);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3dv,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glMultiTexCoord3dv(GLenum target, const GLdouble* v) __asm__("glMultiTexCoord3dv");
API(void,glMultiTexCoord3dvARB,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord3dv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3f,(GLenum target, GLfloat s, GLfloat t, GLfloat r)){alias_glMultiTexCoord4f(target, s, t, r, 1.0f);}
void alias_glMultiTexCoord3f(GLenum target, GLfloat s, GLfloat t, GLfloat r) __asm__("glMultiTexCoord3f");
API(void,glMultiTexCoord3fARB,(GLenum target, GLfloat s, GLfloat t, GLfloat r)){alias_glMultiTexCoord3f(target, s, t, r);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3fv,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord4f(target, v[0], v[1], v[2], 1.0f);}
void alias_glMultiTexCoord3fv(GLenum target, const GLfloat* v) __asm__("glMultiTexCoord3fv");
API(void,glMultiTexCoord3fvARB,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord3fv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3i,(GLenum target, GLint s, GLint t, GLint r)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glMultiTexCoord3i(GLenum target, GLint s, GLint t, GLint r) __asm__("glMultiTexCoord3i");
API(void,glMultiTexCoord3iARB,(GLenum target, GLint s, GLint t, GLint r)){alias_glMultiTexCoord3i(target, s, t, r);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3iv,(GLenum target, const GLint* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glMultiTexCoord3iv(GLenum target, const GLint* v) __asm__("glMultiTexCoord3iv");
API(void,glMultiTexCoord3ivARB,(GLenum target, const GLint* v)){alias_glMultiTexCoord3iv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3s,(GLenum target, GLshort s, GLshort t, GLshort r)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glMultiTexCoord3s(GLenum target, GLshort s, GLshort t, GLshort r) __asm__("glMultiTexCoord3s");
API(void,glMultiTexCoord3sARB,(GLenum target, GLshort s, GLshort t, GLshort r)){alias_glMultiTexCoord3s(target, s, t, r);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord3sv,(GLenum target, const GLshort* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glMultiTexCoord3sv(GLenum target, const GLshort* v) __asm__("glMultiTexCoord3sv");
API(void,glMultiTexCoord3svARB,(GLenum target, const GLshort* v)){alias_glMultiTexCoord3sv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4d,(GLenum target, GLdouble s, GLdouble t, GLdouble r, GLdouble q)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glMultiTexCoord4d(GLenum target, GLdouble s, GLdouble t, GLdouble r, GLdouble q) __asm__("glMultiTexCoord4d");
API(void,glMultiTexCoord4dARB,(GLenum target, GLdouble s, GLdouble t, GLdouble r, GLdouble q)){alias_glMultiTexCoord4d(target, s, t, r, q);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4dv,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glMultiTexCoord4dv(GLenum target, const GLdouble* v) __asm__("glMultiTexCoord4dv");
API(void,glMultiTexCoord4dvARB,(GLenum target, const GLdouble* v)){alias_glMultiTexCoord4dv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4fARB,(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q)){alias_glMultiTexCoord4f(target, s, t, r, q);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4fv,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord4f(target, v[0], v[1], v[2], v[3]);}
void alias_glMultiTexCoord4fv(GLenum target, const GLfloat* v) __asm__("glMultiTexCoord4fv");
API(void,glMultiTexCoord4fvARB,(GLenum target, const GLfloat* v)){alias_glMultiTexCoord4fv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4i,(GLenum target, GLint s, GLint t, GLint r, GLint q)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glMultiTexCoord4i(GLenum target, GLint s, GLint t, GLint r, GLint q) __asm__("glMultiTexCoord4i");
API(void,glMultiTexCoord4iARB,(GLenum target, GLint s, GLint t, GLint r, GLint q)){alias_glMultiTexCoord4i(target, s, t, r, q);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4iv,(GLenum target, const GLint* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glMultiTexCoord4iv(GLenum target, const GLint* v) __asm__("glMultiTexCoord4iv");
API(void,glMultiTexCoord4ivARB,(GLenum target, const GLint* v)){alias_glMultiTexCoord4iv(target, v);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4s,(GLenum target, GLshort s, GLshort t, GLshort r, GLshort q)){alias_glMultiTexCoord4f(target, (GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glMultiTexCoord4s(GLenum target, GLshort s, GLshort t, GLshort r, GLshort q) __asm__("glMultiTexCoord4s");
API(void,glMultiTexCoord4sARB,(GLenum target, GLshort s, GLshort t, GLshort r, GLshort q)){alias_glMultiTexCoord4s(target, s, t, r, q);}
void alias_glMultiTexCoord4f(GLenum target, GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glMultiTexCoord4f");
API(void,glMultiTexCoord4sv,(GLenum target, const GLshort* v)){alias_glMultiTexCoord4f(target, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glMultiTexCoord4sv(GLenum target, const GLshort* v) __asm__("glMultiTexCoord4sv");
API(void,glMultiTexCoord4svARB,(GLenum target, const GLshort* v)){alias_glMultiTexCoord4sv(target, v);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3b,(GLbyte nx, GLbyte ny, GLbyte nz)){alias_glNormal3f((GLfloat)nx, (GLfloat)ny, (GLfloat)nz);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3bv,(const GLbyte* v)){alias_glNormal3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3d,(GLdouble nx, GLdouble ny, GLdouble nz)){alias_glNormal3f((GLfloat)nx, (GLfloat)ny, (GLfloat)nz);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3dv,(const GLdouble* v)){alias_glNormal3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3fv,(const GLfloat* v)){alias_glNormal3f(v[0], v[1], v[2]);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3i,(GLint nx, GLint ny, GLint nz)){alias_glNormal3f((GLfloat)nx, (GLfloat)ny, (GLfloat)nz);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3iv,(const GLint* v)){alias_glNormal3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3s,(GLshort nx, GLshort ny, GLshort nz)){alias_glNormal3f((GLfloat)nx, (GLfloat)ny, (GLfloat)nz);}
void alias_glNormal3f(GLfloat nx, GLfloat ny, GLfloat nz) __asm__("glNormal3f");
API(void,glNormal3sv,(const GLshort* v)){alias_glNormal3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glNormalPointer(GLenum type, GLsizei stride, const void* pointer) __asm__("glNormalPointer");
API(void,glNormalPointerEXT,(GLenum type, GLsizei stride, GLsizei count, const void* pointer)){alias_glNormalPointer(type, stride, pointer);}
void alias_glPixelStorei(GLenum pname, GLint param) __asm__("glPixelStorei");
API(void,glPixelStoref,(GLenum pname, GLfloat param)){alias_glPixelStorei(pname, pname==GL_UNPACK_SWAP_BYTES?param!=0:(GLint)param);}
void alias_glPointParameterf(GLenum pname, GLfloat param) __asm__("glPointParameterf");
API(void,glPointParameterfARB,(GLenum pname, GLfloat param)){alias_glPointParameterf(pname, param);}
void alias_glPointParameterf(GLenum pname, GLfloat param) __asm__("glPointParameterf");
API(void,glPointParameterfEXT,(GLenum pname, GLfloat param)){alias_glPointParameterf(pname, param);}
void alias_glPointParameterfv(GLenum pname, const GLfloat* params) __asm__("glPointParameterfv");
API(void,glPointParameterfvARB,(GLenum pname, const GLfloat* params)){alias_glPointParameterfv(pname, params);}
void alias_glPointParameterfv(GLenum pname, const GLfloat* params) __asm__("glPointParameterfv");
API(void,glPointParameterfvEXT,(GLenum pname, const GLfloat* params)){alias_glPointParameterfv(pname, params);}
void alias_glPolygonOffset(GLfloat factor, GLfloat units) __asm__("glPolygonOffset");
API(void,glPolygonOffsetEXT,(GLfloat factor, GLfloat bias)){alias_glPolygonOffset(factor, bias);}
void alias_glPrioritizeTextures(GLsizei n, const GLuint* textures, const GLfloat* priorities) __asm__("glPrioritizeTextures");
API(void,glPrioritizeTexturesEXT,(GLsizei n, const GLuint* textures, const GLclampf* priorities)){alias_glPrioritizeTextures(n, textures, priorities);}
void alias_glProgramEnvParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramEnvParameter4fARB");
API(void,glProgramEnvParameter4dARB,(GLenum target, GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glProgramEnvParameter4fARB(target, index, (GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glProgramEnvParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramEnvParameter4fARB");
API(void,glProgramEnvParameter4dvARB,(GLenum target, GLuint index, const GLdouble* params)){alias_glProgramEnvParameter4fARB(target, index, (GLfloat)params[0], (GLfloat)params[1], (GLfloat)params[2], (GLfloat)params[3]);}
void alias_glProgramEnvParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramEnvParameter4fARB");
API(void,glProgramEnvParameter4fvARB,(GLenum target, GLuint index, const GLfloat* params)){alias_glProgramEnvParameter4fARB(target, index, params[0], params[1], params[2], params[3]);}
void alias_glProgramLocalParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramLocalParameter4fARB");
API(void,glProgramLocalParameter4dARB,(GLenum target, GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glProgramLocalParameter4fARB(target, index, (GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glProgramLocalParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramLocalParameter4fARB");
API(void,glProgramLocalParameter4dvARB,(GLenum target, GLuint index, const GLdouble* params)){alias_glProgramLocalParameter4fARB(target, index, (GLfloat)params[0], (GLfloat)params[1], (GLfloat)params[2], (GLfloat)params[3]);}
void alias_glProgramLocalParameter4fARB(GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glProgramLocalParameter4fARB");
API(void,glProgramLocalParameter4fvARB,(GLenum target, GLuint index, const GLfloat* params)){alias_glProgramLocalParameter4fARB(target, index, params[0], params[1], params[2], params[3]);}
void alias_glQueryCounter(GLuint id, GLenum target) __asm__("glQueryCounter");
API(void,glQueryCounterEXT,(GLuint id, GLenum target)){alias_glQueryCounter(id, target);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2d,(GLdouble x, GLdouble y)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2dv,(const GLdouble* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2f,(GLfloat x, GLfloat y)){alias_glRasterPos4f(x, y, 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2fv,(const GLfloat* v)){alias_glRasterPos4f(v[0], v[1], 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2i,(GLint x, GLint y)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2iv,(const GLint* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2s,(GLshort x, GLshort y)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos2sv,(const GLshort* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3d,(GLdouble x, GLdouble y, GLdouble z)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3dv,(const GLdouble* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3f,(GLfloat x, GLfloat y, GLfloat z)){alias_glRasterPos4f(x, y, z, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3fv,(const GLfloat* v)){alias_glRasterPos4f(v[0], v[1], v[2], 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3i,(GLint x, GLint y, GLint z)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3iv,(const GLint* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3s,(GLshort x, GLshort y, GLshort z)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos3sv,(const GLshort* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4d,(GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4dv,(const GLdouble* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4fv,(const GLfloat* v)){alias_glRasterPos4f(v[0], v[1], v[2], v[3]);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4i,(GLint x, GLint y, GLint z, GLint w)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4iv,(const GLint* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4s,(GLshort x, GLshort y, GLshort z, GLshort w)){alias_glRasterPos4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glRasterPos4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glRasterPos4f");
API(void,glRasterPos4sv,(const GLshort* v)){alias_glRasterPos4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRectd,(GLdouble x1, GLdouble y1, GLdouble x2, GLdouble y2)){alias_glRectf((GLfloat)x1, (GLfloat)y1, (GLfloat)x2, (GLfloat)y2);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRectdv,(const GLdouble* v1, const GLdouble* v2)){alias_glRectf((GLfloat)v1[0], (GLfloat)v1[1], (GLfloat)v2[0], (GLfloat)v2[1]);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRectfv,(const GLfloat* v1, const GLfloat* v2)){alias_glRectf(v1[0], v1[1], v2[0], v2[1]);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRecti,(GLint x1, GLint y1, GLint x2, GLint y2)){alias_glRectf((GLfloat)x1, (GLfloat)y1, (GLfloat)x2, (GLfloat)y2);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRectiv,(const GLint* v1, const GLint* v2)){alias_glRectf((GLfloat)v1[0], (GLfloat)v1[1], (GLfloat)v2[0], (GLfloat)v2[1]);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRects,(GLshort x1, GLshort y1, GLshort x2, GLshort y2)){alias_glRectf((GLfloat)x1, (GLfloat)y1, (GLfloat)x2, (GLfloat)y2);}
void alias_glRectf(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2) __asm__("glRectf");
API(void,glRectsv,(const GLshort* v1, const GLshort* v2)){alias_glRectf((GLfloat)v1[0], (GLfloat)v1[1], (GLfloat)v2[0], (GLfloat)v2[1]);}
void alias_glRenderbufferStorage(GLenum target, GLenum internalformat, GLsizei width, GLsizei height) __asm__("glRenderbufferStorage");
API(void,glRenderbufferStorageEXT,(GLenum target, GLenum internalformat, GLsizei width, GLsizei height)){alias_glRenderbufferStorage(target, internalformat, width, height);}
void alias_glRenderbufferStorageMultisample(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height) __asm__("glRenderbufferStorageMultisample");
API(void,glRenderbufferStorageMultisampleEXT,(GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height)){alias_glRenderbufferStorageMultisample(target, samples, internalformat, width, height);}
void alias_glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z) __asm__("glRotatef");
API(void,glRotated,(GLdouble angle, GLdouble x, GLdouble y, GLdouble z)){alias_glRotatef((GLfloat)angle, (GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glSampleCoverage(GLfloat value, GLboolean invert) __asm__("glSampleCoverage");
API(void,glSampleCoverageARB,(GLfloat value, GLboolean invert)){alias_glSampleCoverage(value, invert);}
void alias_glSamplerParameterIiv(GLuint sampler, GLenum pname, const GLint* param) __asm__("glSamplerParameterIiv");
API(void,glSamplerParameterIivEXT,(GLuint sampler, GLenum pname, const GLint* param)){alias_glSamplerParameterIiv(sampler, pname, param);}
void alias_glSamplerParameterIuiv(GLuint sampler, GLenum pname, const GLuint* param) __asm__("glSamplerParameterIuiv");
API(void,glSamplerParameterIuivEXT,(GLuint sampler, GLenum pname, const GLuint* param)){alias_glSamplerParameterIuiv(sampler, pname, param);}
void alias_glScalef(GLfloat x, GLfloat y, GLfloat z) __asm__("glScalef");
API(void,glScaled,(GLdouble x, GLdouble y, GLdouble z)){alias_glScalef((GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glShaderSource(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length) __asm__("glShaderSource");
API(void,glShaderSourceARB,(GLhandleARB shaderObj, GLsizei count, const GLcharARB** string, const GLint* length)){alias_glShaderSource(shaderObj, count, string, length);}
void alias_glTexBuffer(GLenum target, GLenum internalformat, GLuint buffer) __asm__("glTexBuffer");
API(void,glTexBufferARB,(GLenum target, GLenum internalformat, GLuint buffer)){alias_glTexBuffer(target, internalformat, buffer);}
void alias_glTexBuffer(GLenum target, GLenum internalformat, GLuint buffer) __asm__("glTexBuffer");
API(void,glTexBufferEXT,(GLenum target, GLenum internalformat, GLuint buffer)){alias_glTexBuffer(target, internalformat, buffer);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1d,(GLdouble s)){alias_glTexCoord4f((GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1dv,(const GLdouble* v)){alias_glTexCoord4f((GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1f,(GLfloat s)){alias_glTexCoord4f(s, 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1fv,(const GLfloat* v)){alias_glTexCoord4f(v[0], 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1i,(GLint s)){alias_glTexCoord4f((GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1iv,(const GLint* v)){alias_glTexCoord4f((GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1s,(GLshort s)){alias_glTexCoord4f((GLfloat)s, 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord1sv,(const GLshort* v)){alias_glTexCoord4f((GLfloat)v[0], 0.0f, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2d,(GLdouble s, GLdouble t)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2dv,(const GLdouble* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2fv,(const GLfloat* v)){alias_glTexCoord4f(v[0], v[1], 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2i,(GLint s, GLint t)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2iv,(const GLint* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2s,(GLshort s, GLshort t)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord2sv,(const GLshort* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3d,(GLdouble s, GLdouble t, GLdouble r)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3dv,(const GLdouble* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3f,(GLfloat s, GLfloat t, GLfloat r)){alias_glTexCoord4f(s, t, r, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3fv,(const GLfloat* v)){alias_glTexCoord4f(v[0], v[1], v[2], 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3i,(GLint s, GLint t, GLint r)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3iv,(const GLint* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3s,(GLshort s, GLshort t, GLshort r)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord3sv,(const GLshort* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4d,(GLdouble s, GLdouble t, GLdouble r, GLdouble q)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4dv,(const GLdouble* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4fv,(const GLfloat* v)){alias_glTexCoord4f(v[0], v[1], v[2], v[3]);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4i,(GLint s, GLint t, GLint r, GLint q)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4iv,(const GLint* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4s,(GLshort s, GLshort t, GLshort r, GLshort q)){alias_glTexCoord4f((GLfloat)s, (GLfloat)t, (GLfloat)r, (GLfloat)q);}
void alias_glTexCoord4f(GLfloat s, GLfloat t, GLfloat r, GLfloat q) __asm__("glTexCoord4f");
API(void,glTexCoord4sv,(const GLshort* v)){alias_glTexCoord4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void* pointer) __asm__("glTexCoordPointer");
API(void,glTexCoordPointerEXT,(GLint size, GLenum type, GLsizei stride, GLsizei count, const void* pointer)){alias_glTexCoordPointer(size, type, stride, pointer);}
void alias_glTexImage3D(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void* pixels) __asm__("glTexImage3D");
API(void,glTexImage3DEXT,(GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void* pixels)){alias_glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, pixels);}
void alias_glTexParameterIiv(GLenum target, GLenum pname, const GLint* params) __asm__("glTexParameterIiv");
API(void,glTexParameterIivEXT,(GLenum target, GLenum pname, const GLint* params)){alias_glTexParameterIiv(target, pname, params);}
void alias_glTexParameterIuiv(GLenum target, GLenum pname, const GLuint* params) __asm__("glTexParameterIuiv");
API(void,glTexParameterIuivEXT,(GLenum target, GLenum pname, const GLuint* params)){alias_glTexParameterIuiv(target, pname, params);}
void alias_glTexSubImage1D(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLenum type, const void* pixels) __asm__("glTexSubImage1D");
API(void,glTexSubImage1DEXT,(GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLenum type, const void* pixels)){alias_glTexSubImage1D(target, level, xoffset, width, format, type, pixels);}
void alias_glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* pixels) __asm__("glTexSubImage2D");
API(void,glTexSubImage2DEXT,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* pixels)){alias_glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);}
void alias_glTexSubImage3D(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void* pixels) __asm__("glTexSubImage3D");
API(void,glTexSubImage3DEXT,(GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void* pixels)){alias_glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels);}
void alias_glTransformFeedbackVaryings(GLuint program, GLsizei count, const GLchar* const* varyings, GLenum bufferMode) __asm__("glTransformFeedbackVaryings");
API(void,glTransformFeedbackVaryingsEXT,(GLuint program, GLsizei count, const GLchar* const* varyings, GLenum bufferMode)){alias_glTransformFeedbackVaryings(program, count, varyings, bufferMode);}
void alias_glTranslatef(GLfloat x, GLfloat y, GLfloat z) __asm__("glTranslatef");
API(void,glTranslated,(GLdouble x, GLdouble y, GLdouble z)){alias_glTranslatef((GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glUniform1f(GLint location, GLfloat v0) __asm__("glUniform1f");
API(void,glUniform1fARB,(GLint location, GLfloat v0)){alias_glUniform1f(location, v0);}
void alias_glUniform1fv(GLint location, GLsizei count, const GLfloat* value) __asm__("glUniform1fv");
API(void,glUniform1fvARB,(GLint location, GLsizei count, const GLfloat* value)){alias_glUniform1fv(location, count, value);}
void alias_glUniform1i(GLint location, GLint v0) __asm__("glUniform1i");
API(void,glUniform1iARB,(GLint location, GLint v0)){alias_glUniform1i(location, v0);}
void alias_glUniform1iv(GLint location, GLsizei count, const GLint* value) __asm__("glUniform1iv");
API(void,glUniform1ivARB,(GLint location, GLsizei count, const GLint* value)){alias_glUniform1iv(location, count, value);}
void alias_glUniform1ui(GLint location, GLuint v0) __asm__("glUniform1ui");
API(void,glUniform1uiEXT,(GLint location, GLuint v0)){alias_glUniform1ui(location, v0);}
void alias_glUniform1uiv(GLint location, GLsizei count, const GLuint* value) __asm__("glUniform1uiv");
API(void,glUniform1uivEXT,(GLint location, GLsizei count, const GLuint* value)){alias_glUniform1uiv(location, count, value);}
void alias_glUniform2f(GLint location, GLfloat v0, GLfloat v1) __asm__("glUniform2f");
API(void,glUniform2fARB,(GLint location, GLfloat v0, GLfloat v1)){alias_glUniform2f(location, v0, v1);}
void alias_glUniform2fv(GLint location, GLsizei count, const GLfloat* value) __asm__("glUniform2fv");
API(void,glUniform2fvARB,(GLint location, GLsizei count, const GLfloat* value)){alias_glUniform2fv(location, count, value);}
void alias_glUniform2i(GLint location, GLint v0, GLint v1) __asm__("glUniform2i");
API(void,glUniform2iARB,(GLint location, GLint v0, GLint v1)){alias_glUniform2i(location, v0, v1);}
void alias_glUniform2iv(GLint location, GLsizei count, const GLint* value) __asm__("glUniform2iv");
API(void,glUniform2ivARB,(GLint location, GLsizei count, const GLint* value)){alias_glUniform2iv(location, count, value);}
void alias_glUniform2ui(GLint location, GLuint v0, GLuint v1) __asm__("glUniform2ui");
API(void,glUniform2uiEXT,(GLint location, GLuint v0, GLuint v1)){alias_glUniform2ui(location, v0, v1);}
void alias_glUniform2uiv(GLint location, GLsizei count, const GLuint* value) __asm__("glUniform2uiv");
API(void,glUniform2uivEXT,(GLint location, GLsizei count, const GLuint* value)){alias_glUniform2uiv(location, count, value);}
void alias_glUniform3f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2) __asm__("glUniform3f");
API(void,glUniform3fARB,(GLint location, GLfloat v0, GLfloat v1, GLfloat v2)){alias_glUniform3f(location, v0, v1, v2);}
void alias_glUniform3fv(GLint location, GLsizei count, const GLfloat* value) __asm__("glUniform3fv");
API(void,glUniform3fvARB,(GLint location, GLsizei count, const GLfloat* value)){alias_glUniform3fv(location, count, value);}
void alias_glUniform3i(GLint location, GLint v0, GLint v1, GLint v2) __asm__("glUniform3i");
API(void,glUniform3iARB,(GLint location, GLint v0, GLint v1, GLint v2)){alias_glUniform3i(location, v0, v1, v2);}
void alias_glUniform3iv(GLint location, GLsizei count, const GLint* value) __asm__("glUniform3iv");
API(void,glUniform3ivARB,(GLint location, GLsizei count, const GLint* value)){alias_glUniform3iv(location, count, value);}
void alias_glUniform3ui(GLint location, GLuint v0, GLuint v1, GLuint v2) __asm__("glUniform3ui");
API(void,glUniform3uiEXT,(GLint location, GLuint v0, GLuint v1, GLuint v2)){alias_glUniform3ui(location, v0, v1, v2);}
void alias_glUniform3uiv(GLint location, GLsizei count, const GLuint* value) __asm__("glUniform3uiv");
API(void,glUniform3uivEXT,(GLint location, GLsizei count, const GLuint* value)){alias_glUniform3uiv(location, count, value);}
void alias_glUniform4f(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) __asm__("glUniform4f");
API(void,glUniform4fARB,(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)){alias_glUniform4f(location, v0, v1, v2, v3);}
void alias_glUniform4fv(GLint location, GLsizei count, const GLfloat* value) __asm__("glUniform4fv");
API(void,glUniform4fvARB,(GLint location, GLsizei count, const GLfloat* value)){alias_glUniform4fv(location, count, value);}
void alias_glUniform4i(GLint location, GLint v0, GLint v1, GLint v2, GLint v3) __asm__("glUniform4i");
API(void,glUniform4iARB,(GLint location, GLint v0, GLint v1, GLint v2, GLint v3)){alias_glUniform4i(location, v0, v1, v2, v3);}
void alias_glUniform4iv(GLint location, GLsizei count, const GLint* value) __asm__("glUniform4iv");
API(void,glUniform4ivARB,(GLint location, GLsizei count, const GLint* value)){alias_glUniform4iv(location, count, value);}
void alias_glUniform4ui(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3) __asm__("glUniform4ui");
API(void,glUniform4uiEXT,(GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3)){alias_glUniform4ui(location, v0, v1, v2, v3);}
void alias_glUniform4uiv(GLint location, GLsizei count, const GLuint* value) __asm__("glUniform4uiv");
API(void,glUniform4uivEXT,(GLint location, GLsizei count, const GLuint* value)){alias_glUniform4uiv(location, count, value);}
void alias_glUniformMatrix2fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value) __asm__("glUniformMatrix2fv");
API(void,glUniformMatrix2fvARB,(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)){alias_glUniformMatrix2fv(location, count, transpose, value);}
void alias_glUniformMatrix3fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value) __asm__("glUniformMatrix3fv");
API(void,glUniformMatrix3fvARB,(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)){alias_glUniformMatrix3fv(location, count, transpose, value);}
void alias_glUniformMatrix4fv(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value) __asm__("glUniformMatrix4fv");
API(void,glUniformMatrix4fvARB,(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)){alias_glUniformMatrix4fv(location, count, transpose, value);}
GLboolean alias_glUnmapBuffer(GLenum target) __asm__("glUnmapBuffer");
API(GLboolean,glUnmapBufferARB,(GLenum target)){return alias_glUnmapBuffer(target);}
void alias_glUseProgram(GLuint program) __asm__("glUseProgram");
API(void,glUseProgramObjectARB,(GLhandleARB programObj)){alias_glUseProgram(programObj);}
void alias_glValidateProgram(GLuint program) __asm__("glValidateProgram");
API(void,glValidateProgramARB,(GLhandleARB programObj)){alias_glValidateProgram(programObj);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2d,(GLdouble x, GLdouble y)){alias_glVertex4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2dv,(const GLdouble* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2fv,(const GLfloat* v)){alias_glVertex4f(v[0], v[1], 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2i,(GLint x, GLint y)){alias_glVertex4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2iv,(const GLint* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2s,(GLshort x, GLshort y)){alias_glVertex4f((GLfloat)x, (GLfloat)y, 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex2sv,(const GLshort* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], 0.0f, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3d,(GLdouble x, GLdouble y, GLdouble z)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3dv,(const GLdouble* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3i,(GLint x, GLint y, GLint z)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3iv,(const GLint* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3s,(GLshort x, GLshort y, GLshort z)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex3sv,(const GLshort* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], 1.0f);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4d,(GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4dv,(const GLdouble* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4fv,(const GLfloat* v)){alias_glVertex4f(v[0], v[1], v[2], v[3]);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4i,(GLint x, GLint y, GLint z, GLint w)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4iv,(const GLint* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4s,(GLshort x, GLshort y, GLshort z, GLshort w)){alias_glVertex4f((GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertex4f");
API(void,glVertex4sv,(const GLshort* v)){alias_glVertex4f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1d,(GLuint index, GLdouble x)){alias_glVertexAttrib1f(index, (GLfloat)x);}
void alias_glVertexAttrib1d(GLuint index, GLdouble x) __asm__("glVertexAttrib1d");
API(void,glVertexAttrib1dARB,(GLuint index, GLdouble x)){alias_glVertexAttrib1d(index, x);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1dv,(GLuint index, const GLdouble* v)){alias_glVertexAttrib1f(index, (GLfloat)v[0]);}
void alias_glVertexAttrib1dv(GLuint index, const GLdouble* v) __asm__("glVertexAttrib1dv");
API(void,glVertexAttrib1dvARB,(GLuint index, const GLdouble* v)){alias_glVertexAttrib1dv(index, v);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1fARB,(GLuint index, GLfloat x)){alias_glVertexAttrib1f(index, x);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1fv,(GLuint index, const GLfloat* v)){alias_glVertexAttrib1f(index, v[0]);}
void alias_glVertexAttrib1fv(GLuint index, const GLfloat* v) __asm__("glVertexAttrib1fv");
API(void,glVertexAttrib1fvARB,(GLuint index, const GLfloat* v)){alias_glVertexAttrib1fv(index, v);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1s,(GLuint index, GLshort x)){alias_glVertexAttrib1f(index, (GLfloat)x);}
void alias_glVertexAttrib1s(GLuint index, GLshort x) __asm__("glVertexAttrib1s");
API(void,glVertexAttrib1sARB,(GLuint index, GLshort x)){alias_glVertexAttrib1s(index, x);}
void alias_glVertexAttrib1f(GLuint index, GLfloat x) __asm__("glVertexAttrib1f");
API(void,glVertexAttrib1sv,(GLuint index, const GLshort* v)){alias_glVertexAttrib1f(index, (GLfloat)v[0]);}
void alias_glVertexAttrib1sv(GLuint index, const GLshort* v) __asm__("glVertexAttrib1sv");
API(void,glVertexAttrib1svARB,(GLuint index, const GLshort* v)){alias_glVertexAttrib1sv(index, v);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2d,(GLuint index, GLdouble x, GLdouble y)){alias_glVertexAttrib2f(index, (GLfloat)x, (GLfloat)y);}
void alias_glVertexAttrib2d(GLuint index, GLdouble x, GLdouble y) __asm__("glVertexAttrib2d");
API(void,glVertexAttrib2dARB,(GLuint index, GLdouble x, GLdouble y)){alias_glVertexAttrib2d(index, x, y);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2dv,(GLuint index, const GLdouble* v)){alias_glVertexAttrib2f(index, (GLfloat)v[0], (GLfloat)v[1]);}
void alias_glVertexAttrib2dv(GLuint index, const GLdouble* v) __asm__("glVertexAttrib2dv");
API(void,glVertexAttrib2dvARB,(GLuint index, const GLdouble* v)){alias_glVertexAttrib2dv(index, v);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2fARB,(GLuint index, GLfloat x, GLfloat y)){alias_glVertexAttrib2f(index, x, y);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2fv,(GLuint index, const GLfloat* v)){alias_glVertexAttrib2f(index, v[0], v[1]);}
void alias_glVertexAttrib2fv(GLuint index, const GLfloat* v) __asm__("glVertexAttrib2fv");
API(void,glVertexAttrib2fvARB,(GLuint index, const GLfloat* v)){alias_glVertexAttrib2fv(index, v);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2s,(GLuint index, GLshort x, GLshort y)){alias_glVertexAttrib2f(index, (GLfloat)x, (GLfloat)y);}
void alias_glVertexAttrib2s(GLuint index, GLshort x, GLshort y) __asm__("glVertexAttrib2s");
API(void,glVertexAttrib2sARB,(GLuint index, GLshort x, GLshort y)){alias_glVertexAttrib2s(index, x, y);}
void alias_glVertexAttrib2f(GLuint index, GLfloat x, GLfloat y) __asm__("glVertexAttrib2f");
API(void,glVertexAttrib2sv,(GLuint index, const GLshort* v)){alias_glVertexAttrib2f(index, (GLfloat)v[0], (GLfloat)v[1]);}
void alias_glVertexAttrib2sv(GLuint index, const GLshort* v) __asm__("glVertexAttrib2sv");
API(void,glVertexAttrib2svARB,(GLuint index, const GLshort* v)){alias_glVertexAttrib2sv(index, v);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3d,(GLuint index, GLdouble x, GLdouble y, GLdouble z)){alias_glVertexAttrib3f(index, (GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glVertexAttrib3d(GLuint index, GLdouble x, GLdouble y, GLdouble z) __asm__("glVertexAttrib3d");
API(void,glVertexAttrib3dARB,(GLuint index, GLdouble x, GLdouble y, GLdouble z)){alias_glVertexAttrib3d(index, x, y, z);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3dv,(GLuint index, const GLdouble* v)){alias_glVertexAttrib3f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glVertexAttrib3dv(GLuint index, const GLdouble* v) __asm__("glVertexAttrib3dv");
API(void,glVertexAttrib3dvARB,(GLuint index, const GLdouble* v)){alias_glVertexAttrib3dv(index, v);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3fARB,(GLuint index, GLfloat x, GLfloat y, GLfloat z)){alias_glVertexAttrib3f(index, x, y, z);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3fv,(GLuint index, const GLfloat* v)){alias_glVertexAttrib3f(index, v[0], v[1], v[2]);}
void alias_glVertexAttrib3fv(GLuint index, const GLfloat* v) __asm__("glVertexAttrib3fv");
API(void,glVertexAttrib3fvARB,(GLuint index, const GLfloat* v)){alias_glVertexAttrib3fv(index, v);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3s,(GLuint index, GLshort x, GLshort y, GLshort z)){alias_glVertexAttrib3f(index, (GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glVertexAttrib3s(GLuint index, GLshort x, GLshort y, GLshort z) __asm__("glVertexAttrib3s");
API(void,glVertexAttrib3sARB,(GLuint index, GLshort x, GLshort y, GLshort z)){alias_glVertexAttrib3s(index, x, y, z);}
void alias_glVertexAttrib3f(GLuint index, GLfloat x, GLfloat y, GLfloat z) __asm__("glVertexAttrib3f");
API(void,glVertexAttrib3sv,(GLuint index, const GLshort* v)){alias_glVertexAttrib3f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glVertexAttrib3sv(GLuint index, const GLshort* v) __asm__("glVertexAttrib3sv");
API(void,glVertexAttrib3svARB,(GLuint index, const GLshort* v)){alias_glVertexAttrib3sv(index, v);}
void alias_glVertexAttrib4Nbv(GLuint index, const GLbyte* v) __asm__("glVertexAttrib4Nbv");
API(void,glVertexAttrib4NbvARB,(GLuint index, const GLbyte* v)){alias_glVertexAttrib4Nbv(index, v);}
void alias_glVertexAttrib4Niv(GLuint index, const GLint* v) __asm__("glVertexAttrib4Niv");
API(void,glVertexAttrib4NivARB,(GLuint index, const GLint* v)){alias_glVertexAttrib4Niv(index, v);}
void alias_glVertexAttrib4Nsv(GLuint index, const GLshort* v) __asm__("glVertexAttrib4Nsv");
API(void,glVertexAttrib4NsvARB,(GLuint index, const GLshort* v)){alias_glVertexAttrib4Nsv(index, v);}
void alias_glVertexAttrib4Nub(GLuint index, GLubyte x, GLubyte y, GLubyte z, GLubyte w) __asm__("glVertexAttrib4Nub");
API(void,glVertexAttrib4NubARB,(GLuint index, GLubyte x, GLubyte y, GLubyte z, GLubyte w)){alias_glVertexAttrib4Nub(index, x, y, z, w);}
void alias_glVertexAttrib4Nubv(GLuint index, const GLubyte* v) __asm__("glVertexAttrib4Nubv");
API(void,glVertexAttrib4NubvARB,(GLuint index, const GLubyte* v)){alias_glVertexAttrib4Nubv(index, v);}
void alias_glVertexAttrib4Nuiv(GLuint index, const GLuint* v) __asm__("glVertexAttrib4Nuiv");
API(void,glVertexAttrib4NuivARB,(GLuint index, const GLuint* v)){alias_glVertexAttrib4Nuiv(index, v);}
void alias_glVertexAttrib4Nusv(GLuint index, const GLushort* v) __asm__("glVertexAttrib4Nusv");
API(void,glVertexAttrib4NusvARB,(GLuint index, const GLushort* v)){alias_glVertexAttrib4Nusv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4bv,(GLuint index, const GLbyte* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4bv(GLuint index, const GLbyte* v) __asm__("glVertexAttrib4bv");
API(void,glVertexAttrib4bvARB,(GLuint index, const GLbyte* v)){alias_glVertexAttrib4bv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4d,(GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glVertexAttrib4f(index, (GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glVertexAttrib4d(GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w) __asm__("glVertexAttrib4d");
API(void,glVertexAttrib4dARB,(GLuint index, GLdouble x, GLdouble y, GLdouble z, GLdouble w)){alias_glVertexAttrib4d(index, x, y, z, w);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4dv,(GLuint index, const GLdouble* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4dv(GLuint index, const GLdouble* v) __asm__("glVertexAttrib4dv");
API(void,glVertexAttrib4dvARB,(GLuint index, const GLdouble* v)){alias_glVertexAttrib4dv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4fARB,(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w)){alias_glVertexAttrib4f(index, x, y, z, w);}
void alias_glVertexAttrib4fv(GLuint index, const GLfloat* v) __asm__("glVertexAttrib4fv");
API(void,glVertexAttrib4fvARB,(GLuint index, const GLfloat* v)){alias_glVertexAttrib4fv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4iv,(GLuint index, const GLint* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4iv(GLuint index, const GLint* v) __asm__("glVertexAttrib4iv");
API(void,glVertexAttrib4ivARB,(GLuint index, const GLint* v)){alias_glVertexAttrib4iv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4s,(GLuint index, GLshort x, GLshort y, GLshort z, GLshort w)){alias_glVertexAttrib4f(index, (GLfloat)x, (GLfloat)y, (GLfloat)z, (GLfloat)w);}
void alias_glVertexAttrib4s(GLuint index, GLshort x, GLshort y, GLshort z, GLshort w) __asm__("glVertexAttrib4s");
API(void,glVertexAttrib4sARB,(GLuint index, GLshort x, GLshort y, GLshort z, GLshort w)){alias_glVertexAttrib4s(index, x, y, z, w);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4sv,(GLuint index, const GLshort* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4sv(GLuint index, const GLshort* v) __asm__("glVertexAttrib4sv");
API(void,glVertexAttrib4svARB,(GLuint index, const GLshort* v)){alias_glVertexAttrib4sv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4ubv,(GLuint index, const GLubyte* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4ubv(GLuint index, const GLubyte* v) __asm__("glVertexAttrib4ubv");
API(void,glVertexAttrib4ubvARB,(GLuint index, const GLubyte* v)){alias_glVertexAttrib4ubv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4uiv,(GLuint index, const GLuint* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4uiv(GLuint index, const GLuint* v) __asm__("glVertexAttrib4uiv");
API(void,glVertexAttrib4uivARB,(GLuint index, const GLuint* v)){alias_glVertexAttrib4uiv(index, v);}
void alias_glVertexAttrib4f(GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w) __asm__("glVertexAttrib4f");
API(void,glVertexAttrib4usv,(GLuint index, const GLushort* v)){alias_glVertexAttrib4f(index, (GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]);}
void alias_glVertexAttrib4usv(GLuint index, const GLushort* v) __asm__("glVertexAttrib4usv");
API(void,glVertexAttrib4usvARB,(GLuint index, const GLushort* v)){alias_glVertexAttrib4usv(index, v);}
void alias_glVertexAttribDivisor(GLuint index, GLuint divisor) __asm__("glVertexAttribDivisor");
API(void,glVertexAttribDivisorARB,(GLuint index, GLuint divisor)){alias_glVertexAttribDivisor(index, divisor);}
void alias_glVertexAttribDivisor(GLuint index, GLuint divisor) __asm__("glVertexAttribDivisor");
API(void,glVertexAttribDivisorEXT,(GLuint index, GLuint divisor)){alias_glVertexAttribDivisor(index, divisor);}
void alias_glVertexAttribI4i(GLuint index, GLint x, GLint y, GLint z, GLint w) __asm__("glVertexAttribI4i");
API(void,glVertexAttribI4iEXT,(GLuint index, GLint x, GLint y, GLint z, GLint w)){alias_glVertexAttribI4i(index, x, y, z, w);}
void alias_glVertexAttribI4iv(GLuint index, const GLint* v) __asm__("glVertexAttribI4iv");
API(void,glVertexAttribI4ivEXT,(GLuint index, const GLint* v)){alias_glVertexAttribI4iv(index, v);}
void alias_glVertexAttribI4ui(GLuint index, GLuint x, GLuint y, GLuint z, GLuint w) __asm__("glVertexAttribI4ui");
API(void,glVertexAttribI4uiEXT,(GLuint index, GLuint x, GLuint y, GLuint z, GLuint w)){alias_glVertexAttribI4ui(index, x, y, z, w);}
void alias_glVertexAttribI4uiv(GLuint index, const GLuint* v) __asm__("glVertexAttribI4uiv");
API(void,glVertexAttribI4uivEXT,(GLuint index, const GLuint* v)){alias_glVertexAttribI4uiv(index, v);}
void alias_glVertexAttribIPointer(GLuint index, GLint size, GLenum type, GLsizei stride, const void* pointer) __asm__("glVertexAttribIPointer");
API(void,glVertexAttribIPointerEXT,(GLuint index, GLint size, GLenum type, GLsizei stride, const void* pointer)){alias_glVertexAttribIPointer(index, size, type, stride, pointer);}
void alias_glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer) __asm__("glVertexAttribPointer");
API(void,glVertexAttribPointerARB,(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)){alias_glVertexAttribPointer(index, size, type, normalized, stride, pointer);}
void alias_glVertexPointer(GLint size, GLenum type, GLsizei stride, const void* pointer) __asm__("glVertexPointer");
API(void,glVertexPointerEXT,(GLint size, GLenum type, GLsizei stride, GLsizei count, const void* pointer)){alias_glVertexPointer(size, type, stride, pointer);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2d,(GLdouble x, GLdouble y)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, 0.0f);}
void alias_glWindowPos2d(GLdouble x, GLdouble y) __asm__("glWindowPos2d");
API(void,glWindowPos2dARB,(GLdouble x, GLdouble y)){alias_glWindowPos2d(x, y);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2dv,(const GLdouble* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], 0.0f);}
void alias_glWindowPos2dv(const GLdouble* v) __asm__("glWindowPos2dv");
API(void,glWindowPos2dvARB,(const GLdouble* v)){alias_glWindowPos2dv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2f,(GLfloat x, GLfloat y)){alias_glWindowPos3f(x, y, 0.0f);}
void alias_glWindowPos2f(GLfloat x, GLfloat y) __asm__("glWindowPos2f");
API(void,glWindowPos2fARB,(GLfloat x, GLfloat y)){alias_glWindowPos2f(x, y);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2fv,(const GLfloat* v)){alias_glWindowPos3f(v[0], v[1], 0.0f);}
void alias_glWindowPos2fv(const GLfloat* v) __asm__("glWindowPos2fv");
API(void,glWindowPos2fvARB,(const GLfloat* v)){alias_glWindowPos2fv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2i,(GLint x, GLint y)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, 0.0f);}
void alias_glWindowPos2i(GLint x, GLint y) __asm__("glWindowPos2i");
API(void,glWindowPos2iARB,(GLint x, GLint y)){alias_glWindowPos2i(x, y);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2iv,(const GLint* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], 0.0f);}
void alias_glWindowPos2iv(const GLint* v) __asm__("glWindowPos2iv");
API(void,glWindowPos2ivARB,(const GLint* v)){alias_glWindowPos2iv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2s,(GLshort x, GLshort y)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, 0.0f);}
void alias_glWindowPos2s(GLshort x, GLshort y) __asm__("glWindowPos2s");
API(void,glWindowPos2sARB,(GLshort x, GLshort y)){alias_glWindowPos2s(x, y);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos2sv,(const GLshort* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], 0.0f);}
void alias_glWindowPos2sv(const GLshort* v) __asm__("glWindowPos2sv");
API(void,glWindowPos2svARB,(const GLshort* v)){alias_glWindowPos2sv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3d,(GLdouble x, GLdouble y, GLdouble z)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glWindowPos3d(GLdouble x, GLdouble y, GLdouble z) __asm__("glWindowPos3d");
API(void,glWindowPos3dARB,(GLdouble x, GLdouble y, GLdouble z)){alias_glWindowPos3d(x, y, z);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3dv,(const GLdouble* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glWindowPos3dv(const GLdouble* v) __asm__("glWindowPos3dv");
API(void,glWindowPos3dvARB,(const GLdouble* v)){alias_glWindowPos3dv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3fARB,(GLfloat x, GLfloat y, GLfloat z)){alias_glWindowPos3f(x, y, z);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3fv,(const GLfloat* v)){alias_glWindowPos3f(v[0], v[1], v[2]);}
void alias_glWindowPos3fv(const GLfloat* v) __asm__("glWindowPos3fv");
API(void,glWindowPos3fvARB,(const GLfloat* v)){alias_glWindowPos3fv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3i,(GLint x, GLint y, GLint z)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glWindowPos3i(GLint x, GLint y, GLint z) __asm__("glWindowPos3i");
API(void,glWindowPos3iARB,(GLint x, GLint y, GLint z)){alias_glWindowPos3i(x, y, z);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3iv,(const GLint* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glWindowPos3iv(const GLint* v) __asm__("glWindowPos3iv");
API(void,glWindowPos3ivARB,(const GLint* v)){alias_glWindowPos3iv(v);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3s,(GLshort x, GLshort y, GLshort z)){alias_glWindowPos3f((GLfloat)x, (GLfloat)y, (GLfloat)z);}
void alias_glWindowPos3s(GLshort x, GLshort y, GLshort z) __asm__("glWindowPos3s");
API(void,glWindowPos3sARB,(GLshort x, GLshort y, GLshort z)){alias_glWindowPos3s(x, y, z);}
void alias_glWindowPos3f(GLfloat x, GLfloat y, GLfloat z) __asm__("glWindowPos3f");
API(void,glWindowPos3sv,(const GLshort* v)){alias_glWindowPos3f((GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2]);}
void alias_glWindowPos3sv(const GLshort* v) __asm__("glWindowPos3sv");
API(void,glWindowPos3svARB,(const GLshort* v)){alias_glWindowPos3sv(v);}
void alias_glLoadTransposeMatrixf(const GLfloat* m) __asm__("glLoadTransposeMatrixf");
API(void,glLoadTransposeMatrixfARB,(const GLfloat* m)){alias_glLoadTransposeMatrixf(m);}
void alias_glLoadTransposeMatrixd(const GLdouble* m) __asm__("glLoadTransposeMatrixd");
API(void,glLoadTransposeMatrixdARB,(const GLdouble* m)){alias_glLoadTransposeMatrixd(m);}
void alias_glMultTransposeMatrixf(const GLfloat* m) __asm__("glMultTransposeMatrixf");
API(void,glMultTransposeMatrixfARB,(const GLfloat* m)){alias_glMultTransposeMatrixf(m);}
void alias_glMultTransposeMatrixd(const GLdouble* m) __asm__("glMultTransposeMatrixd");
API(void,glMultTransposeMatrixdARB,(const GLdouble* m)){alias_glMultTransposeMatrixd(m);}
