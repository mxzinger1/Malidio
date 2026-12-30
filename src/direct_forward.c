/* Generated from the Khronos OpenGL registry by tools/generate_forward.py. */
#include "direct_api.h"
API(void,glBeginTransformFeedback,(GLenum primitiveMode)){
    if(!gd_api_state_change()){return;}
    glBeginTransformFeedback(primitiveMode);
}
API(void,glBindAttribLocation,(GLuint program,GLuint index,const GLchar *name)){
    if(!gd_api_state_change()){return;}
    glBindAttribLocation(program,index,name);
}
API(void,glBindSampler,(GLuint unit,GLuint sampler)){
    if(!gd_api_state_change()){return;}
    glBindSampler(unit,sampler);
}
API(void,glBindTransformFeedback,(GLenum target,GLuint id)){
    if(!gd_api_state_change()){return;}
    glBindTransformFeedback(target,id);
}
API(void,glBlendColor,(GLfloat red,GLfloat green,GLfloat blue,GLfloat alpha)){
    if(!gd_api_state_change()){return;}
    glBlendColor(red,green,blue,alpha);
}
API(void,glBlendEquationSeparate,(GLenum modeRGB,GLenum modeAlpha)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendEqKnown=false;
    glBlendEquationSeparate(modeRGB,modeAlpha);
}
API(void,glBlendEquationSeparatei,(GLuint buf,GLenum modeRGB,GLenum modeAlpha)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendEqKnown=false;
    glBlendEquationSeparatei(buf,modeRGB,modeAlpha);
}
API(void,glBlendEquationi,(GLuint buf,GLenum mode)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendEqKnown=false;
    glBlendEquationi(buf,mode);
}
API(void,glBlendFuncSeparate,(GLenum sfactorRGB,GLenum dfactorRGB,GLenum sfactorAlpha,GLenum dfactorAlpha)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendFuncKnown=false;
    glBlendFuncSeparate(sfactorRGB,dfactorRGB,sfactorAlpha,dfactorAlpha);
}
API(void,glBlendFuncSeparatei,(GLuint buf,GLenum srcRGB,GLenum dstRGB,GLenum srcAlpha,GLenum dstAlpha)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendFuncKnown=false;
    glBlendFuncSeparatei(buf,srcRGB,dstRGB,srcAlpha,dstAlpha);
}
API(void,glBlendFunci,(GLuint buf,GLenum src,GLenum dst)){
    if(!gd_api_state_change()){return;}
    currentRenderer->blendFuncKnown=false;
    glBlendFunci(buf,src,dst);
}
API(GLenum,glCheckFramebufferStatus,(GLenum target)){
    if(!gd_api_state_change()){return 0;}
    return gd_check_framebuffer_status(target);
}
API(void,glClearBufferfi,(GLenum buffer,GLint drawbuffer,GLfloat depth,GLint stencil)){
    if(!gd_api_state_change()){return;}
    if(GLRenderer_shouldDraw(currentRenderer)) glClearBufferfi(buffer,drawbuffer,depth,stencil);
}
API(void,glClearBufferfv,(GLenum buffer,GLint drawbuffer,const GLfloat *value)){
    if(!gd_api_state_change()){return;}
    if(GLRenderer_shouldDraw(currentRenderer)) glClearBufferfv(buffer,drawbuffer,value);
}
API(void,glClearBufferiv,(GLenum buffer,GLint drawbuffer,const GLint *value)){
    if(!gd_api_state_change()){return;}
    if(GLRenderer_shouldDraw(currentRenderer)) glClearBufferiv(buffer,drawbuffer,value);
}
API(void,glClearBufferuiv,(GLenum buffer,GLint drawbuffer,const GLuint *value)){
    if(!gd_api_state_change()){return;}
    if(GLRenderer_shouldDraw(currentRenderer)) glClearBufferuiv(buffer,drawbuffer,value);
}
API(void,glClearDepthf,(GLfloat d)){
    if(!gd_api_state_change()){return;}
    currentRenderer->clearDepthKnown=false;
    glClearDepthf(d);
}
API(void,glClearStencil,(GLint s)){
    if(!gd_api_state_change()){return;}
    glClearStencil(s);
}
API(GLenum,glClientWaitSync,(GLsync sync,GLbitfield flags,GLuint64 timeout)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change()){return 0;}
    return glClientWaitSync(sync,flags,timeout);
}
API(void,glColorMaski,(GLuint index,GLboolean r,GLboolean g,GLboolean b,GLboolean a)){
    if(!gd_api_state_change()){return;}
    glColorMaski(index,r,g,b,a);
}
API(void,glCompressedTexImage3D,(GLenum target,GLint level,GLenum internalformat,GLsizei width,GLsizei height,GLsizei depth,GLint border,GLsizei imageSize,const void *data)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();
    gd_compressed_image_3d(target,level,internalformat,width,height,depth,border,imageSize,data);
}
API(void,glCompressedTexSubImage3D,(GLenum target,GLint level,GLint xoffset,GLint yoffset,GLint zoffset,GLsizei width,GLsizei height,GLsizei depth,GLenum format,GLsizei imageSize,const void *data)){
    if(!gd_api_state_change())return;
    gd_compressed_subimage_3d(target,level,xoffset,yoffset,zoffset,width,height,depth,format,imageSize,data);
}
API(void,glCopyBufferSubData,(GLenum readTarget,GLenum writeTarget,GLintptr readOffset,GLintptr writeOffset,GLsizeiptr size)){
    if(!gd_api_state_change()){return;}
    glCopyBufferSubData(readTarget,writeTarget,readOffset,writeOffset,size);
}
API(void,glCopyTexImage2D,(GLenum target,GLint level,GLenum internalformat,GLint x,GLint y,GLsizei width,GLsizei height,GLint border)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    if(gd_context_direct_height(GL_READ_FRAMEBUFFER)&&!gd_glx_require_unflipped("copy-texture"))return;
    glCopyTexImage2D(target,level,internalformat,x,y,width,height,border);
}
API(void,glCopyTexSubImage2D,(GLenum target,GLint level,GLint xoffset,GLint yoffset,GLint x,GLint y,GLsizei width,GLsizei height)){
    if(!gd_api_state_change()){return;}
    if(gd_context_direct_height(GL_READ_FRAMEBUFFER)&&!gd_glx_require_unflipped("copy-texture"))return;
    glCopyTexSubImage2D(target,level,xoffset,yoffset,x,y,width,height);
}
API(void,glCopyTexSubImage3D,(GLenum target,GLint level,GLint xoffset,GLint yoffset,GLint zoffset,GLint x,GLint y,GLsizei width,GLsizei height)){
    if(!gd_api_state_change()){return;}
    if(gd_context_direct_height(GL_READ_FRAMEBUFFER)&&!gd_glx_require_unflipped("copy-texture"))return;
    glCopyTexSubImage3D(target,level,xoffset,yoffset,zoffset,x,y,width,height);
}
API(void,glDeleteQueries,(GLsizei n,const GLuint *ids)){
    if(!gd_api_state_change()){return;}
    if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(GLsizei i=0;i<n;i++) {
        GDNamedQuery* query=SparseArray_get(&currentRenderer->namedQueries,ids[i]);
        if(query){free(query);SparseArray_remove(&currentRenderer->namedQueries,ids[i]);}
    }
    glDeleteQueries(n,ids);
}
API(void,glDeleteRenderbuffers,(GLsizei n,const GLuint *renderbuffers)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    glDeleteRenderbuffers(n,renderbuffers);
}
API(void,glDeleteSamplers,(GLsizei count,const GLuint *samplers)){
    if(!gd_api_state_change()){return;}
    glDeleteSamplers(count,samplers);
}
API(void,glDeleteSync,(GLsync sync)){
    if(!gd_api_state_change()){return;}
    glDeleteSync(sync);
}
API(void,glDeleteTransformFeedbacks,(GLsizei n,const GLuint *ids)){
    if(!gd_api_state_change()){return;}
    glDeleteTransformFeedbacks(n,ids);
}
API(void,glDepthRangef,(GLfloat n,GLfloat f)){
    if(!gd_api_state_change()){return;}
    currentRenderer->depthRangeKnown=false;
    glDepthRangef(n,f);
}
API(void,glDisablei,(GLenum target,GLuint index)){
    if(!gd_api_state_change()){return;}
    glDisablei(target,index);
}
API(void,glEnablei,(GLenum target,GLuint index)){
    if(!gd_api_state_change()){return;}
    glEnablei(target,index);
}
API(void,glEndTransformFeedback,(void)){
    if(!gd_api_state_change()){return;}
    glEndTransformFeedback();
}
API(GLsync,glFenceSync,(GLenum condition,GLbitfield flags)){
    if(!gd_api_state_change()){return 0;}
    return glFenceSync(condition,flags);
}
API(void,glFlushMappedBufferRange,(GLenum target,GLintptr offset,GLsizeiptr length)){
    if(!gd_api_state_change()){return;}
    glFlushMappedBufferRange(target,offset,length);
}
API(void,glFramebufferRenderbuffer,(GLenum target,GLenum attachment,GLenum renderbuffertarget,GLuint renderbuffer)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    glFramebufferRenderbuffer(target,attachment,renderbuffertarget,renderbuffer);
}
API(void,glGenQueries,(GLsizei n,GLuint *ids)){
    if(!gd_api_state_change()){return;}
    if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    glGenQueries(n,ids);
    for(GLsizei i=0;i<n;i++)if(ids[i]) {
        GDNamedQuery* query=calloc(1,sizeof(*query));
        if(!query){gd_api_error(GL_OUT_OF_MEMORY);continue;}
        SparseArray_put(&currentRenderer->namedQueries,ids[i],query);
    }
}
API(void,glGenRenderbuffers,(GLsizei n,GLuint *renderbuffers)){
    if(!gd_api_state_change()){return;}
    glGenRenderbuffers(n,renderbuffers);
}
API(void,glGenSamplers,(GLsizei count,GLuint *samplers)){
    if(!gd_api_state_change()){return;}
    glGenSamplers(count,samplers);
}
API(void,glGenTransformFeedbacks,(GLsizei n,GLuint *ids)){
    if(!gd_api_state_change()){return;}
    glGenTransformFeedbacks(n,ids);
}
API(void,glGetActiveAttrib,(GLuint program,GLuint index,GLsizei bufSize,GLsizei *length,GLint *size,GLenum *type,GLchar *name)){
    if(!gd_api_state_change()){return;}
    glGetActiveAttrib(program,index,bufSize,length,size,type,name);
}
API(void,glGetActiveUniform,(GLuint program,GLuint index,GLsizei bufSize,GLsizei *length,GLint *size,GLenum *type,GLchar *name)){
    if(!gd_api_state_change()){return;}
    glGetActiveUniform(program,index,bufSize,length,size,type,name);
}
API(void,glGetActiveUniformBlockName,(GLuint program,GLuint uniformBlockIndex,GLsizei bufSize,GLsizei *length,GLchar *uniformBlockName)){
    if(!gd_api_state_change()){return;}
    glGetActiveUniformBlockName(program,uniformBlockIndex,bufSize,length,uniformBlockName);
}
API(void,glGetActiveUniformBlockiv,(GLuint program,GLuint uniformBlockIndex,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetActiveUniformBlockiv(program,uniformBlockIndex,pname,params);
}
API(void,glGetActiveUniformsiv,(GLuint program,GLsizei uniformCount,const GLuint *uniformIndices,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetActiveUniformsiv(program,uniformCount,uniformIndices,pname,params);
}
API(GLint,glGetAttribLocation,(GLuint program,const GLchar *name)){
    if(!gd_api_state_change()){return 0;}
    return glGetAttribLocation(program,name);
}
API(void,glGetBooleani_v,(GLenum target,GLuint index,GLboolean *data)){
    if(!gd_api_state_change()){return;}
    glGetBooleani_v(target,index,data);
}
API(void,glGetBufferParameteri64v,(GLenum target,GLenum pname,GLint64 *params)){
    if(!gd_api_state_change()){return;}
    GLRenderer_restoreImmediateState(currentRenderer);
    glGetBufferParameteri64v(target,pname,params);
}
API(void,glGetBufferParameteriv,(GLenum target,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    GLRenderer_restoreImmediateState(currentRenderer);
    glGetBufferParameteriv(target,pname,params);
}
API(void,glGetBufferPointerv,(GLenum target,GLenum pname,void **params)){
    if(!gd_api_state_change()){return;}
    GLRenderer_restoreImmediateState(currentRenderer);
    glGetBufferPointerv(target,pname,params);
}
API(void,glGetInteger64i_v,(GLenum target,GLuint index,GLint64 *data)){
    if(!gd_api_state_change()){return;}
    glGetInteger64i_v(target,index,data);
}
API(void,glGetIntegeri_v,(GLenum target,GLuint index,GLint *data)){
    if(!gd_api_state_change()){return;}
    GLenum textureTarget=GL_NONE;
    switch(target) {
    case GL_TEXTURE_BINDING_1D:textureTarget=GL_TEXTURE_1D;break;
    case GL_TEXTURE_BINDING_2D:textureTarget=GL_TEXTURE_2D;break;
    case GL_TEXTURE_BINDING_3D:textureTarget=GL_TEXTURE_3D;break;
    case GL_TEXTURE_BINDING_RECTANGLE:textureTarget=GL_TEXTURE_RECTANGLE;break;
    case GL_TEXTURE_BINDING_CUBE_MAP:textureTarget=GL_TEXTURE_CUBE_MAP;break;
    case GL_TEXTURE_BINDING_1D_ARRAY:textureTarget=GL_TEXTURE_1D_ARRAY;break;
    case GL_TEXTURE_BINDING_2D_ARRAY:textureTarget=GL_TEXTURE_2D_ARRAY;break;
    case GL_TEXTURE_BINDING_CUBE_MAP_ARRAY:textureTarget=GL_TEXTURE_CUBE_MAP_ARRAY;break;
    case GL_TEXTURE_BINDING_BUFFER:textureTarget=GL_TEXTURE_BUFFER;break;
    case GL_TEXTURE_BINDING_2D_MULTISAMPLE:textureTarget=GL_TEXTURE_2D_MULTISAMPLE;break;
    case GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY:textureTarget=GL_TEXTURE_2D_MULTISAMPLE_ARRAY;break;
    }
    if(textureTarget!=GL_NONE) {
        if(index>=(GLuint)currentRenderer->textureUnitCount){gd_api_error(GL_INVALID_VALUE);return;}
        GLTexture* t=currentRenderer->clientState.texture[index][indexOfGLTarget(textureTarget)];
        *data=t?t->name:0;return;
    }
    glGetIntegeri_v(target,index,data);
}
API(void,glGetMultisamplefv,(GLenum pname,GLuint index,GLfloat *val)){
    if(!gd_api_state_change()){return;}
    glGetMultisamplefv(pname,index,val);
}
API(void,glGetRenderbufferParameteriv,(GLenum target,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetRenderbufferParameteriv(target,pname,params);
}
API(void,glGetSamplerParameterfv,(GLuint sampler,GLenum pname,GLfloat *params)){
    if(!gd_api_state_change()){return;}
    glGetSamplerParameterfv(sampler,pname,params);
}
API(void,glGetSamplerParameteriv,(GLuint sampler,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetSamplerParameteriv(sampler,pname,params);
}
API(void,glGetShaderPrecisionFormat,(GLenum shadertype,GLenum precisiontype,GLint *range,GLint *precision)){
    if(!gd_api_state_change()){return;}
    glGetShaderPrecisionFormat(shadertype,precisiontype,range,precision);
}
API(void,glGetSynciv,(GLsync sync,GLenum pname,GLsizei count,GLsizei *length,GLint *values)){
    if(!gd_api_state_change()){return;}
    glGetSynciv(sync,pname,count,length,values);
}
API(void,glGetTexParameterIiv,(GLenum target,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetTexParameterIiv(target,pname,params);
}
API(void,glGetTexParameterIuiv,(GLenum target,GLenum pname,GLuint *params)){
    if(!gd_api_state_change()){return;}
    glGetTexParameterIuiv(target,pname,params);
}
API(void,glGetTransformFeedbackVarying,(GLuint program,GLuint index,GLsizei bufSize,GLsizei *length,GLsizei *size,GLenum *type,GLchar *name)){
    if(!gd_api_state_change()){return;}
    glGetTransformFeedbackVarying(program,index,bufSize,length,size,type,name);
}
API(GLuint,glGetUniformBlockIndex,(GLuint program,const GLchar *uniformBlockName)){
    if(!gd_api_state_change()){return 0;}
    return glGetUniformBlockIndex(program,uniformBlockName);
}
API(void,glGetUniformIndices,(GLuint program,GLsizei uniformCount,const GLchar *const*uniformNames,GLuint *uniformIndices)){
    if(!gd_api_state_change()){return;}
    glGetUniformIndices(program,uniformCount,uniformNames,uniformIndices);
}
API(void,glGetUniformfv,(GLuint program,GLint location,GLfloat *params)){
    if(!gd_api_state_change()){return;}
    glGetUniformfv(program,location,params);
}
API(void,glGetUniformiv,(GLuint program,GLint location,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetUniformiv(program,location,params);
}
API(void,glGetUniformuiv,(GLuint program,GLint location,GLuint *params)){
    if(!gd_api_state_change()){return;}
    glGetUniformuiv(program,location,params);
}
API(void,glGetVertexAttribIiv,(GLuint index,GLenum pname,GLint *params)){
    if(!gd_api_state_change()){return;}
    glGetVertexAttribIiv(index,pname,params);
}
API(void,glGetVertexAttribIuiv,(GLuint index,GLenum pname,GLuint *params)){
    if(!gd_api_state_change()){return;}
    glGetVertexAttribIuiv(index,pname,params);
}
API(void,glGetVertexAttribPointerv,(GLuint index,GLenum pname,void **pointer)){
    if(!gd_api_state_change()){return;}
    glGetVertexAttribPointerv(index,pname,pointer);
}
API(void,glHint,(GLenum target,GLenum mode)){
    if(!gd_api_state_change()){return;}
    if(mode!=GL_NICEST&&mode!=GL_FASTEST&&mode!=GL_DONT_CARE){gd_api_error(GL_INVALID_ENUM);return;}
    switch(target){
    case GL_FOG_HINT:
    case GL_LINE_SMOOTH_HINT:
    case GL_PERSPECTIVE_CORRECTION_HINT:
    case GL_POINT_SMOOTH_HINT:
    case GL_POLYGON_SMOOTH_HINT:
    case GL_TEXTURE_COMPRESSION_HINT:
        return;
    default:
        glHint(target,mode);
        return;
    }
}
API(GLboolean,glIsEnabledi,(GLenum target,GLuint index)){
    if(!gd_api_state_change()){return 0;}
    return glIsEnabledi(target,index);
}
API(GLboolean,glIsFramebuffer,(GLuint framebuffer)){
    if(!gd_api_state_change()){return 0;}
    return glIsFramebuffer(framebuffer);
}
API(GLboolean,glIsProgram,(GLuint program)){
    if(!gd_api_state_change()){return 0;}
    return glIsProgram(program);
}
API(GLboolean,glIsQuery,(GLuint id)){
    if(!gd_api_state_change()){return 0;}
    GDNamedQuery* query=SparseArray_get(&currentRenderer->namedQueries,id);
    return query&&query->target ? GL_TRUE : glIsQuery(id);
}
API(GLboolean,glIsRenderbuffer,(GLuint renderbuffer)){
    if(!gd_api_state_change()){return 0;}
    return glIsRenderbuffer(renderbuffer);
}
API(GLboolean,glIsSampler,(GLuint sampler)){
    if(!gd_api_state_change()){return 0;}
    return glIsSampler(sampler);
}
API(GLboolean,glIsShader,(GLuint shader)){
    if(!gd_api_state_change()){return 0;}
    return glIsShader(shader);
}
API(GLboolean,glIsSync,(GLsync sync)){
    if(!gd_api_state_change()){return 0;}
    return glIsSync(sync);
}
API(GLboolean,glIsTransformFeedback,(GLuint id)){
    if(!gd_api_state_change()){return 0;}
    return glIsTransformFeedback(id);
}
API(GLboolean,glIsVertexArray,(GLuint array)){
    if(!gd_api_state_change()){return 0;}
    return glIsVertexArray(array);
}
API(void *,glMapBufferRange,(GLenum target,GLintptr offset,GLsizeiptr length,GLbitfield access)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change()){return 0;}
    GLRenderer_restoreImmediateState(currentRenderer);
    return glMapBufferRange(target,offset,length,access);
}
API(void,glMinSampleShading,(GLfloat value)){
    if(!gd_api_state_change()){return;}
    glMinSampleShading(value);
}
API(void,glPauseTransformFeedback,(void)){
    if(!gd_api_state_change()){return;}
    glPauseTransformFeedback();
}
API(void,glPolygonOffset,(GLfloat factor,GLfloat units)){
    if(!gd_api_state_change()){return;}
    glPolygonOffset(factor,units);
}
API(void,glReleaseShaderCompiler,(void)){
    if(!gd_api_state_change()){return;}
    glReleaseShaderCompiler();
}
API(void,glRenderbufferStorageMultisample,(GLenum target,GLsizei samples,GLenum internalformat,GLsizei width,GLsizei height)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    glRenderbufferStorageMultisample(target,samples,internalformat,width,height);
}
API(void,glResumeTransformFeedback,(void)){
    if(!gd_api_state_change()){return;}
    glResumeTransformFeedback();
}
API(void,glSampleCoverage,(GLfloat value,GLboolean invert)){
    if(!gd_api_state_change()){return;}
    glSampleCoverage(value,invert);
}
API(void,glSampleMaski,(GLuint maskNumber,GLbitfield mask)){
    if(!gd_api_state_change()){return;}
    glSampleMaski(maskNumber,mask);
}
API(void,glSamplerParameterIiv,(GLuint sampler,GLenum pname,const GLint *param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameterIiv(sampler,pname,param);
}
API(void,glSamplerParameterIuiv,(GLuint sampler,GLenum pname,const GLuint *param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameterIuiv(sampler,pname,param);
}
API(void,glSamplerParameterf,(GLuint sampler,GLenum pname,GLfloat param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameterf(sampler,pname,param);
}
API(void,glSamplerParameterfv,(GLuint sampler,GLenum pname,const GLfloat *param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameterfv(sampler,pname,param);
}
API(void,glSamplerParameteri,(GLuint sampler,GLenum pname,GLint param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameteri(sampler,pname,param);
}
API(void,glSamplerParameteriv,(GLuint sampler,GLenum pname,const GLint *param)){
    if(!gd_api_state_change()){return;}
    glSamplerParameteriv(sampler,pname,param);
}
API(void,glStencilFunc,(GLenum func,GLint ref,GLuint mask)){
    if(!gd_api_state_change()){return;}
    glStencilFunc(func,ref,mask);
}
API(void,glStencilFuncSeparate,(GLenum face,GLenum func,GLint ref,GLuint mask)){
    if(!gd_api_state_change()){return;}
    glStencilFuncSeparate(face,func,ref,mask);
}
API(void,glStencilMask,(GLuint mask)){
    if(!gd_api_state_change()){return;}
    glStencilMask(mask);
}
API(void,glStencilMaskSeparate,(GLenum face,GLuint mask)){
    if(!gd_api_state_change()){return;}
    glStencilMaskSeparate(face,mask);
}
API(void,glStencilOp,(GLenum fail,GLenum zfail,GLenum zpass)){
    if(!gd_api_state_change()){return;}
    glStencilOp(fail,zfail,zpass);
}
API(void,glStencilOpSeparate,(GLenum face,GLenum sfail,GLenum dpfail,GLenum dppass)){
    if(!gd_api_state_change()){return;}
    glStencilOpSeparate(face,sfail,dpfail,dppass);
}
API(void,glTexBuffer,(GLenum target,GLenum internalformat,GLuint buffer)){
    if(!gd_api_state_change()){return;}
    glTexBuffer(target,internalformat,buffer);
    if(currentRenderer->profile.enabled && currentRenderer->atlasBufferDumps<16) {
        currentRenderer->atlasBufferDumps++;
        GLBuffer* b=SparseArray_get(currentRenderer->clientState.buffers,buffer);
        println("GladioAtlasBuffer texture=%u format=0x%x buffer=%u bytes=%d",GLTexture_getBindingId(target),internalformat,buffer,b?b->size:-1);
    }
}
API(void,glTexBufferRange,(GLenum target,GLenum internalformat,GLuint buffer,GLintptr offset,GLsizeiptr size)){
    if(!gd_api_state_change()){return;}
    glTexBufferRange(target,internalformat,buffer,offset,size);
}
API(void,glTexParameterIiv,(GLenum target,GLenum pname,const GLint *params)){
    if(!gd_api_state_change()){return;}
    glTexParameterIiv(target,pname,params);
}
API(void,glTexParameterIuiv,(GLenum target,GLenum pname,const GLuint *params)){
    if(!gd_api_state_change()){return;}
    glTexParameterIuiv(target,pname,params);
}
API(void,glTexStorage2DMultisample,(GLenum target,GLsizei samples,GLenum internalformat,GLsizei width,GLsizei height,GLboolean fixedsamplelocations)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    glTexStorage2DMultisample(target,samples,internalformat,width,height,fixedsamplelocations);
}
API(void,glTexStorage3D,(GLenum target,GLsizei levels,GLenum internalformat,GLsizei width,GLsizei height,GLsizei depth)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();
    gd_texture_storage_3d(target,levels,internalformat,width,height,depth);
}
API(void,glTexStorage3DMultisample,(GLenum target,GLsizei samples,GLenum internalformat,GLsizei width,GLsizei height,GLsizei depth,GLboolean fixedsamplelocations)){
    if(!gd_api_state_change()){return;}
    gd_invalidate_resolve_metadata();
    glTexStorage3DMultisample(target,samples,internalformat,width,height,depth,fixedsamplelocations);
}
API(void,glTransformFeedbackVaryings,(GLuint program,GLsizei count,const GLchar *const*varyings,GLenum bufferMode)){
    if(!gd_api_state_change()){return;}
    glTransformFeedbackVaryings(program,count,varyings,bufferMode);
}
API(void,glUniform1f,(GLint location,GLfloat v0)){
    if(!gd_api_state_change()){return;}
    glUniform1f(location,v0);
}
API(void,glUniform1fv,(GLint location,GLsizei count,const GLfloat *value)){
    if(!gd_api_state_change()){return;}
    glUniform1fv(location,count,value);
}
API(void,glUniform1iv,(GLint location,GLsizei count,const GLint *value)){
    if(!gd_api_state_change()){return;}
    glUniform1iv(location,count,value);
}
API(void,glUniform1ui,(GLint location,GLuint v0)){
    if(!gd_api_state_change()){return;}
    glUniform1ui(location,v0);
}
API(void,glUniform1uiv,(GLint location,GLsizei count,const GLuint *value)){
    if(!gd_api_state_change()){return;}
    glUniform1uiv(location,count,value);
}
API(void,glUniform2f,(GLint location,GLfloat v0,GLfloat v1)){
    if(!gd_api_state_change()){return;}
    glUniform2f(location,v0,v1);
}
API(void,glUniform2fv,(GLint location,GLsizei count,const GLfloat *value)){
    if(!gd_api_state_change()){return;}
    glUniform2fv(location,count,value);
}
API(void,glUniform2i,(GLint location,GLint v0,GLint v1)){
    if(!gd_api_state_change()){return;}
    glUniform2i(location,v0,v1);
}
API(void,glUniform2iv,(GLint location,GLsizei count,const GLint *value)){
    if(!gd_api_state_change()){return;}
    glUniform2iv(location,count,value);
}
API(void,glUniform2ui,(GLint location,GLuint v0,GLuint v1)){
    if(!gd_api_state_change()){return;}
    glUniform2ui(location,v0,v1);
}
API(void,glUniform2uiv,(GLint location,GLsizei count,const GLuint *value)){
    if(!gd_api_state_change()){return;}
    glUniform2uiv(location,count,value);
}
API(void,glUniform3f,(GLint location,GLfloat v0,GLfloat v1,GLfloat v2)){
    if(!gd_api_state_change()){return;}
    glUniform3f(location,v0,v1,v2);
}
API(void,glUniform3fv,(GLint location,GLsizei count,const GLfloat *value)){
    if(!gd_api_state_change()){return;}
    glUniform3fv(location,count,value);
}
API(void,glUniform3i,(GLint location,GLint v0,GLint v1,GLint v2)){
    if(!gd_api_state_change()){return;}
    glUniform3i(location,v0,v1,v2);
}
API(void,glUniform3iv,(GLint location,GLsizei count,const GLint *value)){
    if(!gd_api_state_change()){return;}
    glUniform3iv(location,count,value);
}
API(void,glUniform3ui,(GLint location,GLuint v0,GLuint v1,GLuint v2)){
    if(!gd_api_state_change()){return;}
    glUniform3ui(location,v0,v1,v2);
}
API(void,glUniform3uiv,(GLint location,GLsizei count,const GLuint *value)){
    if(!gd_api_state_change()){return;}
    glUniform3uiv(location,count,value);
}
API(void,glUniform4fv,(GLint location,GLsizei count,const GLfloat *value)){
    if(!gd_api_state_change()){return;}
    glUniform4fv(location,count,value);
}
API(void,glUniform4i,(GLint location,GLint v0,GLint v1,GLint v2,GLint v3)){
    if(!gd_api_state_change()){return;}
    glUniform4i(location,v0,v1,v2,v3);
}
API(void,glUniform4iv,(GLint location,GLsizei count,const GLint *value)){
    if(!gd_api_state_change()){return;}
    glUniform4iv(location,count,value);
}
API(void,glUniform4ui,(GLint location,GLuint v0,GLuint v1,GLuint v2,GLuint v3)){
    if(!gd_api_state_change()){return;}
    glUniform4ui(location,v0,v1,v2,v3);
}
API(void,glUniform4uiv,(GLint location,GLsizei count,const GLuint *value)){
    if(!gd_api_state_change()){return;}
    glUniform4uiv(location,count,value);
}
API(void,glUniformBlockBinding,(GLuint program,GLuint uniformBlockIndex,GLuint uniformBlockBinding)){
    if(!gd_api_state_change()){return;}
    glUniformBlockBinding(program,uniformBlockIndex,uniformBlockBinding);
}
API(GLboolean,glUnmapBuffer,(GLenum target)){
    if(!gd_api_state_change()){return 0;}
    GLRenderer_restoreImmediateState(currentRenderer);
    return glUnmapBuffer(target);
}
API(void,glValidateProgram,(GLuint program)){
    if(!gd_api_state_change()){return;}
    glValidateProgram(program);
    if(currentRenderer->profile.enabled){
        ShaderProgram* p=ShaderConverter_getProgram(program);
        if(p&&p->atlasRecovered&&!p->atlasValidationReported){
            GLint ok=0;glGetProgramiv(program,GL_VALIDATE_STATUS,&ok);
            char log[512]={0};if(!ok)glGetProgramInfoLog(program,sizeof(log),NULL,log);
            println("GladioAtlasValidate program=%u status=%d log=%s",program,ok,log);
            p->atlasValidationReported=true;
        }
    }
}
API(void,glWaitSync,(GLsync sync,GLbitfield flags,GLuint64 timeout)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change()){return;}
    glWaitSync(sync,flags,timeout);
}
