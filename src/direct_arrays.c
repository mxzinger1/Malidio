#include "direct_api.h"
#include <limits.h>
static GLVertexAttrib* attribute(unsigned index){return index<VERTEX_ATTRIB_COUNT?&currentRenderer->clientState.vao->attribs[index]:NULL;}
/* Conventional array state is not an input of a pure generic GLSL program. */
static bool uses_legacy_vertex(void){
    ShaderProgram* program=currentRenderer->clientState.program;
    return attribute(POSITION_ARRAY_INDEX)->state&&(!program||program->hasBuiltinAttributes);
}
static int type_size(GLenum t){switch(t){case GL_BYTE:case GL_UNSIGNED_BYTE:return 1;case GL_SHORT:case GL_UNSIGNED_SHORT:case GL_HALF_FLOAT:return 2;case GL_FIXED:case GL_INT:case GL_UNSIGNED_INT:case GL_FLOAT:return 4;case GL_DOUBLE:return 8;default:return 0;}}
static void pointer(unsigned index,int size,GLenum type,GLboolean normalized,GLsizei stride,const void* ptr){
    if(!gd_api_state_change())return;int bytes=type_size(type);
    if(!bytes||size<1||size>4||stride<0||index>=VERTEX_ATTRIB_COUNT){gd_api_error(GL_INVALID_VALUE);return;}
    GLX_CONTEXT_LOCK();GLVertexAttrib* a=attribute(index);a->size=size;a->type=type;a->stride=stride?stride:bytes*size;a->pointer=(void*)ptr;a->normalized=normalized;a->integer=false;a->separateBinding=false;a->relativeOffset=0;a->declaredStride=stride;
    GLBuffer* buffer=GLBuffer_getBound(GL_ARRAY_BUFFER);a->boundArrayBuffer=buffer?buffer->id:0;
    if(index>=GENERIC_VERTEX_ARRAY_INDEX) {
        unsigned k=index-GENERIC_VERTEX_ARRAY_INDEX;a->bindingIndex=k;
        GDVertexBinding* binding=&currentRenderer->clientState.vao->bindings[k];
        binding->buffer=a->boundArrayBuffer;binding->offset=(GLintptr)ptr;binding->stride=a->stride;
        gd_vertex_refresh_binding(currentRenderer->clientState.vao,k);
    }
    GLX_CONTEXT_UNLOCK();
}
API(void,glVertexPointer,(GLint size,GLenum type,GLsizei stride,const void* ptr)){pointer(POSITION_ARRAY_INDEX,size,type,0,stride,ptr);}
API(void,glColorPointer,(GLint size,GLenum type,GLsizei stride,const void* ptr)){pointer(COLOR_ARRAY_INDEX,size,type,1,stride,ptr);}
API(void,glNormalPointer,(GLenum type,GLsizei stride,const void* ptr)){pointer(NORMAL_ARRAY_INDEX,3,type,1,stride,ptr);}
API(void,glTexCoordPointer,(GLint size,GLenum type,GLsizei stride,const void* ptr)){if(gd_api_ready())pointer(TEXCOORD_ARRAY_INDEX+currentRenderer->clientState.activeTexCoord,size,type,0,stride,ptr);}
API(void,glSecondaryColorPointer,(GLint size,GLenum type,GLsizei stride,const void* ptr)){
    if(size!=3){gd_api_error(GL_INVALID_VALUE);return;}
    if(type!=GL_BYTE&&type!=GL_UNSIGNED_BYTE&&type!=GL_SHORT&&type!=GL_UNSIGNED_SHORT&&
       type!=GL_INT&&type!=GL_UNSIGNED_INT&&type!=GL_FLOAT&&type!=GL_DOUBLE){gd_api_error(GL_INVALID_ENUM);return;}
    pointer(SECONDARY_COLOR_ARRAY_INDEX,size,type,1,stride,ptr);
}
API(void,glFogCoordPointer,(GLenum type,GLsizei stride,const void* ptr)){
    if(type!=GL_FLOAT&&type!=GL_DOUBLE){gd_api_error(GL_INVALID_ENUM);return;}
    pointer(FOG_COORD_ARRAY_INDEX,1,type,0,stride,ptr);
}
API(void,glSecondaryColorPointerEXT,(GLint size,GLenum type,GLsizei stride,const void* ptr)){api_glSecondaryColorPointer(size,type,stride,ptr);}
API(void,glFogCoordPointerEXT,(GLenum type,GLsizei stride,const void* ptr)){api_glFogCoordPointer(type,stride,ptr);}
API(void,glEnableClientState,(GLenum array)){
    if(!gd_api_state_change())return;int index=GLClientState_getArrayIndex(array);
    if(index<0){gd_api_error(GL_INVALID_ENUM);return;}if(index==TEXCOORD_ARRAY_INDEX)index+=currentRenderer->clientState.activeTexCoord;
    GLVertexArrayObject_setAttribState(&currentRenderer->clientState,index,VERTEX_ATTRIB_LEGACY_ENABLED,false);
}
API(void,glDisableClientState,(GLenum array)){
    if(!gd_api_state_change())return;int index=GLClientState_getArrayIndex(array);
    if(index<0){gd_api_error(GL_INVALID_ENUM);return;}if(index==TEXCOORD_ARRAY_INDEX)index+=currentRenderer->clientState.activeTexCoord;
    GLVertexArrayObject_setAttribState(&currentRenderer->clientState,index,0,false);
}
API(void,glVertexAttribPointer,(GLuint index,GLint size,GLenum type,GLboolean norm,GLsizei stride,const void* ptr)){
    if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}pointer(GENERIC_VERTEX_ARRAY_INDEX+index,size,type,norm,stride,ptr);
}
API(void,glVertexAttribIPointer,(GLuint index,GLint size,GLenum type,GLsizei stride,const void* ptr)){
    if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    if(type!=GL_BYTE&&type!=GL_UNSIGNED_BYTE&&type!=GL_SHORT&&type!=GL_UNSIGNED_SHORT&&type!=GL_INT&&type!=GL_UNSIGNED_INT){gd_api_error(GL_INVALID_ENUM);return;}
    pointer(GENERIC_VERTEX_ARRAY_INDEX+index,size,type,GL_FALSE,stride,ptr);
    if(currentRenderer&&size>=1&&size<=4&&stride>=0)attribute(GENERIC_VERTEX_ARRAY_INDEX+index)->integer=true;
}
API(void,glEnableVertexAttribArray,(GLuint index)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    attribute(GENERIC_VERTEX_ARRAY_INDEX+index)->state=VERTEX_ATTRIB_ENABLED;
}
API(void,glDisableVertexAttribArray,(GLuint index)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    attribute(GENERIC_VERTEX_ARRAY_INDEX+index)->state=0;
}
API(void,glVertexAttribDivisor,(GLuint index,GLuint divisor)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}GLVertexArrayObject* vao=currentRenderer->clientState.vao;
    GLVertexAttrib* a=attribute(GENERIC_VERTEX_ARRAY_INDEX+index);
    a->bindingIndex=index;vao->bindings[index].divisor=divisor;
    a->divisor=divisor;
    if(a->separateBinding)gd_vertex_refresh_binding(vao,index);
}
API(void,glGetVertexAttribiv,(GLuint index,GLenum pname,GLint* params)){
    if(!gd_api_state_change())return;
    if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    GLVertexAttrib* attrib=attribute(GENERIC_VERTEX_ARRAY_INDEX+index);
    switch(pname){
    case GL_VERTEX_ATTRIB_ARRAY_DIVISOR:*params=attrib->divisor;return;
    case GL_VERTEX_ATTRIB_ARRAY_ENABLED:*params=attrib->state!=0;return;
    case GL_VERTEX_ATTRIB_ARRAY_SIZE:*params=attrib->size?attrib->size:4;return;
    case GL_VERTEX_ATTRIB_ARRAY_TYPE:*params=attrib->type?attrib->type:GL_FLOAT;return;
    case GL_VERTEX_ATTRIB_ARRAY_NORMALIZED:*params=attrib->normalized;return;
    case GL_VERTEX_ATTRIB_ARRAY_INTEGER:*params=attrib->integer;return;
    case GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING:*params=attrib->boundArrayBuffer;return;
    default:glGetVertexAttribiv(index,pname,params);return;
    }
}
API(void,glGetVertexAttribfv,(GLuint index,GLenum pname,GLfloat* params)){
    if(!gd_api_state_change())return;
    if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    if(pname==GL_VERTEX_ATTRIB_ARRAY_DIVISOR){
        *params=attribute(GENERIC_VERTEX_ARRAY_INDEX+index)->divisor;
    }else glGetVertexAttribfv(index,pname,params);
}
API(void,glVertexAttrib4f,(GLuint index,GLfloat x,GLfloat y,GLfloat z,GLfloat w)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    currentRenderer->fastConstantMask=0;currentRenderer->genericKind[index]=0;float* v=currentRenderer->genericValues[index];v[0]=x;v[1]=y;v[2]=z;v[3]=w;glVertexAttrib4f(index,x,y,z,w);
}
API(void, glVertexAttrib1f, (GLuint index, GLfloat x)) {
    api_glVertexAttrib4f(index, x, 0, 0, 1);
}

API(void, glVertexAttrib2f, (GLuint index, GLfloat x, GLfloat y)) {
    api_glVertexAttrib4f(index, x, y, 0, 1);
}

API(void, glVertexAttrib3f, (GLuint index, GLfloat x, GLfloat y, GLfloat z)) {
    api_glVertexAttrib4f(index, x, y, z, 1);
}

API(void, glVertexAttrib4Nub, (GLuint index, GLubyte x, GLubyte y, GLubyte z, GLubyte w)) {
    api_glVertexAttrib4f(index, x / 255.f, y / 255.f, z / 255.f, w / 255.f);
}

API(void, glVertexAttrib4Nubv, (GLuint index, const GLubyte* values)) {
    api_glVertexAttrib4Nub(index, values[0], values[1], values[2], values[3]);
}

static void set_normalized_attrib(GLuint index, const double values[4], double maximum) {
    float normalized[4];
    for (unsigned i = 0; i < 4; i++)
        normalized[i] = MAX(-1.0, values[i] / maximum);
    api_glVertexAttrib4f(index, normalized[0], normalized[1], normalized[2], normalized[3]);
}

API(void, glVertexAttrib4Nbv, (GLuint index, const GLbyte* values)) {
    double v[] = {values[0], values[1], values[2], values[3]};
    set_normalized_attrib(index, v, INT8_MAX);
}

API(void, glVertexAttrib4Nsv, (GLuint index, const GLshort* values)) {
    double v[] = {values[0], values[1], values[2], values[3]};
    set_normalized_attrib(index, v, INT16_MAX);
}

API(void, glVertexAttrib4Niv, (GLuint index, const GLint* values)) {
    double v[] = {values[0], values[1], values[2], values[3]};
    set_normalized_attrib(index, v, INT32_MAX);
}

API(void, glVertexAttrib4Nusv, (GLuint index, const GLushort* values)) {
    double v[] = {values[0], values[1], values[2], values[3]};
    set_normalized_attrib(index, v, UINT16_MAX);
}

API(void, glVertexAttrib4Nuiv, (GLuint index, const GLuint* values)) {
    double v[] = {values[0], values[1], values[2], values[3]};
    set_normalized_attrib(index, v, UINT32_MAX);
}

API(void, glGetVertexAttribdv, (GLuint index, GLenum pname, GLdouble* params)) {
    if (!gd_api_state_change())
        return;
    if (index >= MAX_GENERIC_VERTEX_ATTRIBS) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (pname == GL_CURRENT_VERTEX_ATTRIB) {
        GLfloat value[4];
        glGetVertexAttribfv(index, pname, value);
        for (unsigned i = 0; i < 4; i++)
            params[i] = value[i];
    } else {
        GLint value = 0;
        api_glGetVertexAttribiv(index, pname, &value);
        *params = value;
    }
}

API(void,glVertexAttrib4fv,(GLuint index,const GLfloat* v)){api_glVertexAttrib4f(index,v[0],v[1],v[2],v[3]);}
API(void,glVertexAttribI4iv,(GLuint index,const GLint* v)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    currentRenderer->fastConstantMask=0;currentRenderer->genericKind[index]=1;memcpy(currentRenderer->genericIntegers[index],v,16);glVertexAttribI4iv(index,v);
}
API(void,glVertexAttribI4uiv,(GLuint index,const GLuint* v)){
    if(!gd_api_state_change())return;if(index>=MAX_GENERIC_VERTEX_ATTRIBS){gd_api_error(GL_INVALID_VALUE);return;}
    currentRenderer->fastConstantMask=0;currentRenderer->genericKind[index]=2;memcpy(currentRenderer->genericIntegers[index],v,16);glVertexAttribI4uiv(index,v);
}
API(void,glVertexAttribI4i,(GLuint index,GLint x,GLint y,GLint z,GLint w)){GLint v[]={x,y,z,w};api_glVertexAttribI4iv(index,v);}
API(void,glVertexAttribI4ui,(GLuint index,GLuint x,GLuint y,GLuint z,GLuint w)){GLuint v[]={x,y,z,w};api_glVertexAttribI4uiv(index,v);}
API(void,glVertexAttribI1i,(GLuint index,GLint x)){api_glVertexAttribI4i(index,x,0,0,1);}
API(void,glVertexAttribI1iv,(GLuint index,const GLint* v)){api_glVertexAttribI4i(index,v[0],0,0,1);}
API(void,glVertexAttribI2i,(GLuint index,GLint x,GLint y)){api_glVertexAttribI4i(index,x,y,0,1);}
API(void,glVertexAttribI2iv,(GLuint index,const GLint* v)){api_glVertexAttribI4i(index,v[0],v[1],0,1);}
API(void,glVertexAttribI3i,(GLuint index,GLint x,GLint y,GLint z)){api_glVertexAttribI4i(index,x,y,z,1);}
API(void,glVertexAttribI3iv,(GLuint index,const GLint* v)){api_glVertexAttribI4i(index,v[0],v[1],v[2],1);}
API(void,glVertexAttribI1ui,(GLuint index,GLuint x)){api_glVertexAttribI4ui(index,x,0,0,1);}
API(void,glVertexAttribI1uiv,(GLuint index,const GLuint* v)){api_glVertexAttribI4ui(index,v[0],0,0,1);}
API(void,glVertexAttribI2ui,(GLuint index,GLuint x,GLuint y)){api_glVertexAttribI4ui(index,x,y,0,1);}
API(void,glVertexAttribI2uiv,(GLuint index,const GLuint* v)){api_glVertexAttribI4ui(index,v[0],v[1],0,1);}
API(void,glVertexAttribI3ui,(GLuint index,GLuint x,GLuint y,GLuint z)){api_glVertexAttribI4ui(index,x,y,z,1);}
API(void,glVertexAttribI3uiv,(GLuint index,const GLuint* v)){api_glVertexAttribI4ui(index,v[0],v[1],v[2],1);}
API(void,glVertexAttribI4bv,(GLuint index,const GLbyte* v)){api_glVertexAttribI4i(index,v[0],v[1],v[2],v[3]);}
API(void,glVertexAttribI4sv,(GLuint index,const GLshort* v)){api_glVertexAttribI4i(index,v[0],v[1],v[2],v[3]);}
API(void,glVertexAttribI4ubv,(GLuint index,const GLubyte* v)){api_glVertexAttribI4ui(index,v[0],v[1],v[2],v[3]);}
API(void,glVertexAttribI4usv,(GLuint index,const GLushort* v)){api_glVertexAttribI4ui(index,v[0],v[1],v[2],v[3]);}
API(void,glGenVertexArrays,(GLsizei n,GLuint* ids)){if(gd_api_state_change())glGenVertexArrays(n,ids);}
API(void,glBindVertexArray,(GLuint id)){
    if(!gd_api_state_change())return;
    GLRenderer_restoreImmediateState(currentRenderer);GLClientState* s=&currentRenderer->clientState;GLBuffer* bindings[MAX_BUFFER_TARGETS];memcpy(bindings,s->vao->buffer,sizeof(bindings));
    glBindVertexArray(id);GLX_CONTEXT_LOCK();GLVertexArrayObject_setBound(s,id);
    for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(i!=1)s->vao->buffer[i]=bindings[i];
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,s->vao->buffer[1]?s->vao->buffer[1]->id:0);
    GLX_CONTEXT_UNLOCK();gd_collect_shared();
}
API(void,glDeleteVertexArrays,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)if(ids[i])GLVertexArrayObject_delete(&currentRenderer->clientState,ids[i]);glDeleteVertexArrays(n,ids);
}
/* Map client-side legacy arrays only for the duration of one draw. Buffer
   offsets stay pointer-sized and every VBO access is bounds checked. */
typedef struct {const unsigned char* data;GLVertexAttrib* attr;GLBuffer* buffer;void* mapping;} Source;
static int prepare(Source* s,GLVertexAttrib* a){
    *s=(Source){.data=a->pointer,.attr=a};if(!a->state)return 1;
    if(a->boundArrayBuffer){s->buffer=SparseArray_get(currentRenderer->clientState.buffers,a->boundArrayBuffer);
        if(!s->buffer)return 0;GLint old;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);glBindBuffer(GL_COPY_READ_BUFFER,a->boundArrayBuffer);
        s->mapping=glMapBufferRange(GL_COPY_READ_BUFFER,0,s->buffer->size,GL_MAP_READ_BIT);glBindBuffer(GL_COPY_READ_BUFFER,old);
        if(!s->mapping)return 0;s->data=s->mapping;}
    return s->data!=NULL||a->boundArrayBuffer;
}
static void release(Source* s){if(s->mapping){GLint old;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);glBindBuffer(GL_COPY_READ_BUFFER,s->attr->boundArrayBuffer);glUnmapBuffer(GL_COPY_READ_BUFFER);glBindBuffer(GL_COPY_READ_BUFFER,old);}}
static double component(const unsigned char* p,GLenum type,bool norm){
#define VALUE(T,scale) {T v;memcpy(&v,p,sizeof(v));return norm?MAX((double)v/(scale),-1.0):(double)v;}
    switch(type){case GL_FLOAT:{float v;memcpy(&v,p,4);return v;}case GL_DOUBLE:{double v;memcpy(&v,p,8);return v;}
    case GL_UNSIGNED_BYTE:VALUE(uint8_t,255.0)case GL_BYTE:VALUE(int8_t,127.0)
    case GL_UNSIGNED_SHORT:VALUE(uint16_t,65535.0)case GL_SHORT:VALUE(int16_t,32767.0)
    case GL_UNSIGNED_INT:VALUE(uint32_t,4294967295.0)case GL_INT:VALUE(int32_t,2147483647.0)
    default:return 0;}
#undef VALUE
}
static int read_attribute(Source* s,unsigned index,float v[4]){
    GLVertexAttrib* a=s->attr;size_t size=type_size(a->type)*(size_t)a->size;
    if(a->stride<0||a->size<1||a->size>4||!size)return 0;
    uint64_t offset=(uint64_t)index*a->stride+(s->buffer?(uintptr_t)a->pointer:0);
    if(s->buffer&&(offset>(uint64_t)s->buffer->size||size>(uint64_t)s->buffer->size-offset))return 0;
    const unsigned char* p=s->data+offset;v[0]=v[1]=v[2]=0;v[3]=1;
    for(int i=0;i<a->size;i++)v[i]=component(p+i*type_size(a->type),a->type,a->normalized);return 1;
}
static unsigned read_index(const unsigned char* indices,unsigned index,GLenum type){
    unsigned v=0;memcpy(&v,indices+(size_t)index*type_size(type),type_size(type));return v;
}
static int emit(Source* sources,unsigned index){
    float vertex[4];if(!read_attribute(&sources[0],index,vertex))return 0;
    for(unsigned j=1;j<GENERIC_VERTEX_ARRAY_INDEX;j++)if(sources[j].attr->state){float v[4];if(!read_attribute(&sources[j],index,v))return 0;GLRenderer_setCurrentAttrib(currentRenderer,j,v);}
    GLRenderer_addVertex(currentRenderer,vertex[0],vertex[1],vertex[2],vertex[3]);return 1;
}
static bool prepare_legacy_sources(Source* sources) {
    for (unsigned i = 0; i < GENERIC_VERTEX_ARRAY_INDEX; i++) {
        GLVertexAttrib* a = attribute(i);
        unsigned j = 0;
        if (a->state && a->boundArrayBuffer) {
            for (; j < i; j++)
                if (sources[j].buffer && sources[j].buffer->id == a->boundArrayBuffer)
                    break;
        } else
            j = i;
        if (j < i)
            sources[i] = (Source){.data = sources[j].data, .attr = a, .buffer = sources[j].buffer};
        else if (!prepare(&sources[i], a))
            return false;
    }
    return true;
}

API(void, glArrayElement, (GLint index)) {
    if (!gd_api_ready())
        return;
    if (index < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    Source sources[GENERIC_VERTEX_ARRAY_INDEX] = {0};
    bool ok = prepare_legacy_sources(sources);
    if (ok) {
        for (unsigned i = 1; i < GENERIC_VERTEX_ARRAY_INDEX && ok; i++) {
            if (!sources[i].attr->state)
                continue;
            float value[4];
            ok = read_attribute(&sources[i], index, value);
            if (ok)
                GLRenderer_setCurrentAttrib(currentRenderer, i, value);
        }
    }
    if (ok && currentRenderer->activeMesh && sources[0].attr->state) {
        float vertex[4];
        ok = read_attribute(&sources[0], index, vertex);
        if (ok)
            GLRenderer_addVertex(currentRenderer, vertex[0], vertex[1], vertex[2], vertex[3]);
    }
    for (unsigned i = 0; i < GENERIC_VERTEX_ARRAY_INDEX; i++)
        release(&sources[i]);
    if (!ok)
        gd_api_error(GL_INVALID_OPERATION);
}

static int legacy_draw(GLenum mode,int first,int count,GLenum type,const void* indices,int basevertex){
    Source sources[GENERIC_VERTEX_ARRAY_INDEX]={0};Source element={0};int ok=0;
    if(!prepare_legacy_sources(sources))goto out;
    const unsigned char* index_data=indices;GLVertexAttrib ea={.boundArrayBuffer=0,.state=1};
    GLBuffer* ebo=GLBuffer_getBound(GL_ELEMENT_ARRAY_BUFFER);
    if(type&&ebo){ea.boundArrayBuffer=ebo->id;ea.pointer=(void*)indices;
        if(!prepare(&element,&ea))goto out;uint64_t offset=(uintptr_t)indices,bytes=(uint64_t)count*type_size(type);
        if(offset>(uint64_t)ebo->size||bytes>(uint64_t)ebo->size-offset)goto out;index_data=element.data+offset;}
    unsigned first_index=0,previous[2]={0};unsigned batch=0;
    GLenum primitive=mode==GL_LINE_LOOP?GL_LINE_STRIP:mode;
    float saved_color[4],saved_normal[3],saved_tex[MAX_TEXTURES][4],saved_secondary[4];
    float saved_fog=currentRenderer->state.fogCoord;
    memcpy(saved_secondary,currentRenderer->state.secondaryColor,sizeof(saved_secondary));
    memcpy(saved_color,currentRenderer->state.color,sizeof(saved_color));memcpy(saved_normal,currentRenderer->state.normal,sizeof(saved_normal));memcpy(saved_tex,currentRenderer->state.texCoords,sizeof(saved_tex));
    GLRenderer_reserveBatchVertices(currentRenderer,count<60000?count:60000);
    GLRenderer_beginImmediate(currentRenderer,primitive);
    for(int i=0;i<count;i++){
        int64_t raw=type?(int64_t)read_index(index_data,i,type)+basevertex:(int64_t)first+i;
        if(raw<0||raw>UINT_MAX)goto restore;unsigned index=raw;if(!i)first_index=index;
        if(batch==60000){GLRenderer_endImmediate(currentRenderer);GLRenderer_drawImmediate(currentRenderer);GLRenderer_beginImmediate(currentRenderer,primitive);batch=0;
            if(mode==GL_TRIANGLE_FAN||mode==GL_POLYGON){if(!emit(sources,first_index)||!emit(sources,previous[1]))goto restore;batch=2;}
            else if(mode==GL_TRIANGLE_STRIP||mode==GL_QUAD_STRIP){if(!emit(sources,previous[0])||!emit(sources,previous[1]))goto restore;batch=2;}
            else if(mode==GL_LINE_STRIP||mode==GL_LINE_LOOP){if(!emit(sources,previous[1]))goto restore;batch=1;}}
        if(!emit(sources,index))goto restore;++batch;previous[0]=previous[1];previous[1]=index;
    }
    if(mode==GL_LINE_LOOP&&count>1&&!emit(sources,first_index))goto restore;
    ok=1;
restore:
    GLRenderer_endImmediate(currentRenderer);GLRenderer_drawImmediate(currentRenderer);
    memcpy(currentRenderer->state.secondaryColor,saved_secondary,sizeof(saved_secondary));
    currentRenderer->state.fogCoord=saved_fog;
    memcpy(currentRenderer->state.color,saved_color,sizeof(saved_color));memcpy(currentRenderer->state.normal,saved_normal,sizeof(saved_normal));memcpy(currentRenderer->state.texCoords,saved_tex,sizeof(saved_tex));
out:
    for(unsigned i=0;i<GENERIC_VERTEX_ARRAY_INDEX;i++)release(&sources[i]);release(&element);return ok;
}
static void native_attributes(unsigned vertices,unsigned instances){
    currentRenderer->fastConstantMask=0;
    GLClientState* s=&currentRenderer->clientState;
    GLBuffer* binding=GLBuffer_getBound(GL_ARRAY_BUFFER);
    GLuint initialBinding=binding?binding->id:0;
    GLuint lastBound=initialBinding;
    for(unsigned i=0;i<MAX_GENERIC_VERTEX_ATTRIBS;i++){
        GLVertexAttrib* a=attribute(GENERIC_VERTEX_ARRAY_INDEX+i);
        glVertexAttribDivisor(i,a->divisor);
        if(a->divisor)currentRenderer->nonZeroDivisorMask|=(1u<<i);
        else currentRenderer->nonZeroDivisorMask&=~(1u<<i);
        if(a->state){
            glEnableVertexAttribArray(i);
            GLuint buffer=a->boundArrayBuffer;
            const void* ptr=a->pointer;
            if(!buffer){
                size_t n=a->divisor?(instances+a->divisor-1)/a->divisor:vertices;
                size_t bytes=n?(n-1)*a->stride+type_size(a->type)*a->size:0;
                unsigned slot=GENERIC_VERTEX_ARRAY_INDEX+i+1;
                GDStreamUpload upload=GLRenderer_stream(currentRenderer,GL_ARRAY_BUFFER,slot,bytes,ptr);
                buffer=upload.buffer;
                ptr=(const void*)(uintptr_t)upload.offset;
                lastBound=buffer;
            }else if(lastBound!=buffer){
                glBindBuffer(GL_ARRAY_BUFFER,buffer);
                lastBound=buffer;
            }
            if(a->separateBinding) {
                glBindVertexBuffer(i,buffer,(GLintptr)ptr,a->stride);
                if(a->integer)glVertexAttribIFormat(i,a->size,a->type,0);
                else glVertexAttribFormat(i,a->size,a->type,a->normalized,0);
                glVertexAttribBinding(i,i);glVertexBindingDivisor(i,a->divisor);
                if(a->divisor)currentRenderer->nonZeroDivisorMask|=(1u<<i);
                else currentRenderer->nonZeroDivisorMask&=~(1u<<i);
            } else if(a->integer)glVertexAttribIPointer(i,a->size,a->type,a->stride,ptr);
            else glVertexAttribPointer(i,a->size,a->type,a->normalized,a->stride,ptr);
        }else{
            glDisableVertexAttribArray(i);
            if(currentRenderer->genericKind[i]==1)glVertexAttribI4iv(i,(GLint*)currentRenderer->genericIntegers[i]);
            else if(currentRenderer->genericKind[i]==2)glVertexAttribI4uiv(i,currentRenderer->genericIntegers[i]);
            else glVertexAttrib4fv(i,currentRenderer->genericValues[i]);
        }
    }
    if(lastBound!=initialBinding)glBindBuffer(GL_ARRAY_BUFFER,initialBinding);
    ShaderConverter_updateBoundProgram();(void)s;
}
API(void,glPrimitiveRestartIndex,(GLuint index)){
    if(gd_api_state_change())currentRenderer->state.restartIndex=index;
}
API(void,glPrimitiveRestartIndex,(GLuint index)){
    if(gd_api_state_change())currentRenderer->state.restartIndex=index;
}

#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
/* Exercise index remapping even on hosts with a native provoking extension. */
GD_PUBLIC void gd_test_disable_native_provoking(void) {
    if(currentRenderer)currentRenderer->host.provokingVertex=NULL;
}
#endif
API(void,glProvokingVertex,(GLenum convention)) {
    if(!gd_api_state_change())return;
    if(convention!=0x8e4d && convention!=0x8e4e) { gd_api_error(GL_INVALID_ENUM); return; }
    if(currentRenderer->host.provokingVertex)currentRenderer->host.provokingVertex(convention);
    currentRenderer->provokingFirst=convention==0x8e4d;
}
API(void,glProvokingVertexEXT,(GLenum convention)) { api_glProvokingVertex(convention); }

/* A desktop restart marker is programmable, unlike GLES fixed-index
   restart. Split at markers before any legacy array expansion, so the
   marker cannot be dereferenced as a vertex. VBO-backed indices are
   inspected once and unmapped before issuing any draw. */
static void draw_internal(GLenum mode,int first,int count,GLenum type,const void* indices,
                          int instances,int basevertex,bool processRestart,GLuint rangeStart,GLuint rangeEnd);
static void draw_restart(GLenum mode,int count,GLenum type,const void* indices,int instances,int basevertex){
    unsigned bytes=type_size(type);
    GLuint fixed=type==GL_UNSIGNED_BYTE?UINT8_MAX:type==GL_UNSIGNED_SHORT?UINT16_MAX:UINT32_MAX;
    GLuint marker=currentRenderer->state.primitiveRestartFixed?fixed:currentRenderer->state.restartIndex;
    bool native=!currentRenderer->provokingFirst&&marker==fixed&&currentRenderer->clientState.program&&!uses_legacy_vertex();
    for(unsigned i=0;native&&i<MAX_GENERIC_VERTEX_ATTRIBS;i++){
        GLVertexAttrib* a=attribute(GENERIC_VERTEX_ARRAY_INDEX+i);
        if(a->state&&!a->boundArrayBuffer)native=false;
    }
    if(native){
        // GLES can consume this exact fixed marker without mapping an EBO to CPU.
        glEnable(GL_PRIMITIVE_RESTART_FIXED_INDEX);
        draw_internal(mode,0,count,type,indices,instances,basevertex,false,0,UINT32_MAX);
        glDisable(GL_PRIMITIVE_RESTART_FIXED_INDEX);
        return;
    }
    if(marker>fixed){
        draw_internal(mode,0,count,type,indices,instances,basevertex,false,0,UINT32_MAX);
        return;
    }
    GLBuffer* ebo=GLBuffer_getBound(GL_ELEMENT_ARRAY_BUFFER);
    size_t size=(size_t)count*bytes;
    if(size/bytes!=(size_t)count || size>INT_MAX){gd_api_error(GL_INVALID_VALUE);return;}
    const unsigned char* data=indices;
    unsigned char* copy=NULL;
    if(ebo){
        if((uintptr_t)indices>(uint64_t)ebo->size||size>(uint64_t)ebo->size-(uintptr_t)indices){
            gd_api_error(GL_INVALID_OPERATION);return;
        }
        copy=malloc(size);
        if(!copy){gd_api_error(GL_OUT_OF_MEMORY);return;}
        GLint old=0;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);
        glBindBuffer(GL_COPY_READ_BUFFER,ebo->id);
        const void* mapped=glMapBufferRange(GL_COPY_READ_BUFFER,(GLintptr)indices,size,GL_MAP_READ_BIT);
        GLboolean ok=GL_FALSE;
        if(mapped){memcpy(copy,mapped,size);ok=glUnmapBuffer(GL_COPY_READ_BUFFER);}
        glBindBuffer(GL_COPY_READ_BUFFER,old);
        if(!ok){free(copy);gd_api_error(GL_INVALID_OPERATION);return;}
        data=copy;
    }else if(!data){gd_api_error(GL_INVALID_OPERATION);return;}
    int start=0;
    for(int i=0;i<count;++i){
        if(read_index(data,i,type)!=marker)continue;
        if(i>start)draw_internal(mode,0,i-start,type,(const void*)((uintptr_t)indices+(size_t)start*bytes),
                                  instances,basevertex,false,0,UINT32_MAX);
        start=i+1;
    }
    if(count>start)draw_internal(mode,0,count-start,type,(const void*)((uintptr_t)indices+(size_t)start*bytes),
                                  instances,basevertex,false,0,UINT32_MAX);
    free(copy);
}
/* Preserve vertex IDs and winding while selecting each primitive's first
   vertex as the last GLES provoking vertex. Data is consumed at draw time. */
static void draw_first_vertex(GLenum mode,int first,int count,GLenum type,const void* indices,
                              int instances,int basevertex) {
    unsigned width=mode==GL_LINES||mode==GL_LINE_STRIP||mode==GL_LINE_LOOP?2:3;
    size_t primitives;
    switch(mode) {
    case GL_TRIANGLES:primitives=count/3;break;
    case GL_TRIANGLE_STRIP:case GL_TRIANGLE_FAN:primitives=count>2?count-2:0;break;
    case GL_LINES:primitives=count/2;break;
    case GL_LINE_STRIP:primitives=count>1?count-1:0;break;
    case GL_LINE_LOOP:primitives=count>1?count:0;break;
    default:gd_api_error(GL_INVALID_OPERATION);return;
    }
    if(!primitives)return;
    if(primitives>(size_t)INT_MAX/width || primitives*width>SIZE_MAX/sizeof(GLuint)) {
        gd_api_error(GL_OUT_OF_MEMORY);return;
    }
    GLboolean feedback;glGetBooleanv(GL_TRANSFORM_FEEDBACK_ACTIVE,&feedback);
    if(feedback) { gd_api_error(GL_INVALID_OPERATION);return; }
    Source source={0};
    GLBuffer* ebo=GLBuffer_getBound(GL_ELEMENT_ARRAY_BUFFER);
    if(type && ebo && ((uintptr_t)indices>(size_t)ebo->size ||
       (size_t)count*type_size(type)>(size_t)ebo->size-(uintptr_t)indices)) {
        release(&source);gd_api_error(GL_INVALID_OPERATION);return;
    }
    GLVertexAttrib element={.state=1,.pointer=(void*)indices,.boundArrayBuffer=ebo?ebo->id:0};
    if(type && !prepare(&source,&element)) { gd_api_error(GL_INVALID_OPERATION);return; }
    const unsigned char* indexData=source.data;
    if(type && ebo)indexData+=(uintptr_t)indices;
    GLuint* output=malloc(primitives*width*sizeof(*output));
    if(!output) { release(&source);gd_api_error(GL_OUT_OF_MEMORY);return; }
    for(size_t i=0;i<primitives;i++) {
        unsigned input[3];
        if(width==2) { input[0]=mode==GL_LINES?i*2:i;input[1]=(input[0]+1)%(unsigned)count; }
        else if(mode==GL_TRIANGLES) { input[0]=i*3;input[1]=i*3+1;input[2]=i*3+2; }
        else if(mode==GL_TRIANGLE_STRIP) { input[0]=i;input[1]=i+1+(i&1);input[2]=i+2-(i&1); }
        else { input[0]=i+1;input[1]=i+2;input[2]=0; }
        for(unsigned j=0;j<width;j++) {
            unsigned original=input[(j+1)%width];
            uint64_t index=type?read_index(indexData,original,type):(uint64_t)first+original;
            if(index>UINT_MAX) { free(output);release(&source);gd_api_error(GL_INVALID_OPERATION);return; }
            output[i*width+j]=index;
        }
    }
    release(&source);
    GLuint saved=ebo?ebo->id:0;
    GLBuffer_bind(GL_ELEMENT_ARRAY_BUFFER,0);
    currentRenderer->remappingProvoking=true;
    draw_internal(width==2?GL_LINES:GL_TRIANGLES,0,primitives*width,GL_UNSIGNED_INT,
                  output,instances,basevertex,false,0,UINT32_MAX);
    currentRenderer->remappingProvoking=false;
    GLBuffer_bind(GL_ELEMENT_ARRAY_BUFFER,saved);
    free(output);
}
/* Bounded, opt-in metadata capture for atlas rendering. No pixel or buffer
   readback and no changes to application texture bindings or sampler state. */
static void profile_atlas_bindings(GLRenderer* r) {
    ShaderProgram* p=r->clientState.program;
    if(!r->profile.enabled || !p || p->profileAtlasExamined)return;
    p->profileAtlasExamined=true;
    if(r->atlasProgramDumps>=16)return;
    bool captured=false;
    const char* names[]={"gradient_atlas","bitmap_atlas","bitmap_atlas_info"};
    const GLenum targets[]={GL_TEXTURE_2D,GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BUFFER};
    const GLenum bindings[]={GL_TEXTURE_BINDING_2D,GL_TEXTURE_BINDING_2D_ARRAY,GL_TEXTURE_BINDING_BUFFER};
    GLint active;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
    for(unsigned i=0;i<3;i++) {
        GLint location=glGetUniformLocation(p->id,names[i]),unit=0;
        if(location<0)continue;
        if(!captured){
            r->atlasProgramDumps++;captured=true;
            GLint nativeProgram=0;glGetIntegerv(GL_CURRENT_PROGRAM,&nativeProgram);
            println("GladioAtlasDraw program=%u native_program=%d gradient=%d bitmap=%d metadata=%d",
                    p->id,nativeProgram,glGetUniformLocation(p->id,"gradient_atlas"),
                    glGetUniformLocation(p->id,"bitmap_atlas"),
                    glGetUniformLocation(p->id,"bitmap_atlas_info"));
        }
        glGetUniformiv(p->id,location,&unit);
        if(unit<0 || unit>=MAX_TEXTURE_BINDINGS) {
            println("GladioAtlas program=%u sampler=%s unit=%d outside_tracking=1",p->id,names[i],unit);
            continue;
        }
        glActiveTexture(GL_TEXTURE0+unit);
        GLint texture=0;glGetIntegerv(bindings[i],&texture);
        GLTexture* logical=r->clientState.texture[unit][indexOfGLTarget(targets[i])];
        println("GladioAtlas program=%u sampler=%s unit=%d logical=%u native=%d tracked_native=%u direct_unsafe=%d",
                p->id,names[i],unit,logical?logical->name:0,texture,logical?logical->id:0,p->directUnsafe);
        if(!texture)continue;
        if(targets[i]==GL_TEXTURE_BUFFER){
            GLint buffer=0,bytes=0,offset=0,format=0,texels=0;
            glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_BUFFER_DATA_STORE_BINDING,&buffer);
            glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_BUFFER_SIZE,&bytes);
            glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_BUFFER_OFFSET,&offset);
            glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
            glGetTexLevelParameteriv(GL_TEXTURE_BUFFER,0,GL_TEXTURE_WIDTH,&texels);
            GLBuffer* b=SparseArray_get(r->clientState.buffers,buffer);
            println("GladioAtlasBufferDraw program=%u texture=%u buffer=%d bytes=%d offset=%d format=0x%x texels=%d tracked_bytes=%d",
                    p->id,logical?logical->name:0,buffer,bytes,offset,format,texels,b?b->size:-1);
            continue;
        }
        GLint base=0,max=0,min=0,w=0,h=0,d=1,format=0,sampler=0,lastWidth=0;
        glGetTexParameteriv(targets[i],GL_TEXTURE_BASE_LEVEL,&base);
        glGetTexParameteriv(targets[i],GL_TEXTURE_MAX_LEVEL,&max);
        glGetTexParameteriv(targets[i],GL_TEXTURE_MIN_FILTER,&min);
        glGetIntegerv(GL_SAMPLER_BINDING,&sampler);
        if(sampler)glGetSamplerParameteriv(sampler,GL_TEXTURE_MIN_FILTER,&min);
        glGetTexLevelParameteriv(targets[i],base,GL_TEXTURE_WIDTH,&w);
        glGetTexLevelParameteriv(targets[i],base,GL_TEXTURE_HEIGHT,&h);
        glGetTexLevelParameteriv(targets[i],base,GL_TEXTURE_INTERNAL_FORMAT,&format);
        if(i==1)glGetTexLevelParameteriv(targets[i],base,GL_TEXTURE_DEPTH,&d);
        GLint last=base,extent=w>h?w:h;
        while(extent>1 && last<max){extent>>=1;last++;}
        glGetTexLevelParameteriv(targets[i],last,GL_TEXTURE_WIDTH,&lastWidth);
        println("GladioAtlasImage program=%u sampler=%s size=%dx%dx%d format=0x%x base=%d max=%d min=0x%x sampler_object=%d last_level=%d last_width=%d",
                p->id,names[i],w,h,d,format,base,max,min,sampler,last,lastWidth);
        if(targets[i]==GL_TEXTURE_2D_ARRAY){
            GLfloat minLod=0,maxLod=0;
            if(sampler){
                glGetSamplerParameterfv(sampler,GL_TEXTURE_MIN_LOD,&minLod);
                glGetSamplerParameterfv(sampler,GL_TEXTURE_MAX_LOD,&maxLod);
            }else{
                glGetTexParameterfv(targets[i],GL_TEXTURE_MIN_LOD,&minLod);
                glGetTexParameterfv(targets[i],GL_TEXTURE_MAX_LOD,&maxLod);
            }
            println("GladioAtlasLOD program=%u min_lod=%g max_lod=%g",p->id,minLod,maxLod);
            for(GLint l=base;l<=last&&l-base<16;l++){
                GLint lw=0,lh=0,ld=0,lf=0;
                glGetTexLevelParameteriv(targets[i],l,GL_TEXTURE_WIDTH,&lw);
                glGetTexLevelParameteriv(targets[i],l,GL_TEXTURE_HEIGHT,&lh);
                glGetTexLevelParameteriv(targets[i],l,GL_TEXTURE_DEPTH,&ld);
                glGetTexLevelParameteriv(targets[i],l,GL_TEXTURE_INTERNAL_FORMAT,&lf);
                println("GladioAtlasMip program=%u level=%d size=%dx%dx%d format=0x%x",p->id,l,lw,lh,ld,lf);
            }
        }
    }
    glActiveTexture(active);
}
static void draw_internal(GLenum mode,int first,int count,GLenum type,const void* indices,int instances,int basevertex,bool processRestart,GLuint rangeStart,GLuint rangeEnd){
    if(!gd_api_state_change())return;
    GLRenderer_restoreImmediateState(currentRenderer);
    if(first<0||count<0||instances<0||mode>GL_POLYGON){gd_api_error(GL_INVALID_VALUE);return;}
    if(!count||!instances)return;
    if(currentRenderer->clipHeight&&(mode==GL_POINTS||
       (currentRenderer->clientState.program&&currentRenderer->clientState.program->directUnsafe)||
       ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB)||ARBProgram_isActive(GL_FRAGMENT_PROGRAM_ARB))&&!gd_glx_require_unflipped("shader-coordinates"))return;
    if(type&&type!=GL_UNSIGNED_BYTE&&type!=GL_UNSIGNED_SHORT&&type!=GL_UNSIGNED_INT){gd_api_error(GL_INVALID_ENUM);return;}
    if(!GLRenderer_shouldDraw(currentRenderer))return;
    profile_atlas_bindings(currentRenderer);
    if(processRestart&&type&&(currentRenderer->state.primitiveRestart||currentRenderer->state.primitiveRestartFixed)){
        draw_restart(mode,count,type,indices,instances,basevertex);return;
    }
    if(currentRenderer->provokingFirst && !currentRenderer->host.provokingVertex &&
       !currentRenderer->remappingProvoking && mode!=GL_POINTS &&
       currentRenderer->clientState.program && currentRenderer->clientState.program->flatAttributes) {
        draw_first_vertex(mode,first,count,type,indices,instances,basevertex);return;
    }
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    if(uses_legacy_vertex()){
        if(instances==1&&!basevertex&&GLRenderer_drawLegacyFast(currentRenderer,mode,first,count,type,indices,rangeStart,rangeEnd)){
            gd_profile_end(&currentRenderer->profile,GD_FAST,profile,0);
            return;
        }
        if(currentRenderer->profile.enabled&&(instances!=1||basevertex))++currentRenderer->profile.reject[GD_INSTANCE];
        for(int i=0;i<instances;i++){
            if(!legacy_draw(mode,first,count,type,indices,basevertex)){
                gd_api_error(GL_INVALID_OPERATION);
                break;
            }
        }
        gd_profile_end(&currentRenderer->profile,GD_FALLBACK,profile,0);
        return;
    }
    if(!currentRenderer->clientState.program&&!ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB))return;
    /* Share packed interleaved uploads and native attribute-state caching with
       conventional draws. Inputs still come exclusively from generic arrays. */
    if(instances==1&&!basevertex&&currentRenderer->clientState.program&&
       currentRenderer->clientState.program->genericFast&&
       GLRenderer_drawLegacyFast(currentRenderer,mode,first,count,type,indices,rangeStart,rangeEnd)) {
        gd_profile_end(&currentRenderer->profile,GD_MODERN,profile,0);
        return;
    }
    bool client_generic=false;
    for(unsigned i=0;i<MAX_GENERIC_VERTEX_ATTRIBS;i++){GLVertexAttrib* a=attribute(GENERIC_VERTEX_ARRAY_INDEX+i);if(a->state&&!a->boundArrayBuffer)client_generic=true;}
    uint64_t extent=(uint64_t)first+count;
    if(extent>INT_MAX){gd_api_error(GL_INVALID_VALUE);return;}
    unsigned limit=extent;
    GLBuffer* ebo=GLBuffer_getBound(GL_ELEMENT_ARRAY_BUFFER);void* mapped=NULL;const unsigned char* input=indices;
    if(type&&client_generic){
        if(ebo){GLint old;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);glBindBuffer(GL_COPY_READ_BUFFER,ebo->id);
            uint64_t size=(uint64_t)count*type_size(type);if((uintptr_t)indices>(uint64_t)ebo->size||size>(uint64_t)ebo->size-(uintptr_t)indices){glBindBuffer(GL_COPY_READ_BUFFER,old);gd_api_error(GL_INVALID_OPERATION);return;}
            mapped=glMapBufferRange(GL_COPY_READ_BUFFER,(GLintptr)indices,size,GL_MAP_READ_BIT);glBindBuffer(GL_COPY_READ_BUFFER,old);input=mapped;if(!input)return;
        }else if(!input){gd_api_error(GL_INVALID_OPERATION);return;}
        limit=0;for(int i=0;i<count;i++){unsigned index=read_index(input,i,type);if(index>limit)limit=index;}
        uint64_t last=(uint64_t)limit+(basevertex>0?basevertex:0)+1;
        if(last>INT_MAX){if(mapped){GLint old;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);glBindBuffer(GL_COPY_READ_BUFFER,ebo->id);glUnmapBuffer(GL_COPY_READ_BUFFER);glBindBuffer(GL_COPY_READ_BUFFER,old);}gd_api_error(GL_INVALID_VALUE);return;}
        limit=last;
    }
    native_attributes(limit,instances);
    if(mapped){GLint old;glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&old);glBindBuffer(GL_COPY_READ_BUFFER,ebo->id);glUnmapBuffer(GL_COPY_READ_BUFFER);glBindBuffer(GL_COPY_READ_BUFFER,old);}
    GLuint temporary=0;
    if(type&&!ebo){
        indices=(const void*)(uintptr_t)GLRenderer_stream(currentRenderer,GL_ELEMENT_ARRAY_BUFFER,0,(size_t)count*type_size(type),indices).offset;
        temporary=1;
    }
    if(type){if(basevertex)glDrawElementsInstancedBaseVertex(mode,count,type,indices,instances,basevertex);else glDrawElementsInstanced(mode,count,type,indices,instances);}
    else glDrawArraysInstanced(mode,first,count,instances);
    if(temporary)glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
    gd_profile_end(&currentRenderer->profile,GD_MODERN,profile,0);
}
static void draw(GLenum mode,int first,int count,GLenum type,const void* indices,int instances,int basevertex){
    draw_internal(mode,first,count,type,indices,instances,basevertex,true,0,UINT32_MAX);
}
API(void,glDrawArrays,(GLenum mode,GLint first,GLsizei count)){draw(mode,first,count,0,NULL,1,0);}
API(void,glDrawElements,(GLenum mode,GLsizei count,GLenum type,const void* indices)){draw(mode,0,count,type,indices,1,0);}
API(void,glDrawArraysInstanced,(GLenum mode,GLint first,GLsizei count,GLsizei instances)){draw(mode,first,count,0,NULL,instances,0);}
API(void,glDrawElementsInstanced,(GLenum mode,GLsizei count,GLenum type,const void* indices,GLsizei instances)){draw(mode,0,count,type,indices,instances,0);}
API(void,glDrawElementsBaseVertex,(GLenum mode,GLsizei count,GLenum type,const void* indices,GLint basevertex)){draw(mode,0,count,type,indices,1,basevertex);}
API(void, glDrawElementsInstancedBaseVertex, (GLenum mode, GLsizei count, GLenum type,
                                             const void* indices, GLsizei instances, GLint base)) {
    draw(mode, 0, count, type, indices, instances, base);
}

API(void, glMultiDrawElementsBaseVertex, (GLenum mode, const GLsizei* count, GLenum type,
                                         const void* const* indices, GLsizei draws, const GLint* bases)) {
    if (!gd_api_state_change())
        return;
    if (draws < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    for (int i = 0; i < draws; i++)
        draw(mode, 0, count[i], type, indices[i], 1, bases[i]);
}

API(void,glDrawRangeElements,(GLenum mode,GLuint start,GLuint end,GLsizei count,GLenum type,const void* indices)){if(start>end){gd_api_error(GL_INVALID_VALUE);return;}draw_internal(mode,0,count,type,indices,1,0,true,start,end);}
API(void,glDrawRangeElementsBaseVertex,(GLenum mode,GLuint start,GLuint end,GLsizei count,GLenum type,const void* indices,GLint basevertex)){if(start>end){gd_api_error(GL_INVALID_VALUE);return;}draw_internal(mode,0,count,type,indices,1,basevertex,true,start,end);}
API(void,glMultiDrawArrays,(GLenum mode,const GLint* first,const GLsizei* count,GLsizei n)){for(int i=0;i<n;i++)draw(mode,first[i],count[i],0,NULL,1,0);}
API(void,glMultiDrawElements,(GLenum mode,const GLsizei* count,GLenum type,const void* const* indices,GLsizei n)){for(int i=0;i<n;i++)draw(mode,0,count[i],type,indices[i],1,0);}

/* EXT_compiled_vertex_array provides optimization hints. Client pointers are
   still consumed in draw order, so retaining them here is unnecessary. */
API(void,glLockArraysEXT,(GLint first,GLsizei count)){
    if(gd_api_state_change()&&(first<0||count<=0))gd_api_error(GL_INVALID_VALUE);
}
API(void,glUnlockArraysEXT,(void)){(void)gd_api_state_change();}
