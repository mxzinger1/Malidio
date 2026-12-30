#include "display_lists.h"
#include "direct_api.h"
#include "direct.h"
#include "target.h"
#include "arb_program.h"

/* Different C identifiers keep GLES dispatch macros away from public symbols. */
static void set_error(GLenum e) {
    if (currentRenderer && !currentRenderer->apiError) currentRenderer->apiError = e;
}
static int ready(void) {
    if(!currentRenderer)return 0;
    if(currentRenderer->dsaPending && !currentRenderer->dsaDepth)gd_dsa_materialize(0);
    return 1;
}
static int state_change(void) {
    if (!ready()) return 0;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return 0; }
    GLRenderer_drawImmediate(currentRenderer); return 1;
}
API(GLenum, glGetError, (void)) {
    GLenum e = currentRenderer ? currentRenderer->apiError : GL_NO_ERROR;
    if (currentRenderer) currentRenderer->apiError = GL_NO_ERROR;
    GLenum result = e ? e : ready() ? glGetError() : GL_NO_ERROR;
    if (result && currentRenderer && currentRenderer->apiErrorMessages < 16) {
        currentRenderer->apiErrorMessages++;
        println("GladioApiError code=0x%04x source=%s", result, e ? "saved" : "driver");
    }
    return result;
}
API(const GLubyte*, glGetString, (GLenum name)) {
    if (!ready()) return NULL;
    switch (name) {
        case GL_VENDOR: return (const GLubyte*)"Gladio";
        case GL_RENDERER: return (const GLubyte*)"Gladio Direct (experimental)";
        case GL_VERSION:
            snprintf(currentRenderer->versionString,sizeof(currentRenderer->versionString),"%d.%d Gladio Direct",currentRenderer->apiMajor,currentRenderer->apiMinor);
            return (const GLubyte*)currentRenderer->versionString;
        case GL_SHADING_LANGUAGE_VERSION:
            snprintf(currentRenderer->glslString,sizeof(currentRenderer->glslString),"%s",currentRenderer->apiMajor>=3?(currentRenderer->apiMinor>=3?"3.30":currentRenderer->apiMinor==2?"1.50":currentRenderer->apiMinor==1?"1.40":"1.30"):"1.20");
            return (const GLubyte*)currentRenderer->glslString;
        case GL_EXTENSIONS: return (const GLubyte*)getGLExtensions(NULL);
        case GL_PROGRAM_ERROR_STRING_ARB: return (const GLubyte*)"";
        default: set_error(GL_INVALID_ENUM); return NULL;
    }
}

API(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) {
    if (currentRenderer && currentRenderer->clearColorKnown &&
        currentRenderer->clearColorCache[0] == r && currentRenderer->clearColorCache[1] == g &&
        currentRenderer->clearColorCache[2] == b && currentRenderer->clearColorCache[3] == a)
        return;
    if (state_change()) {
        glClearColor(r, g, b, a);
        currentRenderer->clearColorCache[0] = r; currentRenderer->clearColorCache[1] = g;
        currentRenderer->clearColorCache[2] = b; currentRenderer->clearColorCache[3] = a;
        currentRenderer->clearColorKnown = true;
    }
}
API(void, glClear, (GLbitfield mask)) { if (state_change() && GLRenderer_shouldDraw(currentRenderer)) glClear(mask); }
API(void, glViewport, (GLint x, GLint y, GLsizei w, GLsizei h)) {
    if (!ready()) return;
    GLint cy = gd_clip_y(currentRenderer->clipHeight, y, h);
    if (currentRenderer->vpKnown && currentRenderer->vpCache[0] == x && currentRenderer->vpCache[1] == cy &&
        currentRenderer->vpCache[2] == w && currentRenderer->vpCache[3] == h)
        return;
    if (state_change()) {
        glViewport(x, cy, w, h);
        currentRenderer->vpCache[0] = x; currentRenderer->vpCache[1] = cy;
        currentRenderer->vpCache[2] = w; currentRenderer->vpCache[3] = h;
        currentRenderer->vpKnown = true;
    }
}
API(void, glScissor, (GLint x, GLint y, GLsizei w, GLsizei h)) {
    if (!ready()) return;
    GLint cy = gd_clip_y(currentRenderer->clipHeight, y, h);
    if (currentRenderer->scissorKnown && currentRenderer->scissorCache[0] == x && currentRenderer->scissorCache[1] == cy &&
        currentRenderer->scissorCache[2] == w && currentRenderer->scissorCache[3] == h)
        return;
    if (state_change()) {
        glScissor(x, cy, w, h);
        currentRenderer->scissorCache[0] = x; currentRenderer->scissorCache[1] = cy;
        currentRenderer->scissorCache[2] = w; currentRenderer->scissorCache[3] = h;
        currentRenderer->scissorKnown = true;
    }
}
API(void, glColorMask, (GLboolean r, GLboolean g, GLboolean b, GLboolean a)) {
    GLboolean nr = r != 0, ng = g != 0, nb = b != 0, na = a != 0;
    if (currentRenderer && currentRenderer->colorMaskKnown &&
        currentRenderer->colorMaskCache[0] == nr && currentRenderer->colorMaskCache[1] == ng &&
        currentRenderer->colorMaskCache[2] == nb && currentRenderer->colorMaskCache[3] == na)
        return;
    if (state_change()) {
        glColorMask(nr, ng, nb, na);
        currentRenderer->colorMaskCache[0] = nr; currentRenderer->colorMaskCache[1] = ng;
        currentRenderer->colorMaskCache[2] = nb; currentRenderer->colorMaskCache[3] = na;
        currentRenderer->colorMaskKnown = true;
    }
}
API(void, glDepthMask, (GLboolean value)) {
    if (GD_LIST_RECORD(GD_LIST_glDepthMask, (double[]){value ? 1 : 0}, 1)) return;
    bool flag = value != 0;
    if (currentRenderer && !currentRenderer->activeMesh &&
        currentRenderer->depthMaskKnown && currentRenderer->depthMask == flag)
        return;
    if (state_change()) {
        glDepthMask(value);
        currentRenderer->depthMaskKnown = true;
        currentRenderer->depthMask = flag;
    }
}
API(void, glDepthFunc, (GLenum func)) {
    if (currentRenderer && currentRenderer->depthFuncKnown && currentRenderer->depthFuncCache == func)
        return;
    if (state_change()) {
        glDepthFunc(func);
        currentRenderer->depthFuncCache = func;
        currentRenderer->depthFuncKnown = true;
    }
}
API(void, glClearDepth, (double value)) {
    GLfloat v = (GLfloat)value;
    if (currentRenderer && currentRenderer->clearDepthKnown && currentRenderer->clearDepthCache == v)
        return;
    if (state_change()) {
        glClearDepthf(v);
        currentRenderer->clearDepthCache = v;
        currentRenderer->clearDepthKnown = true;
    }
}
API(void, glDepthRange, (double near, double far)) {
    GLfloat n = (GLfloat)near, f = (GLfloat)far;
    if (currentRenderer && currentRenderer->depthRangeKnown &&
        currentRenderer->depthRangeCache[0] == n && currentRenderer->depthRangeCache[1] == f)
        return;
    if (state_change()) {
        glDepthRangef(n, f);
        currentRenderer->depthRangeCache[0] = n; currentRenderer->depthRangeCache[1] = f;
        currentRenderer->depthRangeKnown = true;
    }
}
void gd_cached_clear_depth(double value) { api_glClearDepth(value); }
void gd_cached_depth_range(double near, double far) { api_glDepthRange(near, far); }
API(void, glBlendFunc, (GLenum src, GLenum dst)) {
    if (GD_LIST_RECORD(GD_LIST_glBlendFunc, (double[]){src, dst}, 2)) return;
    if (currentRenderer && !currentRenderer->activeMesh &&
        currentRenderer->blendFuncKnown &&
        currentRenderer->blendSrc == src && currentRenderer->blendDst == dst)
        return;
    if (state_change()) {
        glBlendFunc(src,dst);
        currentRenderer->blendFuncKnown = true;
        currentRenderer->blendSrc = src;
        currentRenderer->blendDst = dst;
    }
}
API(void, glBlendEquation, (GLenum mode)) {
    if (currentRenderer && currentRenderer->blendEqKnown && currentRenderer->blendEqCache == mode)
        return;
    if (state_change()) {
        glBlendEquation(mode);
        currentRenderer->blendEqCache = mode;
        currentRenderer->blendEqKnown = true;
    }
}
API(void, glCullFace, (GLenum mode)) {
    if (currentRenderer && currentRenderer->cullFaceKnown && currentRenderer->cullFaceCache == mode)
        return;
    if (state_change()) {
        glCullFace(mode);
        currentRenderer->cullFaceCache = mode;
        currentRenderer->cullFaceKnown = true;
    }
}
API(void, glFrontFace, (GLenum mode)) {
    if (currentRenderer && currentRenderer->frontFaceKnown && currentRenderer->frontFaceCache == mode)
        return;
    if (state_change()) {
        glFrontFace(mode);
        currentRenderer->frontFaceCache = mode;
        currentRenderer->frontFaceKnown = true;
    }
}
API(void, glLineWidth, (GLfloat width)) {
    if (currentRenderer && currentRenderer->lineWidthKnown && currentRenderer->lineWidthCache == width)
        return;
    if (state_change()) {
        glLineWidth(width);
        currentRenderer->lineWidthCache = width;
        currentRenderer->lineWidthKnown = true;
    }
}

API(void, glStencilFunc, (GLenum func, GLint ref, GLuint mask)) {
    if (currentRenderer && currentRenderer->stencilFuncKnown &&
        currentRenderer->stencilFuncCache == func && currentRenderer->stencilRefCache == ref &&
        currentRenderer->stencilReadMaskCache == (GLint)mask)
        return;
    if (state_change()) {
        glStencilFunc(func, ref, mask);
        currentRenderer->stencilFuncCache = func;
        currentRenderer->stencilRefCache = ref;
        currentRenderer->stencilReadMaskCache = (GLint)mask;
        currentRenderer->stencilFuncKnown = true;
    }
}
API(void, glStencilFuncSeparate, (GLenum face, GLenum func, GLint ref, GLuint mask)) {
    if (!state_change()) return;
    glStencilFuncSeparate(face, func, ref, mask);
    if (face == GL_FRONT)
        currentRenderer->stencilFuncKnown = false;
    else
        currentRenderer->stencilFuncKnown = false;
}
API(void, glStencilMask, (GLuint mask)) {
    if (currentRenderer && currentRenderer->stencilWriteMaskKnown &&
        currentRenderer->stencilWriteMaskCache == (GLint)mask)
        return;
    if (state_change()) {
        glStencilMask(mask);
        currentRenderer->stencilWriteMaskCache = (GLint)mask;
        currentRenderer->stencilWriteMaskKnown = true;
    }
}
API(void, glStencilMaskSeparate, (GLenum face, GLuint mask)) {
    if (!state_change()) return;
    glStencilMaskSeparate(face, mask);
    currentRenderer->stencilWriteMaskKnown = false;
}
API(void, glStencilOp, (GLenum fail, GLenum zfail, GLenum zpass)) {
    if (currentRenderer && currentRenderer->stencilOpKnown &&
        currentRenderer->stencilFailCache == fail && currentRenderer->stencilZFailCache == zfail &&
        currentRenderer->stencilZPassCache == zpass)
        return;
    if (state_change()) {
        glStencilOp(fail, zfail, zpass);
        currentRenderer->stencilFailCache = fail;
        currentRenderer->stencilZFailCache = zfail;
        currentRenderer->stencilZPassCache = zpass;
        currentRenderer->stencilOpKnown = true;
    }
}
API(void, glStencilOpSeparate, (GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass)) {
    if (!state_change()) return;
    glStencilOpSeparate(face, sfail, dpfail, dppass);
    currentRenderer->stencilOpKnown = false;
}
API(void, glClearStencil, (GLint s)) {
    if (currentRenderer && currentRenderer->stencilClearKnown && currentRenderer->stencilClearCache == s)
        return;
    if (state_change()) {
        glClearStencil(s);
        currentRenderer->stencilClearCache = s;
        currentRenderer->stencilClearKnown = true;
    }
}
API(void, glPixelStorei, (GLenum pname, GLint param)) {
    if (!ready()) return;
    if (pname==0x806c || pname==0x806b) {
        if(param<0){gd_api_error(GL_INVALID_VALUE);return;}
        if(pname==0x806c)currentRenderer->packImageHeight=param;
        else currentRenderer->packSkipImages=param;
        return;
    }
    if (pname==GL_UNPACK_SWAP_BYTES) {currentRenderer->unpackSwapBytes=param!=0;return;}
    if (!state_change()) return;
    glPixelStorei(pname,param);
}
API(void, glFinish, (void)) { GD_STARTUP_WATCH();
    if(!state_change())return;
    uint64_t start=gd_profile_start(&currentRenderer->profile);
    if(!gd_glx_flush_front(true)){glFinish();GLRenderer_profileError(currentRenderer,"finish");}
    GLRenderer_resetStreamKicks(currentRenderer);
    currentRenderer->streamKickFrames = 4;
    gd_profile_end(&currentRenderer->profile,GD_FINISH,start,0);
}
API(void, glFlush, (void)) {
    GD_STARTUP_WATCH();
    if (!state_change()) return;
    /* Only flush when presenting front buffer; mid-frame glFlush stalls Mali TBDR. */
    (void)gd_glx_flush_front(false);
}
static bool cap_unchanged(GLenum cap, bool state) {
    if (!currentRenderer || currentRenderer->activeMesh) return false;
    uint32_t bit = 0;
    switch (cap) {
        case GL_DEPTH_TEST: bit = 1u << 0; break;
        case GL_CULL_FACE: bit = 1u << 1; break;
        case GL_STENCIL_TEST: bit = 1u << 2; break;
        case GL_DITHER: bit = 1u << 3; break;
        case GL_POLYGON_OFFSET_FILL: bit = 1u << 4; break;
        case GL_SAMPLE_ALPHA_TO_COVERAGE: bit = 1u << 5; break;
        case GL_SAMPLE_COVERAGE: bit = 1u << 6; break;
        case GL_FOG: return currentRenderer->state.fog.enabled == state;
        case GL_ALPHA_TEST: return currentRenderer->state.alphaTest.enabled == state;
        case GL_LIGHTING: return currentRenderer->state.lighting == state;
        case GL_COLOR_MATERIAL: return currentRenderer->state.colorMaterial.enabled == state;
        case GL_COLOR_SUM: return currentRenderer->state.colorSum == state;
        case GL_TEXTURE_2D:
            return !!(currentRenderer->state.enabledTextures[currentRenderer->clientState.activeTexture] & getTexTargetFlag(GL_TEXTURE_2D)) == state;
        case GL_LINE_SMOOTH:
        case GL_LINE_STIPPLE:
        case GL_POLYGON_STIPPLE:
        case GL_POLYGON_OFFSET_LINE:
        case GL_VERTEX_PROGRAM_POINT_SIZE:
        case GL_NORMALIZE:
        case GL_TEXTURE_CUBE_MAP_SEAMLESS:
            return true;
        default: return false;
    }
    return (currentRenderer->capabilitiesKnown & bit) &&
           !!(currentRenderer->capabilitiesEnabled & bit) == state;
}
API(void, glEnable, (GLenum cap)) {
    if(GD_LIST_RECORD(GD_LIST_glEnable,(double[]){cap},1))return;
    if (cap_unchanged(cap, true)) return;
    if (state_change()) GLRenderer_setCapabilityState(currentRenderer, cap, true, -1);
}
API(void, glDisable, (GLenum cap)) {
    if(GD_LIST_RECORD(GD_LIST_glDisable,(double[]){cap},1))return;
    if (cap_unchanged(cap, false)) return;
    if (state_change()) GLRenderer_setCapabilityState(currentRenderer, cap, false, -1);
}
API(void, glBegin, (GLenum mode)) {
    if(GD_LIST_RECORD(GD_LIST_glBegin,(double[]){mode},1))return;

    if (!ready()) return;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    if (mode > GL_POLYGON) { set_error(GL_INVALID_ENUM); return; }
    if(currentRenderer->clipHeight&&(mode==GL_POINTS||
       (currentRenderer->clientState.program&&currentRenderer->clientState.program->directUnsafe)||
       ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB)||ARBProgram_isActive(GL_FRAGMENT_PROGRAM_ARB))&&!gd_glx_require_unflipped("immediate-coordinates"))return;
    GLRenderer_beginImmediate(currentRenderer, mode);
}
API(void, glEnd, (void)) {
    if(GD_LIST_RECORD(GD_LIST_glEnd,NULL,0))return;

    if (!ready()) return;
    if (!currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    GLRenderer_endImmediate(currentRenderer);
}
API(void, glVertex4f, (GLfloat x, GLfloat y, GLfloat z, GLfloat w)) {
    if(GD_LIST_RECORD(GD_LIST_glVertex4f,(double[]){x,y,z,w},4))return;

    if (!ready()) return;
    if (!currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    GLRenderer_addVertex(currentRenderer,x,y,z,w);
}
API(void, glVertex3f, (GLfloat x, GLfloat y, GLfloat z)) { api_glVertex4f(x,y,z,1); }
API(void, glVertex2f, (GLfloat x, GLfloat y)) { api_glVertex4f(x,y,0,1); }
API(void, glVertex3fv, (const GLfloat* v)) { api_glVertex3f(v[0],v[1],v[2]); }
API(void, glColor4f, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) {
    if(GD_LIST_RECORD(GD_LIST_glColor4f,(double[]){r,g,b,a},4))return;

    if (!ready()) return;
    const float value[] = {r,g,b,a};
    GLRenderer_setCurrentAttrib(currentRenderer, COLOR_ARRAY_INDEX, value);
    if (currentRenderer->state.colorMaterial.enabled)
        GLRenderer_setMaterialParams(currentRenderer, currentRenderer->state.colorMaterial.face,
            currentRenderer->state.colorMaterial.mode, (void*)value);
}
API(void, glColor3f, (GLfloat r, GLfloat g, GLfloat b)) { api_glColor4f(r,g,b,1); }
API(void, glColor4fv, (const GLfloat* v)) { api_glColor4f(v[0],v[1],v[2],v[3]); }
API(void, glColor4ub, (GLubyte r, GLubyte g, GLubyte b, GLubyte a)) { api_glColor4f(r/255.f,g/255.f,b/255.f,a/255.f); }
API(void, glNormal3f, (GLfloat x, GLfloat y, GLfloat z)) {
    if(GD_LIST_RECORD(GD_LIST_glNormal3f,(double[]){x,y,z},3))return;

    if (!ready()) return;
    const float value[] = {x,y,z}; GLRenderer_setCurrentAttrib(currentRenderer, NORMAL_ARRAY_INDEX, value);
}
API(void, glTexCoord2f, (GLfloat s, GLfloat t)) {
    if(GD_LIST_RECORD(GD_LIST_glTexCoord2f,(double[]){s,t},2))return;

    if (!ready()) return;
    const float value[] = {s,t,0,1}; GLRenderer_setCurrentAttrib(currentRenderer, TEXCOORD_ARRAY_INDEX, value);
}
API(void, glMatrixMode, (GLenum mode)) {
    if(GD_LIST_RECORD(GD_LIST_glMatrixMode,(double[]){mode},1))return;
    if (currentRenderer && !currentRenderer->activeMesh &&
        mode >= GL_MODELVIEW && mode <= GL_TEXTURE &&
        currentRenderer->matrixIndex == (int)(mode - GL_MODELVIEW))
        return;
    if (!state_change()) return;
    if (mode < GL_MODELVIEW || mode > GL_TEXTURE) { set_error(GL_INVALID_ENUM); return; }
    currentRenderer->matrixIndex = mode - GL_MODELVIEW;
}
static int modelview_change(void) {
    if (!ready()) return 0;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return 0; }
    if (currentRenderer->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
        (ArrayDeque_isEmpty(&currentRenderer->meshes) || currentRenderer->batchPreTransformed))
        return 1;
    GLRenderer_drawImmediate(currentRenderer);
    return 1;
}
API(void, glLoadIdentity, (void)) {
    if(GD_LIST_RECORD(GD_LIST_glLoadIdentity,NULL,0))return;
 if (modelview_change()) mat4_identity(GLRenderer_getCurrentMatrix(currentRenderer)); }
API(void, glLoadMatrixf, (const GLfloat* matrix)) {
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        double values[18] = {0};
        for(unsigned i=0;i<16;i++)values[i+0]=matrix[i];
        if(gd_list_record(GD_LIST_glLoadMatrixf,values,0+16))return;
    }

    if (modelview_change()) memcpy(GLRenderer_getCurrentMatrix(currentRenderer),matrix,MAT4_SIZE);
}
API(void, glMultMatrixf, (const GLfloat* matrix)) {
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        double values[18] = {0};
        for(unsigned i=0;i<16;i++)values[i+0]=matrix[i];
        if(gd_list_record(GD_LIST_glMultMatrixf,values,0+16))return;
    }

    if (!modelview_change()) return;
    float* current = GLRenderer_getCurrentMatrix(currentRenderer);
    mat4_multiply(current, current, (float*)matrix);
}
API(void, glPushMatrix, (void)) {
    if(GD_LIST_RECORD(GD_LIST_glPushMatrix,NULL,0))return;
    if (!ready()) return;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    GLRenderer_pushMatrix(currentRenderer);
}
API(void, glPopMatrix, (void)) {
    if(GD_LIST_RECORD(GD_LIST_glPopMatrix,NULL,0))return;
 if (modelview_change()) GLRenderer_popMatrix(currentRenderer); }
API(void, glTranslatef, (GLfloat x, GLfloat y, GLfloat z)) {
    if(GD_LIST_RECORD(GD_LIST_glTranslatef,(double[]){x,y,z},3))return;

    if (!modelview_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_translate(m,m,x,y,z);
}
API(void, glScalef, (GLfloat x, GLfloat y, GLfloat z)) {
    if(GD_LIST_RECORD(GD_LIST_glScalef,(double[]){x,y,z},3))return;

    if (!modelview_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_scale(m,m,x,y,z);
}
API(void, glRotatef, (GLfloat angle, GLfloat x, GLfloat y, GLfloat z)) {
    if(GD_LIST_RECORD(GD_LIST_glRotatef,(double[]){angle,x,y,z},4))return;

    if (!modelview_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_rotate(m,m,angle * (3.14159265358979323846f / 180.f),x,y,z);
}
API(void, glOrtho, (double l,double r,double b,double t,double n,double f)) {
    if (!modelview_change()) return;
    if (l==r || b==t || n==f) { set_error(GL_INVALID_VALUE); return; }
    float m[16]; mat4_ortho(m,l,r,t,b,n,f); api_glMultMatrixf(m);
}
API(GLuint, glCreateShader, (GLenum type)) {
    if (!state_change()) return 0;
    if (type != GL_VERTEX_SHADER && type != GL_FRAGMENT_SHADER) { set_error(GL_INVALID_ENUM); return 0; }
    return ShaderConverter_createShader(type);
}
API(void, glShaderSource, (GLuint id, GLsizei count, const GLchar* const* strings, const GLint* lengths)) {
    if (!state_change()) return;
    if (!ShaderConverter_getShader(id)) { set_error(GL_INVALID_VALUE); return; }
    if (!ShaderConverter_setShaderSource(id,count,strings,lengths)) set_error(GL_INVALID_VALUE);
}
API(void, glCompileShader, (GLuint id)) { GD_STARTUP_WATCH();
    if (!state_change()) return;
    if (!ShaderConverter_getShader(id)) { set_error(GL_INVALID_VALUE); return; }
    ShaderConverter_compileShader(id);
}
API(void, glGetShaderiv, (GLuint id, GLenum pname, GLint* result)) {
    if (state_change()) ShaderConverter_getShaderiv(id,pname,result);
}
API(void, glGetShaderInfoLog, (GLuint id, GLsizei size, GLsizei* length, GLchar* log)) {
    if (state_change()) glGetShaderInfoLog(id,size,length,log);
}
API(void, glGetShaderSource, (GLuint id, GLsizei size, GLsizei* length, GLchar* text)) {
    if (!state_change()) return;
    if (size < 0) { set_error(GL_INVALID_VALUE); return; }
    ShaderObject* shader = ShaderConverter_getShader(id);
    if (!shader) { set_error(GL_INVALID_VALUE); return; }
    const char* source = shader->source ? shader->source : "";
    size_t n = size > 0 ? MIN(strlen(source), (size_t)size-1) : 0;
    if (size > 0 && text) { memcpy(text,source,n); text[n] = 0; }
    if (length) *length = n;
}
API(void, glDeleteShader, (GLuint id)) { if (state_change()) ShaderConverter_deleteShader(id); }
API(GLuint, glCreateProgram, (void)) { return state_change() ? ShaderConverter_createProgram() : 0; }
API(void, glAttachShader, (GLuint program, GLuint shader)) {
    if (state_change()) ShaderConverter_attachShader(program,shader);
}
API(void, glDetachShader, (GLuint program, GLuint shader)) {
    if (state_change()) ShaderConverter_detachShader(program,shader);
}
API(void, glLinkProgram, (GLuint program)) { GD_STARTUP_WATCH(); if (state_change()) ShaderConverter_linkProgram(program); }
API(void, glGetProgramiv, (GLuint id, GLenum pname, GLint* result)) {
    if (state_change()) ShaderConverter_getProgramiv(id,pname,result);
}
API(void, glGetProgramInfoLog, (GLuint id, GLsizei size, GLsizei* length, GLchar* log)) {
    if (state_change()) glGetProgramInfoLog(id,size,length,log);
}
API(void, glUseProgram, (GLuint id)) {
    if (!ready()) return;
    GLuint cur = currentRenderer->clientState.program ? currentRenderer->clientState.program->id : 0;
    if (cur == id && !currentRenderer->activeMesh) return;
    if (!state_change()) return;
    GLRenderer_restoreImmediateState(currentRenderer);
    if (!ShaderConverter_useProgram(id)) set_error(GL_INVALID_OPERATION);
}
API(void, glDeleteProgram, (GLuint id)) {
    if (state_change()) ShaderConverter_deleteProgram(id);
}
API(GLint, glGetUniformLocation, (GLuint id, const GLchar* name)) {
    return state_change() ? glGetUniformLocation(id,name) : -1;
}
API(void, glUniform1i, (GLint location, GLint value)) { if (state_change()) glUniform1i(location,value); }
API(void, glUniform4f, (GLint location, GLfloat x, GLfloat y, GLfloat z, GLfloat w)) {
    if (state_change()) glUniform4f(location,x,y,z,w);
}
API(void, glGetIntegerv, (GLenum pname, GLint* params)) {
    if (!state_change()) return;
    if(currentRenderer && pname==GL_UNPACK_SWAP_BYTES){*params=currentRenderer->unpackSwapBytes;return;}
    if(pname>=GL_TEXTURE_GEN_S&&pname<=GL_TEXTURE_GEN_Q){*params=!!(currentRenderer->state.texGen[currentRenderer->clientState.activeTexture].enabled&(1u<<(pname-GL_TEXTURE_GEN_S)));return;}
    switch (pname) {
        case 0x806c:*params=currentRenderer->packImageHeight;return;
        case 0x806b:*params=currentRenderer->packSkipImages;return;
        case GL_TEXTURE_1D: case GL_TEXTURE_2D: case GL_TEXTURE_3D:
        case GL_TEXTURE_CUBE_MAP: case GL_TEXTURE_RECTANGLE:
            *params = !!(currentRenderer->state.enabledTextures[currentRenderer->clientState.activeTexture] & getTexTargetFlag(pname)); return;
        case 0x0b32:*params=64;return; /* MAX_LIST_NESTING */
        case 0x0b33:*params=currentRenderer->listBase;return;
        case GL_SHADER_COMPILER:*params=GL_TRUE;return;
        case GL_NUM_SHADER_BINARY_FORMATS:*params=0;return;
        case GL_SHADER_BINARY_FORMATS:return;
        case GL_NUM_COMPRESSED_TEXTURE_FORMATS:*params=4;return;
        case GL_COMPRESSED_TEXTURE_FORMATS:
            for(unsigned i=0;i<4;i++)params[i]=GL_COMPRESSED_RGB_S3TC_DXT1_EXT+i;
            return;
        case GL_ALPHA_TEST_FUNC:*params=currentRenderer->state.alphaTest.func;return;
        case GL_ALPHA_TEST_REF:*params=currentRenderer->state.alphaTest.ref;return;
        case GL_STEREO:case GL_AUX_BUFFERS:*params=0;return;
        case GL_DOUBLEBUFFER:*params=currentRenderer->doubleBuffered;return;
        case GL_MAX_VERTEX_ATTRIBS:*params=MAX_GENERIC_VERTEX_ATTRIBS;return;
        case GL_ALPHA_TEST:*params=currentRenderer->state.alphaTest.enabled;return;
        case GL_LIGHTING:*params=currentRenderer->state.lighting;return;
        case GL_FOG:*params=currentRenderer->state.fog.enabled;return;
        case GL_MATRIX_MODE: *params = GL_MODELVIEW + currentRenderer->matrixIndex; return;
        case GL_CLAMP_READ_COLOR:*params=currentRenderer->state.clampReadColor;return;
        case GL_COLOR_SUM:*params=currentRenderer->state.colorSum;return;
        case GL_SECONDARY_COLOR_ARRAY:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].state!=0;return;
        case GL_FOG_COORDINATE_ARRAY:*params=currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].state!=0;return;
        case GL_SECONDARY_COLOR_ARRAY_SIZE:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].size?currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].size:3;return;
        case GL_SECONDARY_COLOR_ARRAY_TYPE:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].type?currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].type:GL_FLOAT;return;
        case GL_FOG_COORDINATE_ARRAY_TYPE:*params=currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].type?currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].type:GL_FLOAT;return;
        case GL_SECONDARY_COLOR_ARRAY_STRIDE:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].stride;return;
        case GL_FOG_COORDINATE_ARRAY_STRIDE:*params=currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].stride;return;
        case GL_SECONDARY_COLOR_ARRAY_BUFFER_BINDING:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].boundArrayBuffer;return;
        case GL_FOG_COORDINATE_ARRAY_BUFFER_BINDING:*params=currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].boundArrayBuffer;return;
        case GL_FOG_COORDINATE_SOURCE:*params=currentRenderer->state.fogCoordSource;return;
        case GL_PRIMITIVE_RESTART:*params=currentRenderer->state.primitiveRestart;return;
        case GL_PRIMITIVE_RESTART_FIXED_INDEX:*params=currentRenderer->state.primitiveRestartFixed;return;
        case GL_PRIMITIVE_RESTART_INDEX:*params=(GLint)currentRenderer->state.restartIndex;return;
        case GL_CURRENT_PROGRAM: *params = currentRenderer->clientState.program ? currentRenderer->clientState.program->id : 0; return;
        case GL_MAJOR_VERSION:*params=currentRenderer->apiMajor;return;
        case GL_MINOR_VERSION:*params=currentRenderer->apiMinor;return;
        case GL_CONTEXT_PROFILE_MASK:*params=currentRenderer->apiProfile;return;
        case 0x8e4f:*params=currentRenderer->provokingFirst?0x8e4d:0x8e4e;return;
        case GL_CONTEXT_FLAGS:*params=currentRenderer->apiFlags;return;
        case GL_NUM_EXTENSIONS:getGLExtensions(params);return;
        case GL_MAX_TEXTURE_UNITS:case GL_MAX_TEXTURE_COORDS:*params=MAX_TEXTURES;return;
        case GL_MAX_TEXTURE_IMAGE_UNITS:*params=currentRenderer->fragmentTextureUnits;return;
        case GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS:*params=currentRenderer->textureUnitCount;return;
        case GL_MAX_LIGHTS:*params=MAX_LIGHTS;return;
        case GL_MAX_MODELVIEW_STACK_DEPTH:*params=32;return;
        case GL_MAX_PROJECTION_STACK_DEPTH:case GL_MAX_TEXTURE_STACK_DEPTH:*params=2;return;
        case GL_TEXTURE_BINDING_1D:case GL_TEXTURE_BINDING_2D:case GL_TEXTURE_BINDING_3D:case GL_TEXTURE_BINDING_CUBE_MAP:
            *params=GLTexture_getBindingId(getTexTargetForBinding(pname));return;
        case GL_VIEWPORT:case GL_SCISSOR_BOX:
            GLRenderer_getParamsv(currentRenderer,pname,GL_INT,params);return;
        case GL_RED_BITS:case GL_GREEN_BITS:case GL_BLUE_BITS:case GL_ALPHA_BITS:
        case GL_DEPTH_BITS:case GL_STENCIL_BITS:{
            GLuint bound=currentRenderer->clientState.framebuffer[1];
            if(bound!=gd_default_framebuffer(GL_DRAW_FRAMEBUFFER)){glGetIntegerv(pname,params);return;}
            GLenum attachment=bound?GL_COLOR_ATTACHMENT0:GL_BACK;
            GLenum size;
            switch(pname){
            case GL_RED_BITS:size=GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE;break;
            case GL_GREEN_BITS:size=GL_FRAMEBUFFER_ATTACHMENT_GREEN_SIZE;break;
            case GL_BLUE_BITS:size=GL_FRAMEBUFFER_ATTACHMENT_BLUE_SIZE;break;
            case GL_ALPHA_BITS:size=GL_FRAMEBUFFER_ATTACHMENT_ALPHA_SIZE;break;
            case GL_DEPTH_BITS:attachment=bound?GL_DEPTH_ATTACHMENT:GL_DEPTH;size=GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE;break;
            default:attachment=bound?GL_STENCIL_ATTACHMENT:GL_STENCIL;size=GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE;break;
            }
            glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,attachment,size,params);
            return;
        }
        case GL_UNPACK_LSB_FIRST:case GL_PACK_LSB_FIRST:case GL_PACK_SWAP_BYTES:*params=0;return;
        case GL_POLYGON_MODE:params[0]=params[1]=(GLint)currentRenderer->state.polygonMode;return;
        case GL_DRAW_FRAMEBUFFER_BINDING:glGetIntegerv(pname,params);if((GLuint)*params==gd_default_framebuffer(GL_DRAW_FRAMEBUFFER))*params=0;return;
        case GL_READ_FRAMEBUFFER_BINDING:glGetIntegerv(pname,params);if((GLuint)*params==gd_default_framebuffer(GL_READ_FRAMEBUFFER))*params=0;return;
        case GL_ARRAY_BUFFER_BINDING:case GL_ELEMENT_ARRAY_BUFFER_BINDING:
            GLRenderer_restoreImmediateState(currentRenderer);
            glGetIntegerv(pname,params);return;
        case GL_PROGRAM_ERROR_POSITION_ARB: if (params) *params = -1; return;
        case GL_BLEND: case GL_BLEND_SRC: case GL_BLEND_DST: case GL_DEPTH_TEST: case GL_DEPTH_FUNC:
        case GL_DEPTH_WRITEMASK: case GL_DEPTH_CLEAR_VALUE: case GL_DEPTH_RANGE: case GL_CULL_FACE:
        case GL_SCISSOR_TEST: case GL_STENCIL_TEST: case GL_STENCIL_FUNC: case GL_STENCIL_REF:
        case GL_STENCIL_VALUE_MASK: case GL_STENCIL_WRITEMASK: case GL_STENCIL_FAIL:
        case GL_STENCIL_PASS_DEPTH_FAIL: case GL_STENCIL_PASS_DEPTH_PASS: case GL_STENCIL_CLEAR_VALUE:
        case GL_COLOR_CLEAR_VALUE: case GL_COLOR_WRITEMASK:
            GLRenderer_getParamsv(currentRenderer,pname,GL_INT,params);return;
        default: glGetIntegerv(pname, params); return;
    }
}
API(void,glGetBooleanv,(GLenum pname,GLboolean* params)){
    if(!state_change())return;
    if(currentRenderer && pname==GL_UNPACK_SWAP_BYTES){*params=currentRenderer->unpackSwapBytes;return;}
    if(pname>=GL_TEXTURE_GEN_S&&pname<=GL_TEXTURE_GEN_Q){*params=!!(currentRenderer->state.texGen[currentRenderer->clientState.activeTexture].enabled&(1u<<(pname-GL_TEXTURE_GEN_S)));return;}
    switch(pname){
    case GL_UNPACK_LSB_FIRST:case GL_PACK_LSB_FIRST:case GL_PACK_SWAP_BYTES:*params=GL_FALSE;return;
    case GL_POLYGON_MODE:params[0]=params[1]=GL_TRUE;return;
    case GL_TEXTURE_1D: case GL_TEXTURE_2D: case GL_TEXTURE_3D:
    case GL_TEXTURE_CUBE_MAP: case GL_TEXTURE_RECTANGLE:
        *params = !!(currentRenderer->state.enabledTextures[currentRenderer->clientState.activeTexture] & getTexTargetFlag(pname)); return;
    case 0x0b32:*params=64;return; /* MAX_LIST_NESTING */
        case 0x0b33:*params=currentRenderer->listBase;return;
        case GL_SHADER_COMPILER:*params=GL_TRUE;return;
    case GL_NUM_SHADER_BINARY_FORMATS:*params=0;return;
    case GL_SHADER_BINARY_FORMATS:return;
    case GL_ALPHA_TEST:*params=currentRenderer->state.alphaTest.enabled;return;
    case GL_LIGHTING:*params=currentRenderer->state.lighting;return;
    case GL_FOG:*params=currentRenderer->state.fog.enabled;return;
    case GL_DOUBLEBUFFER:*params=currentRenderer->doubleBuffered;return;
    case GL_CLAMP_READ_COLOR:*params=currentRenderer->state.clampReadColor!=GL_FALSE;return;
    case GL_COLOR_SUM:*params=currentRenderer->state.colorSum;return;
    case GL_FOG_COORDINATE_ARRAY:*params=currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].state!=0;return;
    case GL_SECONDARY_COLOR_ARRAY:*params=currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].state!=0;return;
    case GL_PRIMITIVE_RESTART:*params=currentRenderer->state.primitiveRestart;return;
    case GL_PRIMITIVE_RESTART_FIXED_INDEX:*params=currentRenderer->state.primitiveRestartFixed;return;
    case GL_VIEWPORT:case GL_SCISSOR_BOX:
        GLRenderer_getParamsv(currentRenderer,pname,GL_BOOL,params);return;
    case GL_BLEND: case GL_BLEND_SRC: case GL_BLEND_DST: case GL_DEPTH_TEST: case GL_DEPTH_FUNC:
        case GL_DEPTH_WRITEMASK: case GL_DEPTH_CLEAR_VALUE: case GL_DEPTH_RANGE: case GL_CULL_FACE:
        case GL_SCISSOR_TEST: case GL_STENCIL_TEST: case GL_STENCIL_FUNC: case GL_STENCIL_REF:
        case GL_STENCIL_VALUE_MASK: case GL_STENCIL_WRITEMASK: case GL_STENCIL_FAIL:
        case GL_STENCIL_PASS_DEPTH_FAIL: case GL_STENCIL_PASS_DEPTH_PASS: case GL_STENCIL_CLEAR_VALUE:
        case GL_COLOR_CLEAR_VALUE: case GL_COLOR_WRITEMASK:
            GLRenderer_getParamsv(currentRenderer,pname,GL_BOOL,params);return;
    default:glGetBooleanv(pname,params);return;}
}
API(void, glGetFloatv, (GLenum pname, GLfloat* params)) {
    if (!state_change()) return;
    if(currentRenderer && pname==GL_UNPACK_SWAP_BYTES){*params=currentRenderer->unpackSwapBytes;return;}
    if(pname>=GL_TEXTURE_GEN_S&&pname<=GL_TEXTURE_GEN_Q){*params=!!(currentRenderer->state.texGen[currentRenderer->clientState.activeTexture].enabled&(1u<<(pname-GL_TEXTURE_GEN_S)));return;}
    switch (pname) {
        case GL_UNPACK_LSB_FIRST:case GL_PACK_LSB_FIRST:case GL_PACK_SWAP_BYTES:*params=0.0f;return;
        case GL_POLYGON_MODE:params[0]=params[1]=(GLfloat)currentRenderer->state.polygonMode;return;
        case GL_TEXTURE_1D: case GL_TEXTURE_2D: case GL_TEXTURE_3D:
        case GL_TEXTURE_CUBE_MAP: case GL_TEXTURE_RECTANGLE:
            *params = !!(currentRenderer->state.enabledTextures[currentRenderer->clientState.activeTexture] & getTexTargetFlag(pname)); return;
        case GL_CLAMP_READ_COLOR:*params=(GLfloat)currentRenderer->state.clampReadColor;return;
        case GL_FOG_COORDINATE_SOURCE:*params=(GLfloat)currentRenderer->state.fogCoordSource;return;
        case 0x0b32:*params=64;return; /* MAX_LIST_NESTING */
        case 0x0b33:*params=currentRenderer->listBase;return;
        case GL_SHADER_COMPILER:*params=GL_TRUE;return;
        case GL_NUM_SHADER_BINARY_FORMATS:*params=0;return;
        case GL_SHADER_BINARY_FORMATS:return;
        case GL_ALPHA_TEST_REF:*params=currentRenderer->state.alphaTest.ref;return;
        case GL_MODELVIEW_MATRIX: case GL_PROJECTION_MATRIX: case GL_TEXTURE_MATRIX:
        case GL_CURRENT_SECONDARY_COLOR: case GL_CURRENT_FOG_COORDINATE:
        case GL_CURRENT_COLOR: case GL_CURRENT_NORMAL: case GL_CURRENT_TEXTURE_COORDS:
            GLRenderer_getParamsv(currentRenderer,pname,GL_FLOAT,params); return;
        case GL_VIEWPORT:case GL_SCISSOR_BOX:
            GLRenderer_getParamsv(currentRenderer,pname,GL_FLOAT,params);return;
        default: glGetFloatv(pname,params); return;
    }
}
int gd_api_ready(void){return ready();}
int gd_api_state_change(void){return state_change();}
void gd_api_error_at(GLenum error, const char* operation) {
    if (currentRenderer && !currentRenderer->apiError && currentRenderer->profile.enabled &&
        currentRenderer->errorOriginMessages < 16) {
        currentRenderer->errorOriginMessages++;
        println("GladioSavedError operation=%s code=0x%04x", operation, error);
    }
    set_error(error);
}

API(const GLubyte*,glGetStringi,(GLenum name,GLuint index)){
    if(!state_change())return NULL;
    if(name!=GL_EXTENSIONS){set_error(GL_INVALID_ENUM);return NULL;}
    const char* e=gd_extension_at(index);if(!e)set_error(GL_INVALID_VALUE);return (const GLubyte*)e;
}
