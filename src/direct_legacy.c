#include "display_lists.h"
#include "direct_api.h"
#include "attrib_stack.h"
API(void,glAlphaFunc,(GLenum func,GLclampf ref)){
    GLclampf clamped=MAX(0,MIN(1,ref));
    if(GD_LIST_RECORD(GD_LIST_glAlphaFunc,(double[]){func,clamped},2))return;
    if(currentRenderer&&!currentRenderer->activeMesh&&func>=GL_NEVER&&func<=GL_ALWAYS&&
       currentRenderer->state.alphaTest.func==func&&currentRenderer->state.alphaTest.ref==clamped)return;
    if(!gd_api_state_change())return;if(func<GL_NEVER||func>GL_ALWAYS){gd_api_error(GL_INVALID_ENUM);return;}
    currentRenderer->state.alphaTest.func=func;currentRenderer->state.alphaTest.ref=clamped;
}
API(void,glShadeModel,(GLenum mode)){
    if(GD_LIST_RECORD(GD_LIST_glShadeModel,(double[]){mode},1))return;
if(gd_api_state_change()){if(mode!=GL_FLAT&&mode!=GL_SMOOTH){gd_api_error(GL_INVALID_ENUM);return;}currentRenderer->state.shadeModel=mode;}}
API(void,glPolygonMode,(GLenum face,GLenum mode)){
    if(!gd_api_state_change())return;if((face!=GL_FRONT&&face!=GL_BACK&&face!=GL_FRONT_AND_BACK)||(mode!=GL_FILL&&mode!=GL_LINE&&mode!=GL_POINT)){gd_api_error(GL_INVALID_ENUM);return;}currentRenderer->state.polygonMode=mode;
}
API(void,glColorMaterial,(GLenum face,GLenum mode)){
    if(GD_LIST_RECORD(GD_LIST_glColorMaterial,(double[]){face,mode},2))return;
    if(currentRenderer&&!currentRenderer->activeMesh&&currentRenderer->state.colorMaterial.face==face&&currentRenderer->state.colorMaterial.mode==mode)return;
    if(gd_api_state_change()){currentRenderer->state.colorMaterial.face=face;currentRenderer->state.colorMaterial.mode=mode;}
}
API(void,glMaterialfv,(GLenum face,GLenum pname,const GLfloat* p)){
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        double values[18] = {face,pname};
        for(unsigned i=0;i<(pname == GL_SHININESS ? 1 : 4);i++)values[i+2]=p[i];
        if(gd_list_record(GD_LIST_glMaterialfv,values,2+(pname == GL_SHININESS ? 1 : 4)))return;
    }
if(gd_api_state_change())GLRenderer_setMaterialParams(currentRenderer,face,pname,(void*)p);}
API(void,glMaterialf,(GLenum face,GLenum pname,GLfloat p)){if(pname!=GL_SHININESS){gd_api_error(GL_INVALID_ENUM);return;}api_glMaterialfv(face,pname,&p);}
API(void,glLightfv,(GLenum light,GLenum pname,const GLfloat* p)){
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        unsigned n=(pname==GL_AMBIENT||pname==GL_DIFFUSE||pname==GL_SPECULAR||pname==GL_POSITION)?4:(pname==GL_SPOT_DIRECTION?3:1);
        double values[6]={light,pname,0,0,0,0};
        for(unsigned i=0;i<n;i++)values[i+2]=p[i];
        if(gd_list_record(GD_LIST_glLightfv,values,6))return;
    }
    if(!gd_api_state_change())return;if(light<GL_LIGHT0||light>=GL_LIGHT0+MAX_LIGHTS){gd_api_error(GL_INVALID_ENUM);return;}GLRenderer_setLightParams(currentRenderer,light,pname,(void*)p);
}
API(void,glLightf,(GLenum light,GLenum pname,GLfloat p)){
    if(pname==GL_AMBIENT||pname==GL_DIFFUSE||pname==GL_SPECULAR||pname==GL_POSITION||pname==GL_SPOT_DIRECTION){gd_api_error(GL_INVALID_ENUM);return;}api_glLightfv(light,pname,&p);
}
API(void,glLightModelfv,(GLenum pname,const GLfloat* p)){
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        unsigned n=(pname==GL_LIGHT_MODEL_AMBIENT)?4:1;
        double values[5]={pname,0,0,0,0};
        for(unsigned i=0;i<n;i++)values[i+1]=p[i];
        if(gd_list_record(GD_LIST_glLightModelfv,values,5))return;
    }
    if(gd_api_state_change())GLRenderer_setLightModelParams(currentRenderer,pname,(GLfloat*)p);
}
API(void,glLightModelf,(GLenum pname,GLfloat p)){if(pname==GL_LIGHT_MODEL_AMBIENT){gd_api_error(GL_INVALID_ENUM);return;}api_glLightModelfv(pname,&p);}
API(void,glSecondaryColor3f,(GLfloat r,GLfloat g,GLfloat b)){
    if(gd_api_ready()){const float v[]={r,g,b,1};GLRenderer_setCurrentAttrib(currentRenderer,SECONDARY_COLOR_ARRAY_INDEX,v);}
}
API(void,glFogCoordf,(GLfloat f)){
    if(gd_api_ready())GLRenderer_setCurrentAttrib(currentRenderer,FOG_COORD_ARRAY_INDEX,&f);
}
API(void,glSecondaryColor3b,(GLbyte r,GLbyte g,GLbyte b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/127.f,-1.0),(GLfloat)MAX((double)g/127.f,-1.0),(GLfloat)MAX((double)b/127.f,-1.0));}
API(void,glSecondaryColor3bv,(const GLbyte* v)){api_glSecondaryColor3b(v[0],v[1],v[2]);}
API(void,glSecondaryColor3bEXT,(GLbyte r,GLbyte g,GLbyte b)){api_glSecondaryColor3b(r,g,b);}
API(void,glSecondaryColor3bvEXT,(const GLbyte* v)){api_glSecondaryColor3b(v[0],v[1],v[2]);}
API(void,glSecondaryColor3ub,(GLubyte r,GLubyte g,GLubyte b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/255.f,-1.0),(GLfloat)MAX((double)g/255.f,-1.0),(GLfloat)MAX((double)b/255.f,-1.0));}
API(void,glSecondaryColor3ubv,(const GLubyte* v)){api_glSecondaryColor3ub(v[0],v[1],v[2]);}
API(void,glSecondaryColor3ubEXT,(GLubyte r,GLubyte g,GLubyte b)){api_glSecondaryColor3ub(r,g,b);}
API(void,glSecondaryColor3ubvEXT,(const GLubyte* v)){api_glSecondaryColor3ub(v[0],v[1],v[2]);}
API(void,glSecondaryColor3s,(GLshort r,GLshort g,GLshort b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/32767.f,-1.0),(GLfloat)MAX((double)g/32767.f,-1.0),(GLfloat)MAX((double)b/32767.f,-1.0));}
API(void,glSecondaryColor3sv,(const GLshort* v)){api_glSecondaryColor3s(v[0],v[1],v[2]);}
API(void,glSecondaryColor3sEXT,(GLshort r,GLshort g,GLshort b)){api_glSecondaryColor3s(r,g,b);}
API(void,glSecondaryColor3svEXT,(const GLshort* v)){api_glSecondaryColor3s(v[0],v[1],v[2]);}
API(void,glSecondaryColor3us,(GLushort r,GLushort g,GLushort b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/65535.f,-1.0),(GLfloat)MAX((double)g/65535.f,-1.0),(GLfloat)MAX((double)b/65535.f,-1.0));}
API(void,glSecondaryColor3usv,(const GLushort* v)){api_glSecondaryColor3us(v[0],v[1],v[2]);}
API(void,glSecondaryColor3usEXT,(GLushort r,GLushort g,GLushort b)){api_glSecondaryColor3us(r,g,b);}
API(void,glSecondaryColor3usvEXT,(const GLushort* v)){api_glSecondaryColor3us(v[0],v[1],v[2]);}
API(void,glSecondaryColor3i,(GLint r,GLint g,GLint b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/2147483647.0,-1.0),(GLfloat)MAX((double)g/2147483647.0,-1.0),(GLfloat)MAX((double)b/2147483647.0,-1.0));}
API(void,glSecondaryColor3iv,(const GLint* v)){api_glSecondaryColor3i(v[0],v[1],v[2]);}
API(void,glSecondaryColor3iEXT,(GLint r,GLint g,GLint b)){api_glSecondaryColor3i(r,g,b);}
API(void,glSecondaryColor3ivEXT,(const GLint* v)){api_glSecondaryColor3i(v[0],v[1],v[2]);}
API(void,glSecondaryColor3ui,(GLuint r,GLuint g,GLuint b)){api_glSecondaryColor3f((GLfloat)MAX((double)r/4294967295.0,-1.0),(GLfloat)MAX((double)g/4294967295.0,-1.0),(GLfloat)MAX((double)b/4294967295.0,-1.0));}
API(void,glSecondaryColor3uiv,(const GLuint* v)){api_glSecondaryColor3ui(v[0],v[1],v[2]);}
API(void,glSecondaryColor3uiEXT,(GLuint r,GLuint g,GLuint b)){api_glSecondaryColor3ui(r,g,b);}
API(void,glSecondaryColor3uivEXT,(const GLuint* v)){api_glSecondaryColor3ui(v[0],v[1],v[2]);}
API(void,glSecondaryColor3d,(GLdouble r,GLdouble g,GLdouble b)){api_glSecondaryColor3f((GLfloat)r,(GLfloat)g,(GLfloat)b);}
API(void,glSecondaryColor3dv,(const GLdouble* v)){api_glSecondaryColor3d(v[0],v[1],v[2]);}
API(void,glSecondaryColor3dEXT,(GLdouble r,GLdouble g,GLdouble b)){api_glSecondaryColor3d(r,g,b);}
API(void,glSecondaryColor3dvEXT,(const GLdouble* v)){api_glSecondaryColor3d(v[0],v[1],v[2]);}
API(void,glSecondaryColor3fv,(const GLfloat* v)){api_glSecondaryColor3f(v[0],v[1],v[2]);}
API(void,glSecondaryColor3fEXT,(GLfloat r,GLfloat g,GLfloat b)){api_glSecondaryColor3f(r,g,b);}
API(void,glSecondaryColor3fvEXT,(const GLfloat* v)){api_glSecondaryColor3f(v[0],v[1],v[2]);}
API(void,glFogCoordfv,(const GLfloat* v)){api_glFogCoordf(*v);}
API(void,glFogCoordfEXT,(GLfloat f)){api_glFogCoordf(f);}
API(void,glFogCoordfvEXT,(const GLfloat* v)){api_glFogCoordf(*v);}
API(void,glFogCoordd,(GLdouble f)){api_glFogCoordf((GLfloat)f);}
API(void,glFogCoorddv,(const GLdouble* v)){api_glFogCoordd(*v);}
API(void,glFogCoorddEXT,(GLdouble f)){api_glFogCoordd(f);}
API(void,glFogCoorddvEXT,(const GLdouble* v)){api_glFogCoordd(*v);}
API(void,glFogfv,(GLenum pname,const GLfloat* p)){
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        unsigned n=(pname==GL_FOG_COLOR)?4:1;
        double values[5]={pname,0,0,0,0};
        for(unsigned i=0;i<n;i++)values[i+1]=p[i];
        if(gd_list_record(GD_LIST_glFogfv,values,5))return;
    }
    if(currentRenderer && !currentRenderer->activeMesh) {
        bool same=false;
        if(pname==GL_FOG_MODE)same=(currentRenderer->state.fog.mode==(GLenum)p[0]);
        else if(pname==GL_FOG_DENSITY)same=(currentRenderer->state.fog.density==p[0]);
        else if(pname==GL_FOG_START)same=(currentRenderer->state.fog.start==p[0]);
        else if(pname==GL_FOG_END)same=(currentRenderer->state.fog.end==p[0]);
        else if(pname==GL_FOG_COLOR)same=!memcmp(currentRenderer->state.fog.color,p,sizeof(currentRenderer->state.fog.color));
        if(same)return;
    }
    if(gd_api_state_change())GLRenderer_setFogParams(currentRenderer,pname,(GLfloat*)p);
}
API(void,glFogf,(GLenum pname,GLfloat p)){if(pname==GL_FOG_COLOR){gd_api_error(GL_INVALID_ENUM);return;}api_glFogfv(pname,&p);}
API(void,glFogi,(GLenum pname,GLint p)){api_glFogf(pname,p);}
API(void,glFogiv,(GLenum pname,const GLint* p)){float f[4];int count=pname==GL_FOG_COLOR?4:1;for(int i=0;i<count;i++)f[i]=pname==GL_FOG_COLOR?(float)p[i]/INT_MAX:p[i];api_glFogfv(pname,f);}
API(void,glTexEnvfv,(GLenum target,GLenum pname,const GLfloat* p)){
    if(currentRenderer && currentRenderer->compilingList && !currentRenderer->listReplayDepth) {
        unsigned n=(pname==GL_TEXTURE_ENV_COLOR)?4:1;
        double values[6]={target,pname,0,0,0,0};
        for(unsigned i=0;i<n;i++)values[i+2]=p[i];
        if(gd_list_record(GD_LIST_glTexEnvfv,values,6))return;
    }
    if(currentRenderer && !currentRenderer->activeMesh && pname==GL_TEXTURE_ENV_MODE) {
        GLenum param=(GLenum)p[0];
        if(param==GL_BLEND)param=GL_INTERPOLATE;
        if((param==GL_MODULATE||param==GL_REPLACE||param==GL_DECAL||param==GL_INTERPOLATE||param==GL_ADD||param==GL_COMBINE) &&
           currentRenderer->state.texEnv[currentRenderer->clientState.activeTexture].mode==param)return;
    }
    if(gd_api_state_change())GLRenderer_setTexEnvParams(currentRenderer,target,pname,(GLfloat*)p);
}
API(void,glTexEnvf,(GLenum target,GLenum pname,GLfloat p)){if(pname==GL_TEXTURE_ENV_COLOR){gd_api_error(GL_INVALID_ENUM);return;}api_glTexEnvfv(target,pname,&p);}
API(void,glTexEnvi,(GLenum target,GLenum pname,GLint p)){api_glTexEnvf(target,pname,p);}
API(void,glTexEnviv,(GLenum target,GLenum pname,const GLint* p)){float f[4];int count=pname==GL_TEXTURE_ENV_COLOR?4:1;for(int i=0;i<count;i++)f[i]=pname==GL_TEXTURE_ENV_COLOR?(float)p[i]/INT_MAX:p[i];api_glTexEnvfv(target,pname,f);}
static bool query_tex_env(GLenum target, GLenum pname, GLfloat* out, int* count, bool is_int) {
    if (!gd_api_state_change()) return false;
    if (pname == GL_TEXTURE_LOD_BIAS) {
        if (target != GL_TEXTURE_FILTER_CONTROL) { gd_api_error(GL_INVALID_ENUM); return false; }
    } else if (target != GL_TEXTURE_ENV) {
        gd_api_error(GL_INVALID_ENUM); return false;
    }
    const TexEnv* env = &currentRenderer->state.texEnv[currentRenderer->clientState.activeTexture];
    *count = 1;
    switch (pname) {
        case GL_TEXTURE_ENV_MODE:
            out[0] = (GLfloat)(env->mode == GL_INTERPOLATE ? GL_BLEND : env->mode);
            return true;
        case GL_TEXTURE_ENV_COLOR:
            *count = 4;
            for (int i = 0; i < 4; i++) out[i] = env->color[i];
            (void)is_int;
            return true;
        case GL_RGB_SCALE: out[0] = env->rgbaScale[0]; return true;
        case GL_ALPHA_SCALE: out[0] = env->rgbaScale[1]; return true;
        case GL_COMBINE_RGB: out[0] = (GLfloat)env->combineRGBA[0]; return true;
        case GL_COMBINE_ALPHA: out[0] = (GLfloat)env->combineRGBA[1]; return true;
        case GL_SOURCE0_RGB: out[0] = (GLfloat)env->sourceRGBA[0]; return true;
        case GL_SOURCE1_RGB: out[0] = (GLfloat)env->sourceRGBA[1]; return true;
        case GL_SOURCE2_RGB: out[0] = (GLfloat)env->sourceRGBA2[0]; return true;
        case GL_SOURCE0_ALPHA: out[0] = (GLfloat)env->sourceRGBA[2]; return true;
        case GL_SOURCE1_ALPHA: out[0] = (GLfloat)env->sourceRGBA[3]; return true;
        case GL_SOURCE2_ALPHA: out[0] = (GLfloat)env->sourceRGBA2[1]; return true;
        case GL_OPERAND0_RGB: out[0] = (GLfloat)env->operandRGBA[0]; return true;
        case GL_OPERAND1_RGB: out[0] = (GLfloat)env->operandRGBA[1]; return true;
        case GL_OPERAND2_RGB: out[0] = (GLfloat)env->operandRGBA2[0]; return true;
        case GL_OPERAND0_ALPHA: out[0] = (GLfloat)env->operandRGBA[2]; return true;
        case GL_OPERAND1_ALPHA: out[0] = (GLfloat)env->operandRGBA[3]; return true;
        case GL_OPERAND2_ALPHA: out[0] = (GLfloat)env->operandRGBA2[1]; return true;
        case GL_TEXTURE_LOD_BIAS: out[0] = env->lodBias; return true;
        default: gd_api_error(GL_INVALID_ENUM); return false;
    }
}
API(void,glGetTexEnvfv,(GLenum target,GLenum pname,GLfloat* params)){
    GLfloat out[4]; int count = 0;
    if (!query_tex_env(target, pname, out, &count, false) || !params) return;
    for (int i = 0; i < count; i++) params[i] = out[i];
}
API(void,glGetTexEnviv,(GLenum target,GLenum pname,GLint* params)){
    GLfloat out[4]; int count = 0;
    if (!query_tex_env(target, pname, out, &count, true) || !params) return;
    if (pname == GL_TEXTURE_ENV_COLOR) {
        for (int i = 0; i < count; i++) {
            float c = out[i] < -1.0f ? -1.0f : (out[i] > 1.0f ? 1.0f : out[i]);
            params[i] = (GLint)(c * (float)INT_MAX);
        }
    } else {
        for (int i = 0; i < count; i++) params[i] = (GLint)out[i];
    }
}
API(void,glTexCoord4f,(GLfloat s,GLfloat t,GLfloat r,GLfloat q)){
    if(GD_LIST_RECORD(GD_LIST_glTexCoord2f,(double[]){s,t},2))return;
    if(gd_api_ready()){const float v[]={s,t,r,q};GLRenderer_setCurrentAttrib(currentRenderer,TEXCOORD_ARRAY_INDEX,v);}
}
API(void,glMultiTexCoord4f,(GLenum unit,GLfloat s,GLfloat t,GLfloat r,GLfloat q)){
    if(!gd_api_ready())return;if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+MAX_TEXTURES){gd_api_error(GL_INVALID_ENUM);return;}
    const float v[]={s,t,r,q};GLRenderer_setCurrentAttrib(currentRenderer,TEXCOORD_ARRAY_INDEX+unit-GL_TEXTURE0,v);
}
API(void,glPointSize,(GLfloat size)){if(gd_api_state_change()){if(size<=0){gd_api_error(GL_INVALID_VALUE);return;}currentRenderer->state.point.size=size;}}
API(void,glPointParameterfv,(GLenum pname,const GLfloat* p)){if(gd_api_state_change())GLRenderer_setPointParams(currentRenderer,pname,(void*)p);}
API(void,glPointParameterf,(GLenum pname,GLfloat p)){if(pname==GL_POINT_DISTANCE_ATTENUATION){gd_api_error(GL_INVALID_ENUM);return;}api_glPointParameterfv(pname,&p);}
API(void,glLoadMatrixd,(const GLdouble* p)){if(gd_api_state_change()){float* m=GLRenderer_getCurrentMatrix(currentRenderer);for(int i=0;i<16;i++)m[i]=p[i];}}
API(void,glMultMatrixd,(const GLdouble* p)){if(gd_api_state_change()){float m[16];for(int i=0;i<16;i++)m[i]=p[i];float* current=GLRenderer_getCurrentMatrix(currentRenderer);mat4_multiply(current,current,m);}}
/* Desktop transpose entry points use the same column-major matrix stack. */
#define TRANSPOSE_MATRIX(NAME, TYPE, MULTIPLY) \
API(void, NAME, (const TYPE* p)) { \
    if (!gd_api_state_change()) return; \
    float m[16]; \
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) m[4*i+j]=p[4*j+i]; \
    float* current=GLRenderer_getCurrentMatrix(currentRenderer); \
    if (MULTIPLY) mat4_multiply(current,current,m); else memcpy(current,m,sizeof(m)); \
}
TRANSPOSE_MATRIX(glLoadTransposeMatrixf, GLfloat, 0)
TRANSPOSE_MATRIX(glLoadTransposeMatrixd, GLdouble, 0)
TRANSPOSE_MATRIX(glMultTransposeMatrixf, GLfloat, 1)
TRANSPOSE_MATRIX(glMultTransposeMatrixd, GLdouble, 1)
#undef TRANSPOSE_MATRIX

API(void,glPointParameteriv,(GLenum pname,const GLint* p)){
    if(!gd_api_state_change())return;
    if(pname==GL_POINT_SPRITE_COORD_ORIGIN){
        if(p[0]!=GL_LOWER_LEFT&&p[0]!=GL_UPPER_LEFT){gd_api_error(GL_INVALID_VALUE);return;}
        currentRenderer->state.point.spriteCoordOrigin=p[0];
        return;
    }
    if(pname!=GL_POINT_SIZE_MIN&&pname!=GL_POINT_SIZE_MAX&&pname!=GL_POINT_FADE_THRESHOLD_SIZE&&pname!=GL_POINT_DISTANCE_ATTENUATION){
        gd_api_error(GL_INVALID_ENUM);return;
    }
    GLfloat f[3]={p[0],0,0};
    if(pname==GL_POINT_DISTANCE_ATTENUATION){f[1]=p[1];f[2]=p[2];}
    else if(p[0]<0){gd_api_error(GL_INVALID_VALUE);return;}
    GLRenderer_setPointParams(currentRenderer,pname,f);
}
API(void,glPointParameteri,(GLenum pname,GLint p)){
    if(pname==GL_POINT_DISTANCE_ATTENUATION){gd_api_error(GL_INVALID_ENUM);return;}
    api_glPointParameteriv(pname,&p);
}
API(void,glFrustum,(GLdouble l,GLdouble r,GLdouble b,GLdouble t,GLdouble n,GLdouble f)){
    if(!gd_api_state_change())return;if(l==r||b==t||n==f||n<=0||f<=0){gd_api_error(GL_INVALID_VALUE);return;}
    float m[16];mat4_frustum(m,l,r,b,t,n,f);float* current=GLRenderer_getCurrentMatrix(currentRenderer);mat4_multiply(current,current,m);
}
API(void,glPushAttrib,(GLbitfield mask)){if(gd_api_state_change()&&gd_glx_require_unflipped("push-attrib")){GLX_CONTEXT_LOCK();AttribStack_push(mask);GLX_CONTEXT_UNLOCK();}}
API(void,glPopAttrib,(void)){if(gd_api_state_change()&&gd_glx_require_unflipped("pop-attrib")){GLX_CONTEXT_LOCK();AttribStack_pop();GLX_CONTEXT_UNLOCK();gd_collect_shared();}}
API(void,glRasterPos4f,(GLfloat x,GLfloat y,GLfloat z,GLfloat w)){if(gd_api_state_change())GLRenderer_setRasterPos(currentRenderer,true,x,y,z,w);}
API(void,glWindowPos3f,(GLfloat x,GLfloat y,GLfloat z)){if(gd_api_state_change())GLRenderer_setRasterPos(currentRenderer,false,x,y,z,1);}
API(void,glPixelZoom,(GLfloat x,GLfloat y)){if(gd_api_state_change())GLRenderer_setPixelZoom(currentRenderer,x,y);}
API(void,glDrawPixels,(GLsizei width,GLsizei height,GLenum format,GLenum type,const void* data)){
    if(gd_api_state_change()&&gd_glx_require_unflipped("draw-pixels")&&GLRenderer_shouldDraw(currentRenderer))GLRenderer_drawPixels(currentRenderer,width,height,format,type,(void*)data);
}
API(void,glGetDoublev,(GLenum pname,GLdouble* params)){
    if(!gd_api_state_change())return;
    if(currentRenderer && pname==GL_UNPACK_SWAP_BYTES){*params=currentRenderer->unpackSwapBytes;return;}
    float values[16]={0};
    if(pname>=GL_TEXTURE_GEN_S&&pname<=GL_TEXTURE_GEN_Q){*params=!!(currentRenderer->state.texGen[currentRenderer->clientState.activeTexture].enabled&(1u<<(pname-GL_TEXTURE_GEN_S)));return;}
    switch(pname){case GL_MODELVIEW_MATRIX:case GL_PROJECTION_MATRIX:case GL_TEXTURE_MATRIX:
        GLRenderer_getParamsv(currentRenderer,pname,GL_FLOAT,values);for(int i=0;i<16;i++)params[i]=values[i];break;
        case GL_VIEWPORT:case GL_SCISSOR_BOX:{
            GLint v[4];glGetIntegerv(pname,v);v[1]=gd_clip_y(currentRenderer->clipHeight,v[1],v[3]);
            for(int i=0;i<4;i++)params[i]=v[i];break;}
        case GL_UNPACK_LSB_FIRST:case GL_PACK_LSB_FIRST:case GL_PACK_SWAP_BYTES:params[0]=0.0;break;
        case GL_POLYGON_MODE:params[0]=params[1]=(GLdouble)currentRenderer->state.polygonMode;break;
        default:glGetFloatv(pname,values);params[0]=values[0];break;}
}
API(GLboolean,glIsEnabled,(GLenum cap)){
    if(!gd_api_state_change())return 0;
    if(cap>=GL_TEXTURE_GEN_S&&cap<=GL_TEXTURE_GEN_Q)return !!(currentRenderer->state.texGen[currentRenderer->clientState.activeTexture].enabled&(1u<<(cap-GL_TEXTURE_GEN_S)));
    switch(cap){
    case GL_ALPHA_TEST:return currentRenderer->state.alphaTest.enabled;case GL_LIGHTING:return currentRenderer->state.lighting;
    case GL_PRIMITIVE_RESTART:return currentRenderer->state.primitiveRestart;
    case GL_PRIMITIVE_RESTART_FIXED_INDEX:return currentRenderer->state.primitiveRestartFixed;
    case GL_COLOR_SUM:return currentRenderer->state.colorSum;
    case GL_FOG_COORDINATE_ARRAY:return currentRenderer->clientState.vao->attribs[FOG_COORD_ARRAY_INDEX].state!=0;
    case GL_SECONDARY_COLOR_ARRAY:return currentRenderer->clientState.vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].state!=0;
    case GL_FOG:return currentRenderer->state.fog.enabled;case GL_COLOR_MATERIAL:return currentRenderer->state.colorMaterial.enabled;
    case GL_TEXTURE_1D:case GL_TEXTURE_2D:case GL_TEXTURE_3D:case GL_TEXTURE_RECTANGLE:case GL_TEXTURE_CUBE_MAP:
        return !!(currentRenderer->state.enabledTextures[currentRenderer->clientState.activeTexture]&getTexTargetFlag(cap));
    case GL_BLEND:
        if(currentRenderer->blendEnabledKnown)return currentRenderer->blendEnabled;
        currentRenderer->blendEnabled=glIsEnabled(cap)!=0;currentRenderer->blendEnabledKnown=true;return currentRenderer->blendEnabled;
    case GL_SCISSOR_TEST:return GLRenderer_scissorEnabled(currentRenderer);
    case GL_DEPTH_TEST:case GL_CULL_FACE:case GL_STENCIL_TEST:{
        uint32_t bit=cap==GL_DEPTH_TEST?1u:cap==GL_CULL_FACE?2u:4u;
        if(!(currentRenderer->capabilitiesKnown&bit)){GLboolean v=glIsEnabled(cap);currentRenderer->capabilitiesKnown|=bit;if(v)currentRenderer->capabilitiesEnabled|=bit;else currentRenderer->capabilitiesEnabled&=~bit;}
        return (currentRenderer->capabilitiesEnabled&bit)!=0;}
    default:return glIsEnabled(cap);}
}
API(void,glGenProgramsARB,(GLsizei n,GLuint* ids)){if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}for(int i=0;i<n;i++)ids[i]=ARBProgram_create()->id;}
API(void,glBindProgramARB,(GLenum target,GLuint id)){if(gd_api_state_change())ARBProgram_bind(target,id);}
API(void,glDeleteProgramsARB,(GLsizei n,const GLuint* ids)){if(!gd_api_state_change())return;for(int i=0;i<n;i++)ARBProgram_delete(ids[i]);}
API(void,glProgramStringARB,(GLenum target,GLenum format,GLsizei length,const void* text)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;if(length<0){gd_api_error(GL_INVALID_VALUE);return;}ARBProgram* p=ARBProgram_getBound(target);if(p)ARBProgram_setSource(p,format,(char*)text,length);
}
static bool arb_parameter_target(GLenum target) {
    if(target==GL_VERTEX_PROGRAM_ARB || target==GL_FRAGMENT_PROGRAM_ARB)return true;
    gd_api_error(GL_INVALID_ENUM);return false;
}
static bool arb_parameter_index(GLenum target,GLuint index) {
    if(!arb_parameter_target(target))return false;
    if(index<256)return true;
    gd_api_error(GL_INVALID_VALUE);return false;
}
API(void,glProgramEnvParameter4fARB,(GLenum target,GLuint index,GLfloat x,GLfloat y,GLfloat z,GLfloat w)){if(gd_api_state_change()&&arb_parameter_index(target,index))ARBProgram_setEnvParameter(target,index,x,y,z,w);}
API(void,glProgramLocalParameter4fARB,(GLenum target,GLuint index,GLfloat x,GLfloat y,GLfloat z,GLfloat w)){if(gd_api_state_change()&&arb_parameter_index(target,index)){ARBProgram* p=ARBProgram_getBound(target);if(p)ARBProgram_setLocalParameter(p,index,x,y,z,w);}}
API(void,glGetProgramivARB,(GLenum target,GLenum pname,GLint* value)){if(gd_api_state_change())ShaderConverter_getProgramiv(target,pname,value);}
extern void api_glReadPixels(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*) __asm__("glReadPixels");
API(void,glGetTexImage,(GLenum target,GLint level,GLenum format,GLenum type,void* data)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change()||!gd_glx_require_unflipped("get-tex-image"))return;
    GLenum native=parseTexTarget(target);
    if(native!=GL_TEXTURE_2D&&(native<GL_TEXTURE_CUBE_MAP_POSITIVE_X||native>GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)){gd_api_error(GL_INVALID_ENUM);return;}
    GLTexture* texture=GLTexture_getBound(target);
    if(level<0||level>30){gd_api_error(GL_INVALID_VALUE);return;}
    if(!texture||!texture->width||!texture->height){gd_api_error(GL_INVALID_OPERATION);return;}
    if(native!=GL_TEXTURE_2D&&(native<GL_TEXTURE_CUBE_MAP_POSITIVE_X||native>GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)){gd_api_error(GL_INVALID_ENUM);return;}
    GLint previous;GLuint fb,temp=0;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&previous);
    GDBCLevel* bc=gd_bc_level(texture,native,level);
    int w=bc?bc->width:MAX(1,texture->width>>level),h=bc?bc->height:MAX(1,texture->height>>level);
    GLuint image=texture->id;GLenum imageTarget=native;int imageLevel=level;
    if(bc&&bc->native){
        void* blocks=gd_bc_read(bc);if(!blocks){gd_api_error(GL_INVALID_OPERATION);return;}
        void* rgba=decompressTexImage2D(bc->format,w,h,blocks,h>=128?gd_decode_pool():NULL);free(blocks);
        if(!rgba){gd_api_error(GL_OUT_OF_MEMORY);return;}
        GLenum names[]={GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_PIXEL_UNPACK_BUFFER_BINDING,GL_TEXTURE_BINDING_2D};
        GLint old[6];for(int i=0;i<6;i++)glGetIntegerv(names[i],&old[i]);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);for(int i=0;i<4;i++)glPixelStorei(names[i],i?0:1);
        glGenTextures(1,&temp);glBindTexture(GL_TEXTURE_2D,temp);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);free(rgba);
        glBindTexture(GL_TEXTURE_2D,old[5]);for(int i=0;i<4;i++)glPixelStorei(names[i],old[i]);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,old[4]);
        image=temp;imageTarget=GL_TEXTURE_2D;imageLevel=0;
    }
    /* GLES framebuffer completeness can depend on the texture's base level.
       Isolate the requested mip without requiring the rest of the chain. */
    GLenum bindingTarget=(imageTarget>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&imageTarget<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D;
    GLint base=0,max=0;bool isolated=!temp;
    if(isolated){
        glGetTexParameteriv(bindingTarget,GL_TEXTURE_BASE_LEVEL,&base);
        glGetTexParameteriv(bindingTarget,GL_TEXTURE_MAX_LEVEL,&max);
        glTexParameteri(bindingTarget,GL_TEXTURE_BASE_LEVEL,imageLevel);
        glTexParameteri(bindingTarget,GL_TEXTURE_MAX_LEVEL,imageLevel);
    }
    glGenFramebuffers(1,&fb);glBindFramebuffer(GL_READ_FRAMEBUFFER,fb);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,imageTarget,image,imageLevel);
    if(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE)
        api_glReadPixels(0,0,w,h,format,type,data);
    else gd_api_error(GL_INVALID_OPERATION);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,previous);glDeleteFramebuffers(1,&fb);
    if(isolated){glTexParameteri(bindingTarget,GL_TEXTURE_BASE_LEVEL,base);glTexParameteri(bindingTarget,GL_TEXTURE_MAX_LEVEL,max);}
    if(temp)glDeleteTextures(1,&temp);
}
API(void,glGetCompressedTexImage,(GLenum target,GLint level,void* data)){
    if(!gd_api_state_change())return;
    if(level<0||level>30){gd_api_error(GL_INVALID_VALUE);return;}
    GLenum native=parseTexTarget(target);
    bool volume=native==GL_TEXTURE_3D||native==GL_TEXTURE_2D_ARRAY||native==GL_TEXTURE_CUBE_MAP_ARRAY;
    if(native!=GL_TEXTURE_2D&&!volume&&(native<GL_TEXTURE_CUBE_MAP_POSITIVE_X||native>GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)){gd_api_error(GL_INVALID_ENUM);return;}
    GLTexture* t=GLTexture_getBound(target);
    GDBCLevel* bc=gd_bc_level(t,native,level);
    if(bc&&bc->native){
        size_t size=(size_t)getCompressedImageSize(bc->format,bc->width,bc->height,0)*(size_t)MAX(1,bc->depth);
        GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
        if(pbo){
            if((uintptr_t)data>(uint64_t)pbo->size||size>(uint64_t)pbo->size-(uintptr_t)data||!gd_bc_read_pbo(bc,pbo->id,(GLintptr)data))gd_api_error(GL_INVALID_OPERATION);
        }else{
            if(!data){gd_api_error(GL_INVALID_OPERATION);return;}
            void* blocks=gd_bc_read(bc);if(!blocks){gd_api_error(GL_INVALID_OPERATION);return;}
            memcpy(data,blocks,size);free(blocks);
        }
        return;
    }
    if(volume){gd_api_error(GL_INVALID_OPERATION);return;}
    if(!t||(t->originFormat!=GL_COMPRESSED_RGB_S3TC_DXT1_EXT&&t->originFormat!=GL_COMPRESSED_RGBA_S3TC_DXT1_EXT&&t->originFormat!=GL_COMPRESSED_RGBA_S3TC_DXT5_EXT)){gd_api_error(GL_INVALID_OPERATION);return;}
    int size=0;void* pixels=GLRenderer_getCompressedTexImage(currentRenderer,parseTexTarget(target),level,&size);
    if(pixels){GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);if(pbo)glBufferSubData(GL_PIXEL_PACK_BUFFER,(GLintptr)data,size,pixels);else if(data)memcpy(data,pixels,size);else gd_api_error(GL_INVALID_OPERATION);free(pixels);}
    else gd_api_error(GL_INVALID_OPERATION);
}
static void texture_level_parameter(GLenum target,GLint level,GLenum pname,GLint* value){
    if(level<0||level>30){gd_api_error(GL_INVALID_VALUE);return;}
    if(target==GL_PROXY_TEXTURE_2D){
        GLsizei w=currentRenderer->proxyTex2D[level].width;
        GLsizei h=currentRenderer->proxyTex2D[level].height;
        GLint fmt=currentRenderer->proxyTex2D[level].internalFormat;
        switch(pname){
        case GL_TEXTURE_WIDTH:*value=w;return;
        case GL_TEXTURE_HEIGHT:*value=h;return;
        case GL_TEXTURE_DEPTH:*value=w>0&&h>0?1:0;return;
        case GL_TEXTURE_INTERNAL_FORMAT:*value=fmt;return;
        case GL_TEXTURE_COMPRESSED:*value=GL_FALSE;return;
        case GL_TEXTURE_RED_SIZE:case GL_TEXTURE_GREEN_SIZE:
        case GL_TEXTURE_BLUE_SIZE:case GL_TEXTURE_ALPHA_SIZE:
            *value=(w>0&&h>0)?8:0;return;
        case GL_TEXTURE_RED_TYPE:case GL_TEXTURE_GREEN_TYPE:
        case GL_TEXTURE_BLUE_TYPE:case GL_TEXTURE_ALPHA_TYPE:
            *value=(w>0&&h>0)?GL_UNSIGNED_NORMALIZED:GL_NONE;return;
        default:*value=0;return;
        }
    }
    GLenum native=parseTexTarget(target);
    if(gd_snorm_level(GLTexture_getBound(target),native,level)) {
        if(pname==GL_TEXTURE_INTERNAL_FORMAT){*value=GL_RGBA8_SNORM;return;}
        if(pname>=GL_TEXTURE_RED_TYPE && pname<=GL_TEXTURE_ALPHA_TYPE){*value=GL_SIGNED_NORMALIZED;return;}
        if(pname==GL_TEXTURE_RED_SIZE || pname==GL_TEXTURE_GREEN_SIZE || pname==GL_TEXTURE_BLUE_SIZE || pname==GL_TEXTURE_ALPHA_SIZE){*value=8;return;}
    }
    GDBCLevel* bc=NULL;
    if(native==GL_TEXTURE_2D||native==GL_TEXTURE_3D||native==GL_TEXTURE_2D_ARRAY||native==GL_TEXTURE_CUBE_MAP_ARRAY||(native>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&native<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z))
        bc=gd_bc_level(GLTexture_getBound(target),native,level);
    if(bc){
        if(pname==GL_TEXTURE_INTERNAL_FORMAT){*value=bc->format;return;}
        if(pname==GL_TEXTURE_COMPRESSED){*value=GL_TRUE;return;}
        if(pname==GL_TEXTURE_COMPRESSED_IMAGE_SIZE){*value=getCompressedImageSize(bc->format,bc->width,bc->height,0)*MAX(1,bc->depth);return;}
    }
    if(pname==GL_TEXTURE_COMPRESSED_IMAGE_SIZE){gd_api_error(GL_INVALID_OPERATION);return;}
    glGetTexLevelParameteriv(native,level,pname,value);
}
API(void,glGetTexLevelParameteriv,(GLenum target,GLint level,GLenum pname,GLint* value)){
    if(gd_api_state_change())texture_level_parameter(target,level,pname,value);
}
API(void,glBindFragDataLocation,(GLuint id,GLuint index,const GLchar* name)){
    if(!gd_api_state_change())return;
    GLint maximum;
    glGetIntegerv(GL_MAX_DRAW_BUFFERS,&maximum);
    if(index>=(GLuint)maximum){gd_api_error(GL_INVALID_VALUE);return;}
    GLX_CONTEXT_LOCK();
    ShaderProgram* program=SparseArray_get(currentRenderer->clientState.programs,id);
    if(!program)gd_api_error(GL_INVALID_VALUE);
    else{
        char* replacement=strdup(name);
        if(replacement){
            for(int i=program->fragDataLocations.size-1;i>=0;i--){
                if(strcmp(program->fragDataLocations.entries[i].value,name)==0)
                    free(SparseArray_removeAt(&program->fragDataLocations,i));
            }
            free(SparseArray_get(&program->fragDataLocations,index));
            SparseArray_put(&program->fragDataLocations,index,replacement);
        }else gd_api_error(GL_OUT_OF_MEMORY);
    }
    GLX_CONTEXT_UNLOCK();
}
API(GLint,glGetFragDataLocation,(GLuint program,const GLchar* name)){
    return gd_api_state_change()?glGetFragDataLocation(program,name):-1;
}
API(void,glDeleteObjectARB,(GLuint id)){
    if(!gd_api_state_change())return;if(ShaderConverter_getShader(id))ShaderConverter_deleteShader(id);else ShaderConverter_deleteProgram(id);
}
API(GLuint,glGetHandleARB,(GLenum pname)){
    if(!gd_api_ready())return 0;if(pname!=0x8b40){gd_api_error(GL_INVALID_ENUM);return 0;}return currentRenderer->clientState.program?currentRenderer->clientState.program->id:0;
}
API(void,glGetObjectParameterivARB,(GLuint id,GLenum pname,GLint* value)){
    if(!gd_api_state_change())return;ShaderObject* shader=ShaderConverter_getShader(id);ShaderProgram* program=shader?NULL:ShaderConverter_getProgram(id);
    if(!shader&&!program){gd_api_error(GL_INVALID_VALUE);return;}
    if(pname==0x8b4e){*value=shader?0x8b48:0x8b40;return;}
    if(shader)ShaderConverter_getShaderiv(id,pname,value);else ShaderConverter_getProgramiv(id,pname,value);
}
API(void,glGetObjectParameterfvARB,(GLuint id,GLenum pname,GLfloat* value)){GLint v=0;api_glGetObjectParameterivARB(id,pname,&v);*value=v;}
API(void,glGetInfoLogARB,(GLuint id,GLsizei size,GLsizei* length,GLchar* text)){
    if(!gd_api_state_change())return;if(ShaderConverter_getShader(id))glGetShaderInfoLog(id,size,length,text);else glGetProgramInfoLog(id,size,length,text);
}
API(void,glMaterialiv,(GLenum face,GLenum pname,const GLint* p)){
    float f[4];bool color;int count=getGLCallParamsCount(pname,&color);for(int i=0;i<count;i++)f[i]=color?(float)p[i]/INT_MAX:p[i];api_glMaterialfv(face,pname,f);
}
API(void,glMateriali,(GLenum face,GLenum pname,GLint value)){api_glMaterialf(face,pname,value);}
API(void,glLightiv,(GLenum light,GLenum pname,const GLint* p)){
    float f[4];bool color;int count=getGLCallParamsCount(pname,&color);for(int i=0;i<count;i++)f[i]=color?(float)p[i]/INT_MAX:p[i];api_glLightfv(light,pname,f);
}
API(void,glLighti,(GLenum light,GLenum pname,GLint p)){api_glLightf(light,pname,p);}
API(void,glLightModeliv,(GLenum pname,const GLint* p)){
    float f[4];int count=pname==GL_LIGHT_MODEL_AMBIENT?4:1;for(int i=0;i<count;i++)f[i]=count==4?(float)p[i]/INT_MAX:p[i];api_glLightModelfv(pname,f);
}
API(void,glLightModeli,(GLenum pname,GLint p)){api_glLightModelf(pname,p);}
API(void,glRectf,(GLfloat x1,GLfloat y1,GLfloat x2,GLfloat y2)){
    if(!gd_api_state_change())return;GLRenderer_beginImmediate(currentRenderer,GL_QUADS);
    GLRenderer_addVertex(currentRenderer,x1,y1,0,1);GLRenderer_addVertex(currentRenderer,x2,y1,0,1);GLRenderer_addVertex(currentRenderer,x2,y2,0,1);GLRenderer_addVertex(currentRenderer,x1,y2,0,1);
    GLRenderer_endImmediate(currentRenderer);
}
API(GLboolean,glAreTexturesResident,(GLsizei n,const GLuint* ids,GLboolean* values)){
    if(!gd_api_state_change())return 0;if(n<0){gd_api_error(GL_INVALID_VALUE);return 0;}GLboolean all=1;
    for(int i=0;i<n;i++){GLTexture* t=GLTexture_get(ids[i]);values[i]=t->id!=0;all&=values[i];}return all;
}
API(void,glPrioritizeTextures,(GLsizei n,const GLuint* ids,const GLclampf* priorities)){(void)ids;(void)priorities;if(n<0)gd_api_error(GL_INVALID_VALUE);}
API(void,glGetPointerv,(GLenum pname,void** p)){
    if(!gd_api_state_change())return;unsigned index;
    if(pname==GL_DEBUG_CALLBACK_FUNCTION || pname==GL_DEBUG_CALLBACK_USER_PARAM){glGetPointerv(pname,p);return;}
    switch(pname){case GL_VERTEX_ARRAY_POINTER:index=POSITION_ARRAY_INDEX;break;case GL_COLOR_ARRAY_POINTER:index=COLOR_ARRAY_INDEX;break;case GL_NORMAL_ARRAY_POINTER:index=NORMAL_ARRAY_INDEX;break;case GL_SECONDARY_COLOR_ARRAY_POINTER:index=SECONDARY_COLOR_ARRAY_INDEX;break;case GL_FOG_COORDINATE_ARRAY_POINTER:index=FOG_COORD_ARRAY_INDEX;break;case GL_TEXTURE_COORD_ARRAY_POINTER:index=TEXCOORD_ARRAY_INDEX+currentRenderer->clientState.activeTexCoord;break;default:gd_api_error(GL_INVALID_ENUM);return;}
    *p=currentRenderer->clientState.vao->attribs[index].pointer;
}
API(void,glGetTexLevelParameterfv,(GLenum target,GLint level,GLenum pname,GLfloat* p)){if(gd_api_state_change()){GLint value=0;texture_level_parameter(target,level,pname,&value);*p=value;}}

API(void,glGetAttachedShaders,(GLuint id,GLsizei count,GLsizei* written,GLuint* ids)){
    if(!gd_api_state_change())return;if(count<0){gd_api_error(GL_INVALID_VALUE);return;}
    GLX_CONTEXT_LOCK();ShaderProgram* p=SparseArray_get(currentRenderer->clientState.programs,id);
    if(p){GLsizei n=MIN(count,p->attachedShaders.size);for(int i=0;i<n;i++)ids[i]=((ShaderObject*)p->attachedShaders.elements[i])->id;if(written)*written=n;}
    else gd_api_error(GL_INVALID_VALUE);GLX_CONTEXT_UNLOCK();
}

/* EXT_gpu_program_parameters: validate the entire range before changing it. */
API(void, glProgramLocalParameters4fvEXT,
    (GLenum target, GLuint index, GLsizei count, const GLfloat* params)) {
    if (!gd_api_state_change()) return;
    if (target != GL_VERTEX_PROGRAM_ARB && target != GL_FRAGMENT_PROGRAM_ARB) {
        gd_api_error(GL_INVALID_ENUM); return;
    }
    if (count < 0 || index >= 256 || (GLuint)count > 256 - index) {
        gd_api_error(GL_INVALID_VALUE); return;
    }
    ARBProgram* p = ARBProgram_getBound(target);
    if (!p) { gd_api_error(GL_INVALID_OPERATION); return; }
    for (GLsizei i = 0; i < count; ++i) {
        const GLfloat* v = params + (size_t)i * 4;
        ARBProgram_setLocalParameter(p, index + i, v[0], v[1], v[2], v[3]);
    }
}

API(void,glGetPointervKHR,(GLenum pname,void** params)){api_glGetPointerv(pname,params);}

API(void,glGetProgramEnvParameterfvARB,(GLenum target,GLuint index,GLfloat* params)) {
    if(!gd_api_state_change()||!arb_parameter_index(target,index))return;
    memcpy(params,currentRenderer->clientState.arbEnvParameters[indexOfGLTarget(target)][index],4*sizeof(*params));
}
API(void,glGetProgramLocalParameterfvARB,(GLenum target,GLuint index,GLfloat* params)) {
    if(!gd_api_state_change()||!arb_parameter_index(target,index))return;
    ARBProgram* p=ARBProgram_getBound(target);if(p)memcpy(params,p->localParameters[index],4*sizeof(*params));
    else memset(params,0,4*sizeof(*params));
}
API(void,glGetProgramEnvParameterdvARB,(GLenum target,GLuint index,GLdouble* params)) {
    if(!gd_api_state_change()||!arb_parameter_index(target,index))return;
    GLfloat* v=currentRenderer->clientState.arbEnvParameters[indexOfGLTarget(target)][index];
    for(unsigned i=0;i<4;i++)params[i]=v[i];
}
API(void,glGetProgramLocalParameterdvARB,(GLenum target,GLuint index,GLdouble* params)) {
    if(!gd_api_state_change()||!arb_parameter_index(target,index))return;
    ARBProgram* p=ARBProgram_getBound(target);
    for(unsigned i=0;i<4;i++)params[i]=p?p->localParameters[index][i]:0;
}
API(void,glGetProgramStringARB,(GLenum target,GLenum pname,void* text)) {
    if(!gd_api_state_change()||!arb_parameter_target(target))return;
    if(pname!=GL_PROGRAM_STRING_ARB){gd_api_error(GL_INVALID_ENUM);return;}
    ARBProgram* p=ARBProgram_getBound(target);
    if(p&&p->asmLength)memcpy(text,p->asmSource,p->asmLength);
}

API(void,glProgramEnvParameters4fvEXT,(GLenum target,GLuint index,GLsizei count,const GLfloat* params)) {
    if(!gd_api_state_change()||!arb_parameter_target(target))return;
    if(count<0||index>=256||(GLuint)count>256-index){gd_api_error(GL_INVALID_VALUE);return;}
    for(GLsizei i=0;i<count;i++) {
        const GLfloat* v=params+(size_t)i*4;
        ARBProgram_setEnvParameter(target,index+i,v[0],v[1],v[2],v[3]);
    }
}
