#include "direct_api.h"

extern void desktopBlendEquationi(GLuint, GLenum) __asm__("glBlendEquationi");
extern void desktopBlendEquationSeparatei(GLuint, GLenum, GLenum) __asm__("glBlendEquationSeparatei");
extern void desktopBlendFunci(GLuint, GLenum, GLenum) __asm__("glBlendFunci");
extern void desktopBlendFuncSeparatei(GLuint, GLenum, GLenum, GLenum, GLenum) __asm__("glBlendFuncSeparatei");
extern void desktopMinSampleShading(GLfloat) __asm__("glMinSampleShading");

API(void, glBlendEquationiARB, (GLuint index, GLenum mode)) {
    desktopBlendEquationi(index, mode);
}

API(void, glBlendEquationSeparateiARB, (GLuint index, GLenum rgb, GLenum alpha)) {
    desktopBlendEquationSeparatei(index, rgb, alpha);
}

API(void, glBlendFunciARB, (GLuint index, GLenum src, GLenum dst)) {
    desktopBlendFunci(index, src, dst);
}

API(void, glBlendFuncSeparateiARB, (GLuint index, GLenum srcRgb, GLenum dstRgb, GLenum srcAlpha, GLenum dstAlpha)) {
    desktopBlendFuncSeparatei(index, srcRgb, dstRgb, srcAlpha, dstAlpha);
}

API(void, glMinSampleShadingARB, (GLfloat value)) {
    desktopMinSampleShading(value);
}

API(void, glGetInternalformativ, (GLenum target, GLenum format, GLenum pname, GLsizei count, GLint* params)) {
    if (!gd_api_state_change())
        return;
    /* The first query extension covers sample counts on framebuffer storage. */
    bool multisample = target == GL_TEXTURE_2D_MULTISAMPLE || target == GL_TEXTURE_2D_MULTISAMPLE_ARRAY;
    if ((target != GL_RENDERBUFFER && !multisample) || (pname != GL_SAMPLES && pname != GL_NUM_SAMPLE_COUNTS)) {
        gd_api_error(GL_INVALID_ENUM);
        return;
    }
    glGetInternalformativ(multisample ? GL_RENDERBUFFER : target, format, pname, count, params);
}

API(void, glGetActiveUniformName, (GLuint program, GLuint index, GLsizei size, GLsizei* length, GLchar* name)) {
    if (!gd_api_state_change())
        return;
    GLint arraySize;
    GLenum type;
    glGetActiveUniform(program, index, size, length, &arraySize, &type, name);
}

API(void, glShaderBinary, (GLsizei count, const GLuint* ids, GLenum format, const void* binary, GLsizei length)) {
    (void)count;
    (void)ids;
    (void)format;
    (void)binary;
    (void)length;
    /* ES2 compatibility requires a source compiler. Binary formats are optional. */
    if (gd_api_state_change())
        gd_api_error(GL_INVALID_ENUM);
}

static GDHostExtensions* timer(void) {
    GDHostExtensions* host = &currentRenderer->host;
    if (!host->timerQuery) {
        gd_api_error(GL_INVALID_OPERATION);
        return NULL;
    }
    return host;
}

bool gd_query_readable(GLuint id, GLenum pname) {
    if(pname!=GL_QUERY_RESULT && pname!=GL_QUERY_RESULT_AVAILABLE && pname!=GL_QUERY_RESULT_NO_WAIT && pname!=GL_QUERY_TARGET){gd_api_error(GL_INVALID_ENUM);return false;}
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if((named&&!named->target)||(!named&&!glIsQuery(id))){gd_api_error(GL_INVALID_OPERATION);return false;}
    if(named && named->issued && named->target!=GL_TIMESTAMP) {
        GLint active=0;GLenum target=named->target==GL_SAMPLES_PASSED?GL_ANY_SAMPLES_PASSED:named->target;
        if(target==GL_TIME_ELAPSED && currentRenderer->host.timerQuery)currentRenderer->host.getQuery(target,GL_CURRENT_QUERY,&active);
        else glGetQueryiv(target,GL_CURRENT_QUERY,&active);
        if((GLuint)active==id){gd_api_error(GL_INVALID_OPERATION);return false;}
    }
    return true;
}

API(void, glBeginQuery, (GLenum target, GLuint id)) {
    if (!gd_api_state_change())
        return;
    if(target!=GL_TIME_ELAPSED && target!=GL_SAMPLES_PASSED && target!=GL_ANY_SAMPLES_PASSED && target!=GL_ANY_SAMPLES_PASSED_CONSERVATIVE && target!=GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN && target!=GL_PRIMITIVES_GENERATED){gd_api_error(GL_INVALID_ENUM);return;}
    if(target==GL_TIME_ELAPSED&&!currentRenderer->host.timerQuery){gd_api_error(GL_INVALID_OPERATION);return;}
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named) {
        if(named->target && named->target!=target){gd_api_error(GL_INVALID_OPERATION);return;}
        GLenum nativeTarget=target==GL_SAMPLES_PASSED?GL_ANY_SAMPLES_PASSED:target;
        GLint active=0;
        if(target==GL_TIME_ELAPSED)currentRenderer->host.getQuery(nativeTarget,GL_CURRENT_QUERY,&active);
        else glGetQueryiv(nativeTarget,GL_CURRENT_QUERY,&active);
        if(active){gd_api_error(GL_INVALID_OPERATION);return;}
        named->target=target;named->issued=true;
    }
    if (target == GL_TIME_ELAPSED) {
        GDHostExtensions* host = timer();
        if (host)
            host->beginQuery(target, id);
    } else {
        glBeginQuery(target == GL_SAMPLES_PASSED ? GL_ANY_SAMPLES_PASSED : target, id);
    }
}

API(void, glEndQuery, (GLenum target)) {
    if (!gd_api_state_change())
        return;
    if (target == GL_TIME_ELAPSED) {
        GDHostExtensions* host = timer();
        if (host)
            host->endQuery(target);
    } else {
        glEndQuery(target == GL_SAMPLES_PASSED ? GL_ANY_SAMPLES_PASSED : target);
    }
}

API(void, glGetQueryiv, (GLenum target, GLenum pname, GLint* params)) {
    if (!gd_api_state_change())
        return;
    if (target == GL_TIME_ELAPSED || target == GL_TIMESTAMP) {
        GDHostExtensions* host = timer();
        if (host)
            host->getQuery(target, pname, params);
    } else if (target == GL_SAMPLES_PASSED && pname == GL_QUERY_COUNTER_BITS) {
        /* ARB_occlusion_query permits zero counter bits. GLES provides
           visibility, not a numerical sample count; do not promise precision. */
        *params = 0;
    } else if (target == GL_SAMPLES_PASSED && pname == GL_CURRENT_QUERY) {
        glGetQueryiv(GL_ANY_SAMPLES_PASSED, pname, params);
    } else if (pname == GL_QUERY_COUNTER_BITS &&
               (target == GL_ANY_SAMPLES_PASSED || target == GL_ANY_SAMPLES_PASSED_CONSERVATIVE)) {
        *params = 1;
    } else {
        glGetQueryiv(target, pname, params);
    }
}

API(void, glGetQueryObjectiv, (GLuint id, GLenum pname, GLint* params)) {
    if (!gd_api_state_change())
        return;
    if(!gd_query_readable(id,pname))return;
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named&&!named->target){gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_TARGET){if(named)*params=named->target;else gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_RESULT_NO_WAIT) {
        GLuint available=GL_FALSE;
        if(named&&!named->issued)available=GL_TRUE;
        else if(currentRenderer->host.timerQuery)currentRenderer->host.getQueryObjectUnsigned(id,GL_QUERY_RESULT_AVAILABLE,&available);
        else glGetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&available);
        if(!available)return;
        pname=GL_QUERY_RESULT;
    }
    if(named&&!named->issued) {
        if(pname!=GL_QUERY_RESULT && pname!=GL_QUERY_RESULT_AVAILABLE){gd_api_error(GL_INVALID_ENUM);return;}
        *params=pname==GL_QUERY_RESULT_AVAILABLE?GL_TRUE:0;return;
    }
    GDHostExtensions* host = &currentRenderer->host;
    if (host->timerQuery) {
        host->getQueryObject(id, pname, params);
    } else {
        GLuint result = 0;
        glGetQueryObjectuiv(id, pname, &result);
        *params = result > INT32_MAX ? INT32_MAX : (GLint)result;
    }
}

API(void, glGetQueryObjectuiv, (GLuint id, GLenum pname, GLuint* params)) {
    if (!gd_api_state_change())
        return;
    if(!gd_query_readable(id,pname))return;
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named&&!named->target){gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_TARGET){if(named)*params=named->target;else gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_RESULT_NO_WAIT) {
        GLuint available=GL_FALSE;
        if(named&&!named->issued)available=GL_TRUE;
        else if(currentRenderer->host.timerQuery)currentRenderer->host.getQueryObjectUnsigned(id,GL_QUERY_RESULT_AVAILABLE,&available);
        else glGetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&available);
        if(!available)return;
        pname=GL_QUERY_RESULT;
    }
    if(named&&!named->issued) {
        if(pname!=GL_QUERY_RESULT && pname!=GL_QUERY_RESULT_AVAILABLE){gd_api_error(GL_INVALID_ENUM);return;}
        *params=pname==GL_QUERY_RESULT_AVAILABLE?GL_TRUE:0;return;
    }
    GDHostExtensions* host = &currentRenderer->host;
    if (host->timerQuery)
        host->getQueryObjectUnsigned(id, pname, params);
    else
        glGetQueryObjectuiv(id, pname, params);
}

API(void, glQueryCounter, (GLuint id, GLenum target)) {
    if (!gd_api_state_change())
        return;
    if(target!=GL_TIMESTAMP){gd_api_error(GL_INVALID_ENUM);return;}
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named) {
        if((named->target && named->target!=GL_TIMESTAMP) || target!=GL_TIMESTAMP){gd_api_error(GL_INVALID_OPERATION);return;}
        named->target=target;named->issued=true;
    }
    GDHostExtensions* host = timer();
    if (host)
        host->queryCounter(id, target);
}

API(void, glGetQueryObjecti64v, (GLuint id, GLenum pname, GLint64* params)) {
    if (!gd_api_state_change())
        return;
    if(!gd_query_readable(id,pname))return;
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named&&!named->target){gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_TARGET){if(named)*params=named->target;else gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_RESULT_NO_WAIT) {
        GLuint available=GL_FALSE;
        if(named&&!named->issued)available=GL_TRUE;
        else if(currentRenderer->host.timerQuery)currentRenderer->host.getQueryObjectUnsigned(id,GL_QUERY_RESULT_AVAILABLE,&available);
        else glGetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&available);
        if(!available)return;
        pname=GL_QUERY_RESULT;
    }
    if(named&&!named->issued) {
        if(pname!=GL_QUERY_RESULT && pname!=GL_QUERY_RESULT_AVAILABLE){gd_api_error(GL_INVALID_ENUM);return;}
        *params=pname==GL_QUERY_RESULT_AVAILABLE?GL_TRUE:0;return;
    }
    GDHostExtensions* host=&currentRenderer->host;
    if(host->timerQuery)host->getQueryObject64(id,pname,params);
    else {GLuint result=0;glGetQueryObjectuiv(id,pname,&result);*params=result;}
}

API(void, glGetQueryObjectui64v, (GLuint id, GLenum pname, GLuint64* params)) {
    if (!gd_api_state_change())
        return;
    if(!gd_query_readable(id,pname))return;
    GDNamedQuery* named=SparseArray_get(&currentRenderer->namedQueries,id);
    if(named&&!named->target){gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_TARGET){if(named)*params=named->target;else gd_api_error(GL_INVALID_OPERATION);return;}
    if(pname==GL_QUERY_RESULT_NO_WAIT) {
        GLuint available=GL_FALSE;
        if(named&&!named->issued)available=GL_TRUE;
        else if(currentRenderer->host.timerQuery)currentRenderer->host.getQueryObjectUnsigned(id,GL_QUERY_RESULT_AVAILABLE,&available);
        else glGetQueryObjectuiv(id,GL_QUERY_RESULT_AVAILABLE,&available);
        if(!available)return;
        pname=GL_QUERY_RESULT;
    }
    if(named&&!named->issued) {
        if(pname!=GL_QUERY_RESULT && pname!=GL_QUERY_RESULT_AVAILABLE){gd_api_error(GL_INVALID_ENUM);return;}
        *params=pname==GL_QUERY_RESULT_AVAILABLE?GL_TRUE:0;return;
    }
    GDHostExtensions* host=&currentRenderer->host;
    if(host->timerQuery)host->getQueryObjectUnsigned64(id,pname,params);
    else {GLuint result=0;glGetQueryObjectuiv(id,pname,&result);*params=result;}
}

API(void, glGetQueryObjecti64vEXT, (GLuint id, GLenum pname, GLint64* params)) {
    api_glGetQueryObjecti64v(id, pname, params);
}

API(void, glGetQueryObjectui64vEXT, (GLuint id, GLenum pname, GLuint64* params)) {
    api_glGetQueryObjectui64v(id, pname, params);
}

API(void, glGetInteger64v, (GLenum pname, GLint64* params)) {
    if (!gd_api_state_change())
        return;
    if (pname == GL_TIMESTAMP) {
        GDHostExtensions* host = timer();
        if (host)
            host->getTimestamp(pname, params);
    } else {
        glGetInteger64v(pname, params);
    }
}

/* GLES exposes occlusion query results but no conditional rendering entry
 * point. Resolve the predicate once, conservatively rendering in NO_WAIT
 * modes when the result is not ready. Region modes may use the whole result. */
API(void, glBeginConditionalRender, (GLuint id, GLenum mode)) {
    if (!gd_api_state_change()) return;
    GLRenderer* r = currentRenderer;
    bool wait = mode == GL_QUERY_WAIT || mode == GL_QUERY_BY_REGION_WAIT;
    if (!wait && mode != GL_QUERY_NO_WAIT && mode != GL_QUERY_BY_REGION_NO_WAIT) {
        gd_api_error(GL_INVALID_ENUM); return;
    }
    if (r->conditionalActive || !glIsQuery(id)) {
        gd_api_error(GL_INVALID_OPERATION); return;
    }
    GLenum previous = glGetError();
    if (previous) gd_api_error(previous);
    GLuint available = GL_TRUE, result = GL_TRUE;
    if (!wait) glGetQueryObjectuiv(id, GL_QUERY_RESULT_AVAILABLE, &available);
    if (available) glGetQueryObjectuiv(id, GL_QUERY_RESULT, &result);
    GLenum error = glGetError();
    if (error) { gd_api_error(error); return; }
    r->conditionalActive = true;
    r->conditionalPass = result != 0;
    r->conditionalQuery = id;
}
API(void, glEndConditionalRender, (void)) {
    if (!gd_api_state_change()) return;
    GLRenderer* r = currentRenderer;
    if (!r->conditionalActive) { gd_api_error(GL_INVALID_OPERATION); return; }
    r->conditionalActive = false;
    r->conditionalQuery = 0;
}

/* The desktop core clamp target controls pixel readback, not GLES shaders. */
API(void, glClampColor, (GLenum target, GLenum clamp)) {
    if (!gd_api_state_change()) return;
    if (target != GL_CLAMP_READ_COLOR) { gd_api_error(GL_INVALID_ENUM); return; }
    if (clamp != GL_TRUE && clamp != GL_FALSE && clamp != GL_FIXED_ONLY) {
        gd_api_error(GL_INVALID_ENUM); return;
    }
    currentRenderer->state.clampReadColor = clamp;
}

/* Some desktop loaders request ARB-suffixed timer-query entry points. */
API(void, glGetQueryObjecti64vARB, (GLuint id, GLenum pname, GLint64* params)) {
    api_glGetQueryObjecti64v(id, pname, params);
}
API(void, glGetQueryObjectui64vARB, (GLuint id, GLenum pname, GLuint64* params)) {
    api_glGetQueryObjectui64v(id, pname, params);
}

/* --- ARB_separate_shader_objects (OpenGL 4.1 -> GLES 3.1 native) --- */
extern void desktopProgramUniform1iv(GLuint, GLint, GLsizei, const GLint*) __asm__("glProgramUniform1iv");
extern void desktopProgramUniform1fv(GLuint, GLint, GLsizei, const GLfloat*) __asm__("glProgramUniform1fv");
extern void desktopProgramUniform2fv(GLuint, GLint, GLsizei, const GLfloat*) __asm__("glProgramUniform2fv");
extern void desktopProgramUniform3fv(GLuint, GLint, GLsizei, const GLfloat*) __asm__("glProgramUniform3fv");
extern void desktopProgramUniform4fv(GLuint, GLint, GLsizei, const GLfloat*) __asm__("glProgramUniform4fv");
extern void desktopProgramUniformMatrix3fv(GLuint, GLint, GLsizei, GLboolean, const GLfloat*) __asm__("glProgramUniformMatrix3fv");
extern void desktopProgramUniformMatrix4fv(GLuint, GLint, GLsizei, GLboolean, const GLfloat*) __asm__("glProgramUniformMatrix4fv");
extern void desktopGenProgramPipelines(GLsizei, GLuint*) __asm__("glGenProgramPipelines");
extern void desktopDeleteProgramPipelines(GLsizei, const GLuint*) __asm__("glDeleteProgramPipelines");
extern void desktopBindProgramPipeline(GLuint) __asm__("glBindProgramPipeline");
extern void desktopUseProgramStages(GLuint, GLbitfield, GLuint) __asm__("glUseProgramStages");

API(void, glProgramUniform1iv, (GLuint program, GLint location, GLsizei count, const GLint* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniform1iv(program, location, count, value);
}

API(void, glProgramUniform1fv, (GLuint program, GLint location, GLsizei count, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniform1fv(program, location, count, value);
}

API(void, glProgramUniform2fv, (GLuint program, GLint location, GLsizei count, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniform2fv(program, location, count, value);
}

API(void, glProgramUniform3fv, (GLuint program, GLint location, GLsizei count, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniform3fv(program, location, count, value);
}

API(void, glProgramUniform4fv, (GLuint program, GLint location, GLsizei count, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniform4fv(program, location, count, value);
}

API(void, glProgramUniformMatrix3fv, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniformMatrix3fv(program, location, count, transpose, value);
}

API(void, glProgramUniformMatrix4fv, (GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat* value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramUniformMatrix4fv(program, location, count, transpose, value);
}

API(void, glGenProgramPipelines, (GLsizei n, GLuint* pipelines)) {
    if (!gd_api_state_change())
        return;
    desktopGenProgramPipelines(n, pipelines);
}

API(void, glDeleteProgramPipelines, (GLsizei n, const GLuint* pipelines)) {
    if (!gd_api_state_change())
        return;
    desktopDeleteProgramPipelines(n, pipelines);
}

API(void, glBindProgramPipeline, (GLuint pipeline)) {
    if (!gd_api_state_change())
        return;
    desktopBindProgramPipeline(pipeline);
}

API(void, glUseProgramStages, (GLuint pipeline, GLbitfield stages, GLuint program)) {
    if (!gd_api_state_change())
        return;
    desktopUseProgramStages(pipeline, stages, program);
}

/* --- GL_ARB_texture_storage / GL_EXT_texture_storage (GLES 3.0/3.1 native) --- */
extern void desktopTexStorage2D(GLenum, GLsizei, GLenum, GLsizei, GLsizei) __asm__("glTexStorage2D");
extern void desktopTexStorage3D(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei) __asm__("glTexStorage3D");
extern void desktopTexStorage2DMultisample(GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLboolean) __asm__("glTexStorage2DMultisample");

API(void, glTexStorage2D, (GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height)) {
    if (!gd_api_state_change())
        return;
    desktopTexStorage2D(target, levels, internalformat, width, height);
}

API(void, glTexStorage3D, (GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth)) {
    if (!gd_api_state_change())
        return;
    desktopTexStorage3D(target, levels, internalformat, width, height, depth);
}

API(void, glTexStorage2DMultisample, (GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height, GLboolean fixedsamplelocations)) {
    if (!gd_api_state_change())
        return;
    desktopTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations);
}

/* --- GL_ARB_get_program_binary (GLES 3.0 native) --- */
extern void desktopGetProgramBinary(GLuint, GLsizei, GLsizei*, GLenum*, void*) __asm__("glGetProgramBinary");
extern void desktopProgramBinary(GLuint, GLenum, const void*, GLsizei) __asm__("glProgramBinary");
extern void desktopProgramParameteri(GLuint, GLenum, GLint) __asm__("glProgramParameteri");

API(void, glGetProgramBinary, (GLuint program, GLsizei bufSize, GLsizei* length, GLenum* binaryFormat, void* binary)) {
    if (!gd_api_state_change())
        return;
    desktopGetProgramBinary(program, bufSize, length, binaryFormat, binary);
}

API(void, glProgramBinary, (GLuint program, GLenum binaryFormat, const void* binary, GLsizei length)) {
    if (!gd_api_state_change())
        return;
    desktopProgramBinary(program, binaryFormat, binary, length);
}

API(void, glProgramParameteri, (GLuint program, GLenum pname, GLint value)) {
    if (!gd_api_state_change())
        return;
    desktopProgramParameteri(program, pname, value);
}

/* --- GL_ARB_invalidate_subdata (GLES 3.0 native) --- */
extern void desktopInvalidateFramebuffer(GLenum, GLsizei, const GLenum*) __asm__("glInvalidateFramebuffer");
extern void desktopInvalidateSubFramebuffer(GLenum, GLsizei, const GLenum*, GLint, GLint, GLsizei, GLsizei) __asm__("glInvalidateSubFramebuffer");

API(void, glInvalidateFramebuffer, (GLenum target, GLsizei numAttachments, const GLenum* attachments)) {
    if (!gd_api_state_change())
        return;
    desktopInvalidateFramebuffer(target, numAttachments, attachments);
}

API(void, glInvalidateSubFramebuffer, (GLenum target, GLsizei numAttachments, const GLenum* attachments, GLint x, GLint y, GLsizei width, GLsizei height)) {
    if (!gd_api_state_change())
        return;
    desktopInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height);
}

/* The ARB entry point shares the desktop read-clamp implementation. */
API(void, glClampColorARB, (GLenum target, GLenum clamp)) {
    api_glClampColor(target, clamp);
}
