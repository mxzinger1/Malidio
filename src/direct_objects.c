#include "display_lists.h"
#include "direct_api.h"
#include <limits.h>
/* Logical payload bytes; row padding/skip state does not add texels. */
static uint64_t upload_size(GLsizei width,GLsizei height,GLenum format,GLenum type){
    unsigned channels=4,size=1;
    switch(format){case GL_RED:case GL_RED_INTEGER:case GL_ALPHA:case GL_LUMINANCE:case GL_INTENSITY:case GL_DEPTH_COMPONENT:channels=1;break;
    case GL_RG:case GL_RG_INTEGER:case GL_LUMINANCE_ALPHA:channels=2;break;
    case GL_RGB:case GL_BGR:case GL_RGB_INTEGER:channels=3;break;}
    switch(type){case GL_BYTE:case GL_UNSIGNED_BYTE:break;
    case GL_SHORT:case GL_UNSIGNED_SHORT:case GL_HALF_FLOAT:size=2;break;
    case GL_INT:case GL_UNSIGNED_INT:case GL_FLOAT:size=4;break;
    case GL_UNSIGNED_SHORT_5_6_5:case GL_UNSIGNED_SHORT_4_4_4_4:case GL_UNSIGNED_SHORT_5_5_5_1:
        channels=1;size=2;break;
    case GL_UNSIGNED_INT_8_8_8_8:case GL_UNSIGNED_INT_8_8_8_8_REV:case GL_UNSIGNED_INT_2_10_10_10_REV:
    case GL_UNSIGNED_INT_24_8:channels=1;size=4;break;
    case GL_FLOAT_32_UNSIGNED_INT_24_8_REV:channels=2;size=4;break;
    default:return 0;}
    uint64_t texels=(uint64_t)width*height;
    return texels>UINT64_MAX/(channels*size)?0:texels*channels*size;
}
static bool buffer_target(GLenum target){
    switch(target){
    case GL_ARRAY_BUFFER: case GL_ELEMENT_ARRAY_BUFFER:
    case GL_PIXEL_PACK_BUFFER: case GL_PIXEL_UNPACK_BUFFER:
    case GL_UNIFORM_BUFFER: case GL_TEXTURE_BUFFER:
    case GL_COPY_READ_BUFFER: case GL_COPY_WRITE_BUFFER:
    case GL_TRANSFORM_FEEDBACK_BUFFER: case GL_SHADER_STORAGE_BUFFER:
    case GL_DRAW_INDIRECT_BUFFER: case GL_DISPATCH_INDIRECT_BUFFER:
    case GL_ATOMIC_COUNTER_BUFFER:
        return true;
    default:
        return false;
    }
}
static bool tex_target(GLenum target){return target==GL_TEXTURE_2D_MULTISAMPLE||target==GL_TEXTURE_2D_MULTISAMPLE_ARRAY||target==GL_TEXTURE_CUBE_MAP_ARRAY||target==GL_TEXTURE_BUFFER||target==GL_TEXTURE_1D||target==GL_TEXTURE_2D||target==GL_TEXTURE_RECTANGLE||target==GL_TEXTURE_3D||target==GL_TEXTURE_CUBE_MAP||target==GL_TEXTURE_2D_ARRAY||target==GL_TEXTURE_1D_ARRAY||(target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);}
API(void,glGenBuffers,(GLsizei n,GLuint* ids)){if(gd_api_state_change())glGenBuffers(n,ids);}
API(void,glBindBuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;GLRenderer_restoreImmediateState(currentRenderer);
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}GLBuffer* existing=SparseArray_get(currentRenderer->clientState.buffers,id);
    if(existing&&existing->deletePending){gd_api_error(GL_INVALID_OPERATION);return;}
    GLBuffer_bind(target,id);gd_collect_shared();
}
API(void,glBufferData,(GLenum target,GLsizeiptr size,const void* data,GLenum usage)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;GLRenderer_restoreImmediateState(currentRenderer);
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b){gd_api_error(GL_INVALID_OPERATION);return;}
    if(size<0||size>INT_MAX){gd_api_error(GL_INVALID_VALUE);return;}
    /* Immutable storage rejects BufferData without changing the allocation. */
    if(b->immutable){gd_api_error(GL_INVALID_OPERATION);return;}
    glBufferData(target,size,data,usage);b->size=size;
}
API(void,glBufferStorage,(GLenum target,GLsizeiptr size,const void* data,GLbitfield flags)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;GLRenderer_restoreImmediateState(currentRenderer);
    PFNGLBUFFERSTORAGEEXTPROC storage=currentRenderer->host.bufferStorage;
    if(!storage){gd_api_error(GL_INVALID_OPERATION);return;}
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    if(size<=0){gd_api_error(GL_INVALID_VALUE);return;}
    if(size>INT_MAX){gd_api_error(GL_OUT_OF_MEMORY);return;}
    GLBuffer* buffer=GLBuffer_getBound(target);
    if(!buffer||buffer->immutable){gd_api_error(GL_INVALID_OPERATION);return;}
    GLenum previous=glGetError();
    if(previous)gd_api_error(previous);
    storage(target,size,data,flags);
    GLenum error=glGetError();
    if(error){gd_api_error(error);return;}
    buffer->size=size;
    buffer->immutable=true;
}
API(void,glBufferStorageEXT,(GLenum target,GLsizeiptr size,const void* data,GLbitfield flags)){
    api_glBufferStorage(target,size,data,flags);
}
API(void,glBufferSubData,(GLenum target,GLintptr offset,GLsizeiptr size,const void* data)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;GLRenderer_restoreImmediateState(currentRenderer);
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b||offset<0||size<0||offset>b->size||size>b->size-offset){gd_api_error(GL_INVALID_VALUE);return;}
    glBufferSubData(target,offset,size,data);
}
API(void*,glMapBuffer,(GLenum target,GLenum access)){
    if(!gd_api_state_change())return NULL;
    GLRenderer_restoreImmediateState(currentRenderer);
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return NULL;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b){gd_api_error(GL_INVALID_OPERATION);return NULL;}
    GLbitfield flags=access==GL_READ_ONLY?GL_MAP_READ_BIT:access==GL_WRITE_ONLY?GL_MAP_WRITE_BIT:access==GL_READ_WRITE?GL_MAP_READ_BIT|GL_MAP_WRITE_BIT:0;
    if(!flags){gd_api_error(GL_INVALID_ENUM);return NULL;}return glMapBufferRange(target,0,b->size,flags);
}
/* GetBufferSubData is valid even if immutable storage lacks MAP_READ. */
static void copy_buffer_readback(GLBuffer* buffer, GLintptr offset, GLsizeiptr size, void* data) {
    GLint previousRead, previousWrite;
    glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &previousRead);
    glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &previousWrite);
    GLuint staging = 0;
    glGenBuffers(1, &staging);
    if (!staging)
        return;
    glBindBuffer(GL_COPY_READ_BUFFER, buffer->id);
    glBindBuffer(GL_COPY_WRITE_BUFFER, staging);
    GLenum previous = glGetError();
    if (previous)
        gd_api_error(previous);
    glBufferData(GL_COPY_WRITE_BUFFER, size, NULL, GL_STREAM_READ);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, offset, 0, size);
    GLenum error = glGetError();
    if (error) {
        gd_api_error(error);
    } else {
        void* mapped = glMapBufferRange(GL_COPY_WRITE_BUFFER, 0, size, GL_MAP_READ_BIT);
        if (mapped) {
            memcpy(data, mapped, size);
            glUnmapBuffer(GL_COPY_WRITE_BUFFER);
        }
    }
    glBindBuffer(GL_COPY_READ_BUFFER, previousRead);
    glBindBuffer(GL_COPY_WRITE_BUFFER, previousWrite);
    glDeleteBuffers(1, &staging);
}

API(void,glGetBufferSubData,(GLenum target,GLintptr offset,GLsizeiptr size,void* data)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;
    GLRenderer_restoreImmediateState(currentRenderer);
    if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* buffer=GLBuffer_getBound(target);
    if(!buffer){gd_api_error(GL_INVALID_OPERATION);return;}
    if(offset<0||size<0||offset>buffer->size||size>buffer->size-offset){gd_api_error(GL_INVALID_VALUE);return;}
    if(!size)return;
    if(buffer->immutable){
        GLint flags, mapped;
        glGetBufferParameteriv(target,GL_BUFFER_STORAGE_FLAGS,&flags);
        glGetBufferParameteriv(target,GL_BUFFER_MAPPED,&mapped);
        if(!(flags&GL_MAP_READ_BIT)||mapped){
            copy_buffer_readback(buffer,offset,size,data);
            return;
        }
    }
    void* mapped=glMapBufferRange(target,offset,size,GL_MAP_READ_BIT);
    if(mapped){
        memcpy(data,mapped,size);
        glUnmapBuffer(target);
    }
}
API(void,glDeleteBuffers,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)if(ids[i])gd_delete_shared_buffer(ids[i]);
}
API(void,glGenTextures,(GLsizei n,GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)ids[i]=GLTexture_create();
}
API(void,glBindTexture,(GLenum target,GLuint id)){
    if(GD_LIST_RECORD(GD_LIST_glBindTexture,(double[]){target,id},2))return;
    if(!currentRenderer||currentRenderer->activeMesh){if(!gd_api_state_change())return;}
    if(!tex_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    if(target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z){gd_api_error(GL_INVALID_ENUM);return;}
    if(GLTexture_getBindingId(target)==id)return;
    if(!gd_api_state_change())return;
    GLTexture* t=GLTexture_get(id);if(t->id&&t->bound&&t->type!=parseTexTarget(target)){gd_api_error(GL_INVALID_OPERATION);return;}
    GLTexture_bind(target,id);gd_collect_shared();
}
API(void,glDeleteTextures,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)if(ids[i])gd_delete_shared_texture(ids[i]);
}
API(GLboolean,glIsTexture,(GLuint id)){
    if(!gd_api_state_change()||!id)return GL_FALSE;GLTexture* t=GLTexture_get(id);return t->id?glIsTexture(t->id):GL_FALSE;
}
API(void,glActiveTexture,(GLenum unit)){
    if(!gd_api_state_change())return;if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+currentRenderer->textureUnitCount){gd_api_error(GL_INVALID_ENUM);return;}GLTexture_setActiveUnit(unit);
}
API(void,glClientActiveTexture,(GLenum unit)){
    if(!gd_api_state_change())return;if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+MAX_TEXTURES){gd_api_error(GL_INVALID_ENUM);return;}
    currentRenderer->clientState.activeTexCoord=unit-GL_TEXTURE0;
}
API(void,glTexParameterfv,(GLenum target,GLenum pname,const GLfloat* value)){
    if(!gd_api_state_change())return;if(!tex_target(target)){gd_api_error(GL_INVALID_ENUM);return;}if(pname==GL_TEXTURE_BASE_LEVEL||pname==GL_TEXTURE_MAX_LEVEL)gd_invalidate_resolve_metadata();GLRenderer_setTexParameter(currentRenderer,target,pname,(GLfloat*)value);
}
API(void,glTexParameterf,(GLenum target,GLenum pname,GLfloat value)){
    if(!gd_api_state_change())return;if(pname==GL_TEXTURE_BORDER_COLOR||pname==GL_TEXTURE_SWIZZLE_RGBA){gd_api_error(GL_INVALID_ENUM);return;}
    api_glTexParameterfv(target,pname,&value);
}
API(void,glTexParameteri,(GLenum target,GLenum pname,GLint value)){api_glTexParameterf(target,pname,value);}
API(void,glTexParameteriv,(GLenum target,GLenum pname,const GLint* values)){
    GLfloat f[4];int count=(pname==GL_TEXTURE_BORDER_COLOR||pname==GL_TEXTURE_SWIZZLE_RGBA)?4:1;for(int i=0;i<count;i++)f[i]=pname==GL_TEXTURE_BORDER_COLOR?(GLfloat)values[i]/INT_MAX:values[i];
    api_glTexParameterfv(target,pname,f);
}
API(void,glGetTexParameteriv,(GLenum target,GLenum pname,GLint* value)){
    if(!gd_api_state_change())return;
    GLenum native=parseTexTarget(target);
    if(pname==GL_TEXTURE_SWIZZLE_RGBA){
        for(unsigned i=0;i<4;i++)glGetTexParameteriv(native,GL_TEXTURE_SWIZZLE_R+i,&value[i]);
    }else glGetTexParameteriv(native,pname,value);
}
API(void,glGetTexParameterfv,(GLenum target,GLenum pname,GLfloat* value)){
    if(!gd_api_state_change())return;
    GLenum native=parseTexTarget(target);
    if(pname==GL_TEXTURE_SWIZZLE_RGBA){
        for(unsigned i=0;i<4;i++)glGetTexParameterfv(native,GL_TEXTURE_SWIZZLE_R+i,&value[i]);
    }else glGetTexParameterfv(native,pname,value);
}
static void texture_size(GLenum target,GLint level,GLint format,int w,int h){
    GLTexture* t=GLTexture_getBound(target);if(t&&level==0){t->width=w;t->height=h;t->originFormat=format;if(t->generateMipmap)glGenerateMipmap(parseTexTarget(target));}
}
/* GLES without EXT_render_snorm can sample RGBA8_SNORM but cannot
 * attach it for rendering. Use signed floating storage, never unsigned RGBA.
 * This is a precision promotion, not bit-exact SNORM blending emulation. */
GLenum gd_snorm_storage(GLenum format) {
    if(format==GL_RGBA8_SNORM && !currentRenderer->hostRenderSnorm &&
       (currentRenderer->hostColorFloat || currentRenderer->hostColorHalfFloat)) {
        if(!currentRenderer->snormFallbackReported){
            currentRenderer->snormFallbackReported=true;
            println("GladioFormatFallback logical=0x8f97 physical=0x881a reason=missing-EXT_render_snorm precision=promoted");
        }
        return GL_RGBA16F;
    }
    return format;
}
static void unpack_dense(GLint saved[7], bool restore);

/* GL_UNPACK_SWAP_BYTES reverses components or packed words, not whole texels. */
static unsigned swap_unit(GLenum type) {
    switch (type) {
    case GL_SHORT:
    case GL_UNSIGNED_SHORT:
    case GL_HALF_FLOAT:
    case GL_UNSIGNED_SHORT_5_6_5:
    case GL_UNSIGNED_SHORT_5_6_5_REV:
    case GL_UNSIGNED_SHORT_4_4_4_4:
    case GL_UNSIGNED_SHORT_4_4_4_4_REV:
    case GL_UNSIGNED_SHORT_5_5_5_1:
    case GL_UNSIGNED_SHORT_1_5_5_5_REV:
        return 2;
    case GL_INT:
    case GL_UNSIGNED_INT:
    case GL_FLOAT:
    case GL_FLOAT_32_UNSIGNED_INT_24_8_REV:
    case GL_UNSIGNED_INT_8_8_8_8:
    case GL_UNSIGNED_INT_8_8_8_8_REV:
    case GL_UNSIGNED_INT_2_10_10_10_REV:
    case GL_UNSIGNED_INT_24_8:
        return 4;
    default:
        return 1;
    }
}
static bool swap_unpack(GLsizei w, GLsizei h, GLsizei d, bool volume, GLenum format, GLenum type,
                        const void *data, GLint saved[7], void **output) {
    unsigned unit = swap_unit(type);
    GLBuffer *pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    if (!currentRenderer->unpackSwapBytes || unit == 1 || w <= 0 || h <= 0 || d <= 0 ||
        (!data && !pbo))
        return true;
    switch (format) {
    case GL_RED:
    case GL_RG:
    case GL_RGB:
    case GL_RGBA:
    case GL_RED_INTEGER:
    case GL_RG_INTEGER:
    case GL_RGB_INTEGER:
    case GL_RGBA_INTEGER:
    case GL_ALPHA:
    case GL_LUMINANCE:
    case GL_LUMINANCE_ALPHA:
    case GL_INTENSITY:
    case GL_DEPTH_COMPONENT:
    case GL_DEPTH_STENCIL:
        break;
    default:
        return true; /* Do not dereference data for invalid/unsupported formats. */
    }
    uint64_t bpp = upload_size(1, 1, format, type);
    if (!bpp)
        return true; /* Native validation still rejects unsupported types. */
    unpack_dense(saved, false);
    uint64_t stride =
        ((uint64_t)(saved[1] ? saved[1] : w) * bpp + saved[0] - 1) & ~(uint64_t)(saved[0] - 1);
    uint64_t row = (uint64_t)w * bpp, imageRows = volume && saved[5] ? saved[5] : h;
    if (row > INT_MAX || (uint64_t)h > INT_MAX / row || (uint64_t)d > INT_MAX / (row * h) ||
        (uint64_t)saved[2] > INT_MAX / bpp || (saved[3] && stride > INT_MAX / (uint64_t)saved[3]) ||
        (h > 1 && stride > INT_MAX / (uint64_t)(h - 1))) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto fail;
    }
    uint64_t image = 0;
    if (volume && (d > 1 || saved[6])) {
        if (imageRows > INT_MAX / stride) {
            gd_api_error(GL_OUT_OF_MEMORY);
            goto fail;
        }
        image = imageRows * stride;
        if ((d > 1 && image > INT_MAX / (uint64_t)(d - 1)) ||
            (saved[6] && image > INT_MAX / (uint64_t)saved[6])) {
            gd_api_error(GL_OUT_OF_MEMORY);
            goto fail;
        }
    }
    uint64_t first = (uint64_t)saved[2] * bpp + (uint64_t)saved[3] * stride;
    if (volume)
        first += (uint64_t)saved[6] * image;
    uint64_t dense = row * h * d;
    uint64_t end = first + (uint64_t)(d - 1) * image + (uint64_t)(h - 1) * stride + row;
    if (dense > INT_MAX || end > INT_MAX) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto fail;
    }
    if (pbo &&
        ((uintptr_t)data > (uint64_t)pbo->size || end > (uint64_t)pbo->size - (uintptr_t)data)) {
        gd_api_error(GL_INVALID_OPERATION);
        goto fail;
    }
    unsigned char *pixels = malloc(dense);
    if (!pixels) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto fail;
    }
    const unsigned char *input;
    if (pbo) {
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo->id);
        input = glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, (uintptr_t)data + first, end - first,
                                 GL_MAP_READ_BIT);
        if (!input) {
            free(pixels);
            goto fail;
        }
    } else
        input = (const unsigned char *)data + first;
    for (int z = 0; z < d; z++)
        for (int y = 0; y < h; y++) {
            const unsigned char *src = input + (size_t)z * image + (size_t)y * stride;
            unsigned char *dst = pixels + ((size_t)z * h + y) * w * bpp;
            for (size_t x = 0; x < (size_t)w * bpp; x += unit)
                for (unsigned k = 0; k < unit; k++)
                    dst[x + k] = src[x + unit - 1 - k];
        }
    if (pbo) {
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    }
    *output = pixels;
    return true;
fail:
    unpack_dense(saved, true);
    return false;
}
/* Desktop BGR uploads and 32-bit packed pixels need a portable layout even
   on GLES drivers without native BGRA. Preserve row skips and PBO offsets. */
static bool convert_bgr(GLsizei w, GLsizei h, GLsizei d, bool volume, GLenum* format, GLenum* type, const void* data, GLint saved[7],
                        void** output) {
    if(w<0||h<0||d<0){gd_api_error(GL_INVALID_VALUE);return false;}
    unsigned channels = *format == GL_BGR ? 3 : 4;
    bool reversed_word = *type == GL_UNSIGNED_INT_8_8_8_8;
    bool packed_5551 = *type == GL_UNSIGNED_SHORT_1_5_5_5_REV;
    bool packed_4444 = *type == GL_UNSIGNED_SHORT_4_4_4_4_REV;
    unsigned input_bytes = packed_5551 || packed_4444 ? 2 : channels;
    GLenum native = channels == 3 ? GL_RGB : GL_RGBA;
    if (*type != GL_UNSIGNED_BYTE && *type != GL_UNSIGNED_INT_8_8_8_8_REV && !reversed_word && !packed_5551 &&
        !packed_4444) {
        gd_api_error(GL_INVALID_ENUM);
        return false;
    }
    if (channels == 3 && *type != GL_UNSIGNED_BYTE) {
        gd_api_error(GL_INVALID_OPERATION);
        return false;
    }
    GLBuffer* pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    if (!w || !h || !d || (!data && !pbo)) {
        *format = native;
        *type = GL_UNSIGNED_BYTE;
        return true;
    }
    unpack_dense(saved, false);
    uint64_t stride =
        ((uint64_t)(saved[1] ? saved[1] : w) * input_bytes + saved[0] - 1) & ~(uint64_t)(saved[0] - 1);
    uint64_t rows=volume&&saved[5]?saved[5]:h;
    uint64_t bytes=(uint64_t)w*h*channels;
    if(stride>INT_MAX || rows>INT_MAX/stride || bytes>INT_MAX || (uint64_t)d>INT_MAX/bytes) {
        gd_api_error(GL_OUT_OF_MEMORY);goto fail;
    }
    uint64_t image=rows*stride;
    uint64_t first = (uint64_t)saved[2] * input_bytes + (uint64_t)saved[3] * stride;
    if(volume)first+=(uint64_t)saved[6]*image;
    uint64_t end = first + (uint64_t)(d-1)*image + (uint64_t)(h - 1) * stride + (uint64_t)w * input_bytes;
    bytes*=d;
    if (end > INT_MAX) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto fail;
    }
    if (pbo && ((uintptr_t)data > (uint64_t)pbo->size || end > (uint64_t)pbo->size - (uintptr_t)data)) {
        gd_api_error(GL_INVALID_OPERATION);
        goto fail;
    }
    unsigned char* pixels = malloc(bytes);
    if (!pixels) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto fail;
    }
    const unsigned char* input;
    if (pbo) {
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo->id);
        input =
            glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, (uintptr_t)data + first, end - first, GL_MAP_READ_BIT);
        if (!input) {
            free(pixels);
            goto fail;
        }
    } else
        input = (const unsigned char*)data + first;
    for (int z=0;z<d;z++) for (int y = 0; y < h; y++) {
        const unsigned char* src = input + (size_t)z*image + (size_t)y * stride;
        unsigned char* dst = pixels + ((size_t)z*h+y) * w * channels;
        for (int x = 0; x < w; x++, src += input_bytes, dst += channels) {
            unsigned char swapped[4];
            const unsigned char* original=src;
            unsigned unit=currentRenderer->unpackSwapBytes?swap_unit(*type):1;
            if(unit>1){for(unsigned k=0;k<input_bytes;k++)swapped[k]=src[(k/unit)*unit+unit-1-k%unit];src=swapped;}
            if (packed_5551 || packed_4444) {
                uint16_t pixel;
                memcpy(&pixel, src, sizeof(pixel));
                if (packed_5551) {
                    dst[0] = ((pixel >> 10) & 31) * 255 / 31;
                    dst[1] = ((pixel >> 5) & 31) * 255 / 31;
                    dst[2] = (pixel & 31) * 255 / 31;
                    dst[3] = (pixel >> 15) * 255;
                } else {
                    dst[0] = ((pixel >> 8) & 15) * 17;
                    dst[1] = ((pixel >> 4) & 15) * 17;
                    dst[2] = (pixel & 15) * 17;
                    dst[3] = (pixel >> 12) * 17;
                }
            } else if (reversed_word) {
                dst[0] = src[1];
                dst[1] = src[2];
                dst[2] = src[3];
                dst[3] = src[0];
            } else {
                dst[0] = src[2];
                dst[1] = src[1];
                dst[2] = src[0];
                if (channels == 4)
                    dst[3] = src[3];
            }
            src=original;
        }
    }
    if (pbo) {
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    }
    *format = native;
    *type = GL_UNSIGNED_BYTE;
    *output = pixels;
    return true;
fail:
    unpack_dense(saved, true);
    return false;
}

static bool native_bgra_type(GLenum format, GLenum type) {
    if(currentRenderer->unpackSwapBytes&&swap_unit(type)>1)return false;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return currentRenderer->nativeBGRAUpload && format==GL_BGRA &&
        (type==GL_UNSIGNED_BYTE || type==GL_UNSIGNED_INT_8_8_8_8_REV);
#else
    return currentRenderer->nativeBGRAUpload && format==GL_BGRA && type==GL_UNSIGNED_BYTE;
#endif
}
static bool prepare_upload(GLsizei w, GLsizei h, GLint* internal, GLenum* format, GLenum* type,
                           const void* pixels, GLint saved[7], void** staging) {
    if (*format != GL_BGR && *format != GL_BGRA)
        return swap_unpack(w,h,1,false,*format,*type,pixels,saved,staging);
    return convert_bgr(w, h, 1, false, format, type, pixels, saved, staging);
}
/* Convert normalized scalar transfers to the floating backing. Packing and
 * byte swapping belong to the transfer, not the storage. No staging is kept
 * after upload; render-target allocation with NULL needs no pixel buffer. */
static double snorm_component(const unsigned char* src, GLenum type, bool swap) {
    unsigned n=swap_unit(type); unsigned char bytes[4];
    for(unsigned i=0;i<n;i++) bytes[i]=src[swap?n-1-i:i];
    switch(type) {
    case GL_BYTE: {int8_t v;memcpy(&v,bytes,1);return MAX(-1.0,v/127.0);}
    case GL_UNSIGNED_BYTE:return bytes[0]/255.0;
    case GL_SHORT:{int16_t v;memcpy(&v,bytes,2);return MAX(-1.0,v/32767.0);}
    case GL_UNSIGNED_SHORT:{uint16_t v;memcpy(&v,bytes,2);return v/65535.0;}
    case GL_INT:{int32_t v;memcpy(&v,bytes,4);return MAX(-1.0,v/2147483647.0);}
    case GL_UNSIGNED_INT:{uint32_t v;memcpy(&v,bytes,4);return v/4294967295.0;}
    case GL_FLOAT:{float v;memcpy(&v,bytes,4);return v;}
    case GL_HALF_FLOAT:{uint16_t v;memcpy(&v,bytes,2);unsigned e=(v>>10)&31,m=v&1023;
        double q=e==31?(m?NAN:INFINITY):e?ldexp(1.0+m/1024.0,(int)e-15):ldexp((double)m,-24);
        return v&0x8000?-q:q;}
    default:return 0;
    }
}
static bool snorm_upload(GLsizei w, GLsizei h, GLsizei d, bool volume,
                         GLenum* format, GLenum* type, const void* data,
                         GLint saved[7], void** output) {
    GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    unsigned channels;
    switch(*format){case GL_RED:channels=1;break;case GL_RG:channels=2;break;
    case GL_RGB:case GL_BGR:channels=3;break;case GL_RGBA:case GL_BGRA:channels=4;break;
    default:gd_api_error(GL_INVALID_ENUM);return false;}
    unsigned bits[4]={0},packed=0;bool reverse=false;
    switch(*type){case GL_BYTE:case GL_UNSIGNED_BYTE:case GL_SHORT:case GL_UNSIGNED_SHORT:
    case GL_INT:case GL_UNSIGNED_INT:case GL_FLOAT:case GL_HALF_FLOAT:break;
    case GL_UNSIGNED_BYTE_2_3_3_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_BYTE_3_3_2:packed=1;bits[0]=bits[1]=3;bits[2]=2;break;
    case GL_UNSIGNED_SHORT_5_6_5_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_SHORT_5_6_5:packed=2;bits[0]=bits[2]=5;bits[1]=6;break;
    case GL_UNSIGNED_SHORT_4_4_4_4_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_SHORT_4_4_4_4:packed=2;for(int i=0;i<4;i++)bits[i]=4;break;
    case GL_UNSIGNED_SHORT_1_5_5_5_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_SHORT_5_5_5_1:packed=2;bits[0]=bits[1]=bits[2]=5;bits[3]=1;break;
    case GL_UNSIGNED_INT_8_8_8_8_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_INT_8_8_8_8:packed=4;for(int i=0;i<4;i++)bits[i]=8;break;
    case GL_UNSIGNED_INT_2_10_10_10_REV:reverse=true; /* fall through */
    case GL_UNSIGNED_INT_10_10_10_2:packed=4;bits[0]=bits[1]=bits[2]=10;bits[3]=2;break;
    default:gd_api_error(GL_INVALID_OPERATION);return false;}
    if(packed && channels!=(bits[3]?4u:3u)){gd_api_error(GL_INVALID_OPERATION);return false;}
    if(w<=0 || h<=0 || d<=0 || (!data&&!pbo)) {*format=GL_RGBA;*type=GL_FLOAT;return true;}
    unsigned component=swap_unit(*type), bpp=packed?packed:channels*component;
    /* BYTE/UBYTE have one-byte components. */
    unpack_dense(saved,false);
    uint64_t row=(uint64_t)w*bpp;
    uint64_t stride=((uint64_t)(saved[1]?saved[1]:w)*bpp+saved[0]-1)&~(uint64_t)(saved[0]-1);
    uint64_t rows=volume&&saved[5]?saved[5]:h;
    if(stride>INT_MAX || rows>INT_MAX/stride){gd_api_error(GL_OUT_OF_MEMORY);goto fail;}
    uint64_t image=stride*rows;
    if((uint64_t)saved[2]>INT_MAX/bpp || (uint64_t)saved[3]>INT_MAX/stride ||
       (volume && (uint64_t)saved[6]>INT_MAX/image)){gd_api_error(GL_OUT_OF_MEMORY);goto fail;}
    uint64_t first=(uint64_t)saved[2]*bpp+(uint64_t)saved[3]*stride+(volume?(uint64_t)saved[6]*image:0);
    uint64_t bytes=(uint64_t)w*h;
    if(bytes>INT_MAX/16 || (uint64_t)d>INT_MAX/(bytes*16)) {gd_api_error(GL_OUT_OF_MEMORY);goto fail;}
    bytes*=d*16;
    /* Cap transfer address arithmetic before multiplying potentially large
       image strides by a user-supplied skip or layer count. */
    if(stride>INT_MAX || image>INT_MAX || first>INT_MAX ||
       (uint64_t)(d-1)*image+(uint64_t)(h-1)*stride+row>INT_MAX-first){gd_api_error(GL_OUT_OF_MEMORY);goto fail;}
    uint64_t end=first+(uint64_t)(d-1)*image+(uint64_t)(h-1)*stride+row;
    if(pbo && ((uintptr_t)data>(uint64_t)pbo->size || end>(uint64_t)pbo->size-(uintptr_t)data)) {gd_api_error(GL_INVALID_OPERATION);goto fail;}
    float* result=malloc(bytes);if(!result){gd_api_error(GL_OUT_OF_MEMORY);goto fail;}
    const unsigned char* input;
    if(pbo){glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo->id);
        input=glMapBufferRange(GL_PIXEL_UNPACK_BUFFER,(uintptr_t)data+first,end-first,GL_MAP_READ_BIT);
        if(!input){free(result);goto fail;}}
    else input=(const unsigned char*)data+first;
    for(int z=0;z<d;z++)for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        const unsigned char* src=input+(size_t)z*image+(size_t)y*stride+(size_t)x*bpp;
        float* dst=result+(((size_t)z*h+y)*w+x)*4;
        dst[0]=dst[1]=dst[2]=0;dst[3]=1;
        uint32_t word=0;unsigned shift=reverse?0:packed*8;
        if(packed){
            unsigned char bytes[4];for(unsigned i=0;i<packed;i++)bytes[i]=src[currentRenderer->unpackSwapBytes?packed-1-i:i];
            if(packed==1)word=bytes[0];else if(packed==2){uint16_t v;memcpy(&v,bytes,2);word=v;}else memcpy(&word,bytes,4);
        }
        for(unsigned c=0;c<channels;c++){
            double v;
            if(packed){if(!reverse)shift-=bits[c];unsigned mask=(1u<<bits[c])-1;v=((word>>shift)&mask)/(double)mask;if(reverse)shift+=bits[c];}
            else v=snorm_component(src+c*component,*type,currentRenderer->unpackSwapBytes);
            unsigned out=(*format==GL_BGR||*format==GL_BGRA)&&c<3?2-c:c;
            dst[out]=(float)(nearbyint(fmax(-1.0,fmin(1.0,v))*127.0)/127.0);
        }
    }
    if(pbo){glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);}
    *output=result;*format=GL_RGBA;*type=GL_FLOAT;return true;
fail:unpack_dense(saved,true);return false;
}
static bool texture_storage_immutable(GLenum target, GLTexture* t, bool* known) {
    if (t && t->immutable) {
        if (known) *known = true;
        return t->immutable == 2;
    }
    GLint value = 0;
    glGetTexParameteriv(parseTexTarget(target) >= GL_TEXTURE_CUBE_MAP_POSITIVE_X &&
                        parseTexTarget(target) <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z ? GL_TEXTURE_CUBE_MAP : parseTexTarget(target),
                        GL_TEXTURE_IMMUTABLE_FORMAT, &value);
    if (t) t->immutable = value ? 2 : 1;
    if (known) *known = true;
    return value != 0;
}

API(void, glTexImage2D,
    (GLenum target, GLint level, GLint internal, GLsizei width, GLsizei height, GLint border, GLenum format,
     GLenum type, const void* pixels)) { GD_STARTUP_WATCH();
    if (!gd_api_state_change())
        return;
    gd_invalidate_resolve_metadata();
    if (target == GL_PROXY_TEXTURE_2D) {
        if (width < 0 || height < 0 || level < 0 || level > 30 || border) {
            if (level >= 0 && level <= 30) {
                currentRenderer->proxyTex2D[level].width = 0;
                currentRenderer->proxyTex2D[level].height = 0;
                currentRenderer->proxyTex2D[level].internalFormat = 0;
            }
            gd_api_error(GL_INVALID_VALUE);
            return;
        }
        GLint maxSize = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
        GLint maxDim = level < 31 ? (maxSize >> level) : 0;
        if (maxDim > 0 && width <= maxDim && height <= maxDim) {
            currentRenderer->proxyTex2D[level].width = width;
            currentRenderer->proxyTex2D[level].height = height;
            currentRenderer->proxyTex2D[level].internalFormat = internal;
        } else {
            currentRenderer->proxyTex2D[level].width = 0;
            currentRenderer->proxyTex2D[level].height = 0;
            currentRenderer->proxyTex2D[level].internalFormat = 0;
        }
        return;
    }
    if (!tex_target(target)) {
        gd_api_error(GL_INVALID_ENUM);
        return;
    }
    if (width < 0 || height < 0 || level < 0 || level > 30 || border) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if(texture_storage_immutable(target,GLTexture_getBound(target),NULL)){gd_api_error(GL_INVALID_OPERATION);return;}
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    uint64_t payload=upload_size(width,height,format,type);
    GLint original = internal, saved[7];
    GLenum native = parseTexTarget(target);
    void* staging = NULL;
    if ((internal==GL_RGBA8 || internal==GL_RGBA) && native_bgra_type(format,type)) {
        GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glTexImage2D(native,level,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo?pbo->id:0);
        if(pixels||pbo)glTexSubImage2D(native,level,0,0,width,height,GL_BGRA,GL_UNSIGNED_BYTE,pixels);
        gd_bc_forget(GLTexture_getBound(target),native,level);
        if(GLTexture_getBound(target))GLTexture_getBound(target)->immutable=1;
        texture_size(target,level,original,width,height);
        gd_profile_end(&currentRenderer->profile,GD_UPLOAD,profile,payload);
        return;
    }
    bool promoted=gd_snorm_storage(internal)!=internal;
    if(promoted) {
        if(!snorm_upload(width,height,1,false,&format,&type,pixels,saved,&staging))return;
        internal=GL_RGBA16F;
    } else if (!prepare_upload(width, height, &internal, &format, &type, pixels, saved, &staging))
        return;
    convertTexImageFormat(native, &internal, &format, &type, NULL, 0);
    glTexImage2D(native, level, internal, width, height, 0, format, type, staging ? staging : pixels);
    if (staging) {
        unpack_dense(saved, true);
        free(staging);
    }
    gd_bc_forget(GLTexture_getBound(target), native, level);
    if(GLTexture_getBound(target))GLTexture_getBound(target)->immutable=1;
    gd_snorm_define(GLTexture_getBound(target),native,level,promoted);
    texture_size(target, level, original, width, height);
    gd_profile_end(&currentRenderer->profile,GD_UPLOAD,profile,payload);
}
/* Legacy allocation already chose R/RG storage and the texture swizzle.
 * Subimage updates translate the transfer enum only: never rewrite that
 * swizzle or walk PBO data for these byte-compatible channel layouts. */
static GLenum subimage_format(GLenum format) {
    switch(format) {
    case GL_ALPHA: case GL_LUMINANCE: case GL_INTENSITY: return GL_RED;
    case GL_LUMINANCE_ALPHA: return GL_RG;
    default: return format;
    }
}
API(void, glTexSubImage2D,
    (GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type,
     const void* data)) { GD_STARTUP_WATCH();
    if (!gd_api_state_change())
        return;
    if (w < 0 || h < 0) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    uint64_t payload=upload_size(w,h,format,type);
    GLint saved[7];
    void* staging = NULL;
    GLTexture* texture=GLTexture_getBound(target);
    if(level==0 && texture && (texture->originFormat==GL_RGBA8||texture->originFormat==GL_RGBA) &&
       native_bgra_type(format,type)) {
        glTexSubImage2D(parseTexTarget(target),level,x,y,w,h,GL_BGRA,GL_UNSIGNED_BYTE,data);
        gd_profile_end(&currentRenderer->profile,GD_UPLOAD,profile,payload);
        return;
    }
    /* The image's storage may be RGBA, BGRA or sRGB. RGBA staging keeps
       subimage uploads valid independently of the original upload path. */
    if(gd_snorm_level(texture,parseTexTarget(target),level)) {
        if(!snorm_upload(w,h,1,false,&format,&type,data,saved,&staging))return;
    } else if (!prepare_upload(w,h,NULL,&format,&type,data,saved,&staging))
        return;
    glTexSubImage2D(parseTexTarget(target), level, x, y, w, h, subimage_format(format), type, staging ? staging : data);
    gd_profile_end(&currentRenderer->profile,GD_UPLOAD,profile,payload);
    if (staging) {
        unpack_dense(saved, true);
        free(staging);
    }
}
API(void,glTexImage1D,(GLenum target,GLint level,GLint internal,GLsizei width,GLint border,GLenum format,GLenum type,const void* pixels)){
    if(target!=GL_TEXTURE_1D){gd_api_error(GL_INVALID_ENUM);return;}api_glTexImage2D(target,level,internal,width,1,border,format,type,pixels);
}
API(void,glTexSubImage1D,(GLenum target,GLint level,GLint x,GLsizei width,GLenum format,GLenum type,const void* pixels)){
    api_glTexSubImage2D(target,level,x,0,width,1,format,type,pixels);
}
static bool native_s3tc(GLenum format);
static void profile_array_image(const char* call,GLenum target,GLint level,GLenum format,GLsizei w,GLsizei h,GLsizei d) {
    GLRenderer* r=currentRenderer;
    if(!r->profile.enabled || r->atlasImageDumps>=24 || target!=GL_TEXTURE_2D_ARRAY)return;
    r->atlasImageDumps++;
    println("GladioAtlasUpload call=%s texture=%u unit=%u level=%d size=%dx%dx%d format=0x%x",
            call,GLTexture_getBindingId(target),r->clientState.activeTexture,level,w,h,d,format);
}
API(void,glTexImage3D,(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei d,GLint border,GLenum format,GLenum type,const void* pixels)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();GLint original=internal,saved[7];void* staging=NULL;
    if(w<0||h<0||d<0||level<0||level>30||border){gd_api_error(GL_INVALID_VALUE);return;}
    if(texture_storage_immutable(target,GLTexture_getBound(target),NULL)){gd_api_error(GL_INVALID_OPERATION);return;}
    /* Desktop applications may allocate a compressed array using TexImage
       with NULL, then fill it using CompressedTexSubImage. Use the same
       native/decode allocation and level descriptor as CompressedTexImage. */
    bool byteColor=type==GL_UNSIGNED_BYTE && (format==GL_RGBA||format==GL_RGB||format==GL_BGRA||format==GL_BGR);
    bool arrayTarget=target==GL_TEXTURE_2D_ARRAY||target==GL_TEXTURE_CUBE_MAP_ARRAY;
    if(arrayTarget && isCompressedFormat(internal) && byteColor && !pixels && !GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER) && w>0 && h>0 && d>0) {
        if(w>16384||h>16384){gd_api_error(GL_INVALID_VALUE);return;}
        uint64_t bytes=(uint64_t)getCompressedImageSize(internal,w,h,0)*(uint64_t)d;
        if(bytes>INT_MAX){gd_api_error(GL_OUT_OF_MEMORY);return;}
        gd_compressed_image_3d(parseTexTarget(target),level,internal,w,h,d,border,(GLsizei)bytes,NULL);
        profile_array_image("TexImage3D-BC",target,level,native_s3tc(internal)?internal:GL_RGBA8,w,h,d);
        return;
    }
    bool promoted=gd_snorm_storage(internal)!=internal;
    if(promoted) {if(!snorm_upload(w,h,d,true,&format,&type,pixels,saved,&staging))return;internal=GL_RGBA16F;}
    else if(format==GL_BGR||format==GL_BGRA) {
        if(!convert_bgr(w,h,d,true,&format,&type,pixels,saved,&staging))return;
    } else if(!swap_unpack(w,h,d,true,format,type,pixels,saved,&staging))return;
    convertTexImageFormat(parseTexTarget(target),&internal,&format,&type,NULL,0);
    glTexImage3D(parseTexTarget(target),level,internal,w,h,d,border,format,type,staging?staging:pixels);
    if(staging){unpack_dense(saved,true);free(staging);}
    gd_bc_forget(GLTexture_getBound(target),parseTexTarget(target),level);
    if(GLTexture_getBound(target))GLTexture_getBound(target)->immutable=1;
    gd_snorm_define(GLTexture_getBound(target),parseTexTarget(target),level,promoted);
    texture_size(target,level,original,w,h);
    profile_array_image("TexImage3D",target,level,internal,w,h,d);
}
API(void,glTexSubImage3D,(GLenum target,GLint level,GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,GLenum format,GLenum type,const void* pixels)){ GD_STARTUP_WATCH();
    if(!gd_api_state_change())return;GLint saved[7];void* staging=NULL;
    if(gd_snorm_level(GLTexture_getBound(target),parseTexTarget(target),level)) {
        if(!snorm_upload(w,h,d,true,&format,&type,pixels,saved,&staging))return;
    } else if(format==GL_BGR||format==GL_BGRA) {
        if(!convert_bgr(w,h,d,true,&format,&type,pixels,saved,&staging))return;
    } else if(!swap_unpack(w,h,d,true,format,type,pixels,saved,&staging))return;
    glTexSubImage3D(parseTexTarget(target),level,x,y,z,w,h,d,subimage_format(format),type,staging?staging:pixels);
    profile_array_image("TexSubImage3D",target,level,format,w,h,d);
    if(staging){unpack_dense(saved,true);free(staging);}
}
static bool native_s3tc(GLenum format) {
    return format >= 0x83f0 && format <= 0x83f3 && (currentRenderer->hostS3TC & (1u << (format - 0x83f0)));
}
static bool upload_ok(void) {
    GLenum error = glGetError();
    if (error) {
        gd_api_error(error);
        return false;
    }
    return true;
}
static bool compressed_bounds(GLsizei w, GLsizei h, GLsizei size, GLenum format, const void* data) {
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || size != getCompressedImageSize(format, w, h, 0)) {
        gd_api_error(GL_INVALID_VALUE);
        return false;
    }
    GLBuffer* pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    if (pbo &&
        ((uintptr_t)data > (uint64_t)pbo->size || (uint64_t)size > (uint64_t)pbo->size - (uintptr_t)data)) {
        gd_api_error(GL_INVALID_OPERATION);
        return false;
    }
    return true;
}
static void* decode_blocks(GLenum format, int w, int h, int size, const void* data) {
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || size < getCompressedImageSize(format, w, h, 0)) {
        gd_api_error(GL_INVALID_VALUE);
        return NULL;
    }
    GLBuffer* pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    void* mapped = NULL;
    const void* input = data;
    if (pbo) {
        if ((uintptr_t)data > (uint64_t)pbo->size || (uint64_t)size > (uint64_t)pbo->size - (uintptr_t)data) {
            gd_api_error(GL_INVALID_OPERATION);
            return NULL;
        }
        mapped = glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, (GLintptr)data, size, GL_MAP_READ_BIT);
        input = mapped;
    }
    if (!input)
        return NULL;
    void* aligned = NULL;
    if ((uintptr_t)input % 8) {
        aligned = malloc(size);
        if (!aligned) {
            if (mapped)
                glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
            return NULL;
        }
        memcpy(aligned, input, size);
        input = aligned;
    }
    void* rgba = decompressTexImage2D(format, w, h, (void*)input, h >= 128 ? gd_decode_pool() : NULL);
    free(aligned);
    if (mapped)
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
    if (!rgba)
        gd_api_error(GL_OUT_OF_MEMORY);
    return rgba;
}
static void unpack_dense(GLint saved[7], bool restore) {
    const GLenum names[] = {GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH, GL_UNPACK_SKIP_PIXELS,
                            GL_UNPACK_SKIP_ROWS, GL_PIXEL_UNPACK_BUFFER_BINDING, GL_UNPACK_IMAGE_HEIGHT, GL_UNPACK_SKIP_IMAGES};
    if (!restore) {
        for (int i = 0; i < 7; i++)
            glGetIntegerv(names[i], &saved[i]);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        for (int i = 0; i < 7; i++)if(i!=4)
            glPixelStorei(names[i], i ? 0 : 1);
    } else {
        for (int i = 0; i < 7; i++)if(i!=4)
            glPixelStorei(names[i], saved[i]);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, saved[4]);
    }
}
API(void, glCompressedTexImage2D,
    (GLenum target, GLint level, GLenum internal, GLsizei w, GLsizei h, GLint border, GLsizei size,
     const void* data)) { GD_STARTUP_WATCH();
    if (!gd_api_state_change())
        return;
    gd_invalidate_resolve_metadata();
    if (!isCompressedFormat(internal)) {
        glCompressedTexImage2D(parseTexTarget(target), level, internal, w, h, border, size, data);
        texture_size(target, level, internal, w, h);
        return;
    }
    if (!tex_target(target) || level < 0 || level > 30 || border ||
        !compressed_bounds(w, h, size, internal, data)) {
        if (border || level < 0 || level > 30)
            gd_api_error(GL_INVALID_VALUE);
        else if (!tex_target(target))
            gd_api_error(GL_INVALID_ENUM);
        return;
    }
    GLenum native = parseTexTarget(target);
    GLTexture* t = GLTexture_getBound(target);
    bool pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER) != NULL, has_data = data || pbo;
    if (native_s3tc(internal) && t && !t->generateMipmap &&
        (native == GL_TEXTURE_2D ||
         (native >= GL_TEXTURE_CUBE_MAP_POSITIVE_X && native <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z))) {
        /* No decode, RGBA allocation, pixel-store changes or PBO mapping. */
        upload_ok();
        glCompressedTexImage2D(native, level, internal, w, h, 0, size, data);
        if (!upload_ok())
            return;
        GDBCLevel* entry = gd_bc_define(t, native, level, internal, w, h, true);
        if (!entry || (has_data && !gd_bc_update(entry, 0, 0, w, h, data, pbo)))
            gd_api_error(GL_OUT_OF_MEMORY);
        texture_size(target, level, internal, w, h);
        return;
    }
    void* rgba = has_data ? decode_blocks(internal, w, h, size, data) : NULL;
    if (has_data && !rgba)
        return;
    GLint saved[7];
    unpack_dense(saved, false);
    glTexImage2D(parseTexTarget(target), level, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    unpack_dense(saved, true);
    free(rgba);
    gd_bc_define(t, native, level, internal, w, h, false);
    texture_size(target, level, internal, w, h);
}
API(void, glCompressedTexSubImage2D,
    (GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLsizei size,
     const void* data)) { GD_STARTUP_WATCH();
    if (!gd_api_state_change())
        return;
    if (!isCompressedFormat(format)) {
        glCompressedTexSubImage2D(parseTexTarget(target), level, x, y, w, h, format, size, data);
        return;
    }
    if (!w || !h)
        return;
    if (!tex_target(target)) {
        gd_api_error(GL_INVALID_ENUM);
        return;
    }
    if (level < 0 || level > 30) {
        gd_api_error(GL_INVALID_VALUE);
        return;
    }
    if (!compressed_bounds(w, h, size, format, data))
        return;
    GLenum native = parseTexTarget(target);
    GLTexture* t = GLTexture_getBound(target);
    GDBCLevel* entry = gd_bc_level(t, native, level);
    if (entry && entry->native) {
        bool pbo = GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER) != NULL;
        if (!pbo && !data) {
            gd_api_error(GL_INVALID_OPERATION);
            return;
        }
        upload_ok();
        glCompressedTexSubImage2D(native, level, x, y, w, h, format, size, data);
        if (!upload_ok())
            return;
        if (!gd_bc_update(entry, x, y, w, h, data, pbo))
            gd_api_error(GL_INVALID_OPERATION);
        return;
    }
    void* rgba = decode_blocks(format, w, h, size, data);
    if (!rgba)
        return;
    GLint saved[7];
    unpack_dense(saved, false);
    glTexSubImage2D(parseTexTarget(target), level, x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    unpack_dense(saved, true);
    free(rgba);
}
API(void, glGenerateMipmap, (GLenum target)) {
    if (!gd_api_state_change())
        return;
    gd_invalidate_resolve_metadata();
    upload_ok();
    glGenerateMipmap(parseTexTarget(target));
    if (!upload_ok())
        return;
    /* Keep native backing metadata after successful generation, but never
       return stale compressed blocks for a generated mip. */
    GLTexture* t = GLTexture_getBound(target);
    if (t) {
        GDBCLevel* p = t->bcLevels;
        while (p) {
            GDBCLevel* next = p->next;
            if (p->level > 0)
                gd_bc_forget(t, p->target, p->level);
            p = next;
        }
        GLenum faces[] = {GL_TEXTURE_2D,
                          GL_TEXTURE_CUBE_MAP_POSITIVE_X,
                          GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
                          GL_TEXTURE_CUBE_MAP_POSITIVE_Y,
                          GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
                          GL_TEXTURE_CUBE_MAP_POSITIVE_Z,
                          GL_TEXTURE_CUBE_MAP_NEGATIVE_Z};
        for (unsigned face = 0; face < sizeof(faces) / sizeof(faces[0]); face++) {
            if(gd_snorm_level(t,faces[face],0))
                for(int i=1,w=t->width,h=t->height;w>1||h>1;i++){
                    w=MAX(1,w/2);h=MAX(1,h/2);gd_snorm_define(t,faces[face],i,true);
                }
            GDBCLevel* base = gd_bc_level(t, faces[face], 0);
            if (!base)
                continue;
            for (int i = 1, w = base->width, h = base->height; w > 1 || h > 1; i++) {
                w = MAX(1, w / 2);
                h = MAX(1, h / 2);
                gd_bc_define(t, faces[face], i, base->format, w, h, base->native);
            }
        }
    }
}
API(void, glTexStorage2D, (GLenum target, GLsizei levels, GLenum internal, GLsizei w, GLsizei h)) {
    if (!gd_api_state_change())
        return;
    gd_invalidate_resolve_metadata();
    GLenum native = parseTexTarget(target);
    bool bc = isCompressedFormat(internal);
    bool direct = bc && native_s3tc(internal);
    upload_ok();
    glTexStorage2D(native, levels, bc && !direct ? GL_RGBA8 : gd_snorm_storage(internal), w, h);
    if (!upload_ok())
        return;
    GLTexture* t = GLTexture_getBound(target);
    if (!t)
        return;
    gd_bc_clear(t);
    t->width = w;
    t->height = h;
    t->originFormat = internal;
    t->immutable = 2;
    if(gd_snorm_storage(internal)!=internal) for(int i=0;i<levels;i++) {
        if(native==GL_TEXTURE_CUBE_MAP) for(GLenum face=GL_TEXTURE_CUBE_MAP_POSITIVE_X;face<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;face++)gd_snorm_define(t,face,i,true);
        else gd_snorm_define(t,native,i,true);
    }
    if (bc)
        for (int i = 0; i < levels; i++) {
            if (native == GL_TEXTURE_CUBE_MAP) {
                for (GLenum face = GL_TEXTURE_CUBE_MAP_POSITIVE_X; face <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z;
                     face++)
                    gd_bc_define(t, face, i, internal, MAX(1, w >> i), MAX(1, h >> i), direct);
            } else
                gd_bc_define(t, native, i, internal, MAX(1, w >> i), MAX(1, h >> i), direct);
        }
}
API(void,glGenFramebuffers,(GLsizei n,GLuint* ids)){if(gd_api_state_change())glGenFramebuffers(n,ids);}
API(void,glBindFramebuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;if(target!=GL_FRAMEBUFFER&&target!=GL_READ_FRAMEBUFFER&&target!=GL_DRAW_FRAMEBUFFER){gd_api_error(GL_INVALID_ENUM);return;}
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    GLClientState* s=&currentRenderer->clientState;
    GLuint draw=id?id:gd_default_framebuffer(GL_DRAW_FRAMEBUFFER);
    GLuint read=id?id:gd_default_framebuffer(GL_READ_FRAMEBUFFER);
    bool changed=false;
    if(target==GL_FRAMEBUFFER && draw==read){
        if(s->framebuffer[1]!=draw||s->framebuffer[2]!=read){
            glBindFramebuffer(GL_FRAMEBUFFER,draw);s->framebuffer[0]=s->framebuffer[1]=s->framebuffer[2]=draw;changed=true;
        }
    }else{
        if(target==GL_FRAMEBUFFER||target==GL_DRAW_FRAMEBUFFER){
            if(s->framebuffer[1]!=draw){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);s->framebuffer[0]=s->framebuffer[1]=draw;changed=true;}
        }
        if(target==GL_FRAMEBUFFER||target==GL_READ_FRAMEBUFFER){
            if(s->framebuffer[2]!=read){glBindFramebuffer(GL_READ_FRAMEBUFFER,read);s->framebuffer[2]=read;changed=true;}
        }
    }
    if(changed)gd_context_update_clip();
    gd_profile_end(&currentRenderer->profile,GD_FRAMEBUFFER_BIND,profile,0);
}
API(void,glDeleteFramebuffers,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++){if(!ids[i])continue;
        if(currentRenderer->clientState.framebuffer[1]==ids[i])api_glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        if(currentRenderer->clientState.framebuffer[2]==ids[i])api_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
        glDeleteFramebuffers(1,&ids[i]);}
}
API(void,glFramebufferTexture,(GLenum target,GLenum attachment,GLuint id,GLint level)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();
    GLTexture* t=id?GLTexture_get(id):NULL;
    glFramebufferTexture(target,attachment,t?t->id:0,level);
}
API(void,glFramebufferTexture2D,(GLenum target,GLenum attachment,GLenum textarget,GLuint id,GLint level)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();GLTexture* t=id?GLTexture_get(id):NULL;
    glFramebufferTexture2D(target,attachment,parseTexTarget(textarget),t?t->id:0,level);
}
API(void,glFramebufferTextureLayer,(GLenum target,GLenum attachment,GLuint id,GLint level,GLint layer)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();GLTexture* t=id?GLTexture_get(id):NULL;
    if(t&&t->type==GL_TEXTURE_CUBE_MAP) {
        if(layer<0||layer>=6){gd_api_error(GL_INVALID_VALUE);return;}
        glFramebufferTexture2D(target,attachment,GL_TEXTURE_CUBE_MAP_POSITIVE_X+layer,t->id,level);
    } else glFramebufferTextureLayer(target,attachment,t?t->id:0,level,layer);
}
API(void,glGetFramebufferAttachmentParameteriv,(GLenum target,GLenum attachment,GLenum pname,GLint* params)){
    if(!gd_api_state_change())return;
    if(target==GL_FRAMEBUFFER||target==GL_DRAW_FRAMEBUFFER||target==GL_READ_FRAMEBUFFER){
        GLuint bound=currentRenderer->clientState.framebuffer[target==GL_READ_FRAMEBUFFER?2:1];
        if(bound==gd_default_framebuffer(target)){
            /* Desktop framebuffer zero is either an EGL surface or a private FBO. */
            switch(attachment){
            case GL_FRONT_LEFT:case GL_BACK_LEFT:attachment=bound?GL_COLOR_ATTACHMENT0:GL_BACK;break;
            case GL_DEPTH:if(bound)attachment=GL_DEPTH_ATTACHMENT;break;
            case GL_STENCIL:if(bound)attachment=GL_STENCIL_ATTACHMENT;break;
            default:glGetFramebufferAttachmentParameteriv(target,attachment,pname,params);return;
            }
            if(bound&&pname==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE){
                GLint type=GL_NONE;
                glGetFramebufferAttachmentParameteriv(target,attachment,pname,&type);
                *params=type==GL_NONE?GL_NONE:GL_FRAMEBUFFER_DEFAULT;
                return;
            }
        }
    }
    glGetFramebufferAttachmentParameteriv(target,attachment,pname,params);
    if(pname==GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE ||
       (pname>=GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE && pname<=GL_FRAMEBUFFER_ATTACHMENT_ALPHA_SIZE)) {
        GLint kind=0,name=0,level=0,face=0;
        glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&kind);
        if(kind==GL_TEXTURE){
            glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
            glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
            glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE,&face);
            for(int i=0;i<currentRenderer->clientState.textures->size;i++){
                GLTexture* t=currentRenderer->clientState.textures->entries[i].value;
                if(t->id==(GLuint)name && gd_snorm_level(t,face?face:t->type,level)){
                    *params=pname==GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE?GL_SIGNED_NORMALIZED:8;break;
                }
            }
        }
    }
    if(pname==GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME && *params) {
        GLint type=0;glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);
        if(type==GL_TEXTURE)for(int i=0;i<currentRenderer->clientState.textures->size;i++) {
            GLTexture* t=currentRenderer->clientState.textures->entries[i].value;
            if(t->id==(GLuint)*params){*params=t->name;break;}
        }
    }
}
API(void,glBindRenderbuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;currentRenderer->clientState.renderbuffer=id;glBindRenderbuffer(target,id);
}
API(void,glRenderbufferStorage,(GLenum target,GLenum format,GLsizei w,GLsizei h)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();if(format==GL_DEPTH_COMPONENT)format=GL_DEPTH_COMPONENT24;
    glRenderbufferStorage(target,format,w,h);
}
API(void,glDrawBuffer,(GLenum buffer)){
    if(!gd_api_state_change())return;GLuint bound=currentRenderer->clientState.framebuffer[1];
    if(bound==gd_default_framebuffer(GL_DRAW_FRAMEBUFFER)){
        if((buffer==GL_FRONT||buffer==GL_FRONT_LEFT||buffer==GL_FRONT_AND_BACK)&&
           !gd_glx_require_unflipped("draw-front"))return;
        bound=gd_default_framebuffer(GL_DRAW_FRAMEBUFFER);
        if(buffer==GL_FRONT||buffer==GL_FRONT_LEFT||buffer==GL_BACK||buffer==GL_BACK_LEFT||buffer==GL_FRONT_AND_BACK){currentRenderer->drawFront=buffer==GL_FRONT||buffer==GL_FRONT_LEFT||buffer==GL_FRONT_AND_BACK;buffer=bound?GL_COLOR_ATTACHMENT0:GL_BACK;}
    }glDrawBuffers(1,&buffer);
}
API(void,glDrawBuffers,(GLsizei count,const GLenum* buffers)){
    if(!gd_api_state_change())return;
    if(count<0){gd_api_error(GL_INVALID_VALUE);return;}
    if(count>0 && currentRenderer->clientState.framebuffer[1]==gd_default_framebuffer(GL_DRAW_FRAMEBUFFER)) {
        GLint maximum=0;glGetIntegerv(GL_MAX_DRAW_BUFFERS,&maximum);
        if(count>maximum){gd_api_error(GL_INVALID_VALUE);return;}
        /* Wine supplies BACK followed by NONE for all remaining draw slots.
           The virtual default framebuffer is a GLES FBO, which rejects BACK. */
        for(GLsizei i=1;i<count;i++)if(buffers[i]!=GL_NONE){gd_api_error(GL_INVALID_OPERATION);return;}
        api_glDrawBuffer(buffers[0]);return;
    }
    if(count==1){api_glDrawBuffer(buffers[0]);return;}
    glDrawBuffers(count,buffers);
}
API(void,glReadBuffer,(GLenum buffer)){
    if(!gd_api_state_change())return;
    gd_invalidate_resolve_metadata();GLuint bound=currentRenderer->clientState.framebuffer[2];
    if(bound==gd_default_framebuffer(GL_READ_FRAMEBUFFER)&&(buffer==GL_FRONT||buffer==GL_BACK||buffer==GL_FRONT_LEFT||buffer==GL_BACK_LEFT))buffer=bound?GL_COLOR_ATTACHMENT0:GL_BACK;
    glReadBuffer(buffer);
}

API(GLboolean,glIsBuffer,(GLuint id)){
    if(!gd_api_state_change())return 0;GLBuffer* b=SparseArray_get(currentRenderer->clientState.buffers,id);
    return b&&b->deletePending?0:glIsBuffer(id);
}
API(void,glBindBufferBase,(GLenum target,GLuint index,GLuint id)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    glBindBufferBase(target,index,id);GLBuffer_bind(target,id);
}
API(void,glBindBufferRange,(GLenum target,GLuint index,GLuint id,GLintptr offset,GLsizeiptr size)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    glBindBufferRange(target,index,id,offset,size);GLBuffer_bind(target,id);
}

API(void,glBlitFramebuffer,(GLint srcX0,GLint srcY0,GLint srcX1,GLint srcY1,
    GLint dstX0,GLint dstY0,GLint dstX1,GLint dstY1,GLbitfield mask,GLenum filter)){
    if(!gd_api_state_change())return;
    if(!GLRenderer_shouldDraw(currentRenderer))return;
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    int srcHeight=gd_context_direct_height(GL_READ_FRAMEBUFFER),dstHeight=gd_context_direct_height(GL_DRAW_FRAMEBUFFER);
    bool handled=gd_context_resolve_direct_msaa(srcX0,srcY0,srcX1,srcY1,dstX0,dstY0,dstX1,dstY1,mask,filter);
    if(!handled)
        glBlitFramebuffer(srcX0,gd_clip_y(srcHeight,srcY0,0),srcX1,gd_clip_y(srcHeight,srcY1,0),
                          dstX0,gd_clip_y(dstHeight,dstY0,0),dstX1,gd_clip_y(dstHeight,dstY1,0),mask,filter);
    GLuint target=gd_default_framebuffer(GL_DRAW_FRAMEBUFFER);
    if(target&&(mask&GL_COLOR_BUFFER_BIT)&&currentRenderer->clientState.framebuffer[1]==target)
        currentRenderer->defaultBlitPending=true;
    gd_profile_end(&currentRenderer->profile,GD_FRAMEBUFFER_BLIT,profile,0);
}

/* Named blits share the ordinary blit path (including default-target clipping)
 * but must leave both application framebuffer bindings untouched. */
API(void,glBlitNamedFramebuffer,(GLuint readFramebuffer,GLuint drawFramebuffer,
    GLint sx0,GLint sy0,GLint sx1,GLint sy1,GLint dx0,GLint dy0,GLint dx1,GLint dy1,
    GLbitfield mask,GLenum filter)) {
    if(!gd_api_state_change())return;
    if((readFramebuffer&&!glIsFramebuffer(readFramebuffer)) ||
       (drawFramebuffer&&!glIsFramebuffer(drawFramebuffer))) {
        gd_api_error(GL_INVALID_OPERATION);return;
    }
    GLuint saved[3];memcpy(saved,currentRenderer->clientState.framebuffer,sizeof(saved));
    api_glBindFramebuffer(GL_READ_FRAMEBUFFER,readFramebuffer);
    api_glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFramebuffer);
    api_glBlitFramebuffer(sx0,sy0,sx1,sy1,dx0,dy0,dx1,dy1,mask,filter);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,saved[2]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,saved[1]);
    memcpy(currentRenderer->clientState.framebuffer,saved,sizeof(saved));
    gd_context_update_clip();
}

/* Volume/array compressed storage keeps compressed blocks for desktop reads.
 * Native BCn drivers receive the original upload; the software route decodes
 * one layer at a time, without retaining an RGBA mirror. */
static bool bc_volume_target(GLenum target) {
    if(target==GL_TEXTURE_3D||target==GL_TEXTURE_2D_ARRAY||target==GL_TEXTURE_CUBE_MAP_ARRAY)return true;
    gd_api_error(GL_INVALID_ENUM);return false;
}
void gd_texture_storage_3d(GLenum target,GLsizei levels,GLenum format,GLsizei w,GLsizei h,GLsizei d) {
    if(!bc_volume_target(target))return;
    GLint limit,layers;
    glGetIntegerv(target==GL_TEXTURE_3D?GL_MAX_3D_TEXTURE_SIZE:GL_MAX_TEXTURE_SIZE,&limit);
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS,&layers);
    unsigned maxLevels=0;for(unsigned n=MAX(w,MAX(h,target==GL_TEXTURE_3D?d:1));n;n>>=1)maxLevels++;
    if(w<=0||h<=0||d<=0||w>limit||h>limit||d>(target==GL_TEXTURE_3D?limit:layers)||levels<=0||(unsigned)levels>maxLevels||
       (target==GL_TEXTURE_CUBE_MAP_ARRAY && (d%6||w!=h))){gd_api_error(GL_INVALID_VALUE);return;}
    GLTexture* texture=GLTexture_getBound(target);if(!texture){gd_api_error(GL_INVALID_OPERATION);return;}
    if(texture_storage_immutable(target,texture,NULL)){gd_api_error(GL_INVALID_OPERATION);return;}
    bool bc=format>=0x83f0&&format<=0x83f3,decoded=bc&&!native_s3tc(format);
    glTexStorage3D(target,levels,decoded?GL_RGBA8:gd_snorm_storage(format),w,h,d);
    profile_array_image("TexStorage3D",target,0,decoded?GL_RGBA8:gd_snorm_storage(format),w,h,d);
    if(!upload_ok())return;
    texture->width=w;texture->height=h;texture->originFormat=format;texture->immutable=2;
    if(gd_snorm_storage(format)!=format)for(int i=0;i<levels;i++)gd_snorm_define(texture,target,i,true);
    if(bc)for(GLint i=0;i<levels;i++) {
        GDBCLevel* entry=gd_bc_define(texture,target,i,format,MAX(1,w>>i),MAX(1,h>>i),true);
        if(entry){entry->depth=target==GL_TEXTURE_3D?MAX(1,d>>i):d;entry->decoded=decoded;}
    }
}
static bool bc_volume_size(GLenum format,GLsizei w,GLsizei h,GLsizei d,GLsizei size,const void* data) {
    if(w<=0||h<=0||d<=0||w>16384||h>16384||size<0 || (uint64_t)getCompressedImageSize(format,w,h,0)*(uint64_t)d!=(uint64_t)size){gd_api_error(GL_INVALID_VALUE);return false;}
    GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    if(pbo&&((uintptr_t)data>(uint64_t)pbo->size||(uint64_t)size>(uint64_t)pbo->size-(uintptr_t)data)){gd_api_error(GL_INVALID_OPERATION);return false;}
    return true;
}
static bool upload_decoded_volume(GLenum target,GLint level,GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,GLenum format,const void* data) {
    GLsizei slice=getCompressedImageSize(format,w,h,0);
    for(GLsizei i=0;i<d;i++) {
        const void* blocks=(const void*)((uintptr_t)data+(size_t)i*slice);
        void* rgba=decode_blocks(format,w,h,slice,blocks);
        if(!rgba)return false;
        GLint saved[7];unpack_dense(saved,false);
        glTexSubImage3D(target,level,x,y,z+i,w,h,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
        unpack_dense(saved,true);free(rgba);
    }
    return true;
}
void gd_compressed_image_3d(GLenum target,GLint level,GLenum format,GLsizei w,GLsizei h,GLsizei d,GLint border,GLsizei size,const void* data) {
    if(format<0x83f0||format>0x83f3){glCompressedTexImage3D(target,level,format,w,h,d,border,size,data);return;}
    if(!bc_volume_target(target)||!bc_volume_size(format,w,h,d,size,data))return;
    if(level<0||level>30||border){gd_api_error(GL_INVALID_VALUE);return;}
    GLTexture* texture=GLTexture_getBound(target);if(!texture){gd_api_error(GL_INVALID_OPERATION);return;}
    if(texture_storage_immutable(target,texture,NULL)){gd_api_error(GL_INVALID_OPERATION);return;}
    bool decoded=!native_s3tc(format),hasData=data||GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);
    for(GDBCLevel* p=texture->bcLevels;p;p=p->next)
        if(p->target==target&&p->format==format&&p->decoded)decoded=true;
    if(decoded) {
        GLint saved[7];unpack_dense(saved,false);
        glTexImage3D(target,level,GL_RGBA8,w,h,d,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        unpack_dense(saved,true);
        if(hasData&&!upload_decoded_volume(target,level,0,0,0,w,h,d,format,data))return;
    } else glCompressedTexImage3D(target,level,format,w,h,d,0,size,data);
    if(!upload_ok())return;
    GDBCLevel* entry=gd_bc_define(texture,target,level,format,w,h,true);
    if(!entry){gd_api_error(GL_OUT_OF_MEMORY);return;}
    entry->depth=d;entry->decoded=decoded;
    if(hasData&&!gd_bc_update_layers(entry,0,0,0,w,h,d,data,GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER)!=NULL))gd_api_error(GL_OUT_OF_MEMORY);
    if(!level){texture->originFormat=format;texture->width=w;texture->height=h;}
}
/* A driver can advertise S3TC and still reject a valid array upload.
 * Preserve the existing block shadow and convert every defined mip together
 * (mixed native/decoded mip formats would make the texture incomplete). */
static bool bc_recover_mutable_array(GLTexture* texture,GLenum target) {
    if(!texture||target!=GL_TEXTURE_2D_ARRAY)return false;
    if(texture_storage_immutable(target,texture,NULL))return false;
    for(GDBCLevel* p=texture->bcLevels;p;p=p->next)
        if(p->target!=target||p->format!=(GLenum)texture->originFormat)return false;
    GLint saved[7];unpack_dense(saved,false);
    bool ok=true;
    for(GDBCLevel* p=texture->bcLevels;p&&ok;p=p->next){
        if(p->decoded)continue;
        bool hasBlocks=p->blocks||p->buffer;
        void* data=hasBlocks?gd_bc_read(p):NULL;
        if(hasBlocks&&!data){ok=false;break;}
        glTexImage3D(target,p->level,GL_RGBA8,p->width,p->height,p->depth,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        if(glGetError()!=GL_NO_ERROR)ok=false;
        size_t slice=getCompressedImageSize(p->format,p->width,p->height,0);
        for(int i=0;ok&&data&&i<p->depth;i++){
            void* rgba=decompressTexImage2D(p->format,p->width,p->height,(char*)data+(size_t)i*slice,
                                             p->height>=128?gd_decode_pool():NULL);
            if(!rgba){ok=false;break;}
            glTexSubImage3D(target,p->level,0,0,i,p->width,p->height,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            free(rgba);ok=glGetError()==GL_NO_ERROR;
        }
        free(data);
        if(ok)p->decoded=true;
    }
    unpack_dense(saved,true);
    if(ok&&currentRenderer->profile.enabled)
        println("GladioCompatibility texture=%u decoded_compressed_array=1",texture->name);
    return ok;
}
/* Some GLES implementations reject packed compressed subrectangles in an
 * array despite accepting the identical BC blocks in a 2D image. Upload
 * the exact compressed bytes into a private 2D image and copy the blocks
 * on GPU. Preserve native array storage, including immutable arrays, and
 * never decode/recompress the data. No scratch object on the normal path. */
static bool bc_copy_array_upload(GLTexture* texture,GDBCLevel* entry,
        GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,const void* data) {
    GLRenderer* r=currentRenderer;
    if(!r->host.copyImage||!texture||entry->target!=GL_TEXTURE_2D_ARRAY)return false;
#ifdef GLADIO_HOST_X11_TEST
    if(getenv("GLADIO_TEST_REJECT_BC_ARRAY"))return false;
#endif
    GLint old2D=0,base=0,max=0,min=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&old2D);
    glGetTexParameteriv(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,&base);
    glGetTexParameteriv(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,&max);
    glGetTexParameteriv(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,&min);
    if(!r->bcUploadScratch)glGenTextures(1,&r->bcUploadScratch);
    if(!r->bcUploadScratch)return false;
    /* CopyImageSubData requires complete images; temporarily expose only
       the selected destination level, even during partial mip allocation. */
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,entry->level);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,entry->level);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D,r->bcUploadScratch);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,0);
    GLsizei slice=getCompressedImageSize(entry->format,w,h,0);
    GLenum error=glGetError();
    for(GLsizei i=0;!error&&i<d;i++){
        const void* blocks=(const void*)((uintptr_t)data+(size_t)i*slice);
        glCompressedTexImage2D(GL_TEXTURE_2D,0,entry->format,w,h,0,slice,blocks);
        error=glGetError();
        if(!error){
            r->host.copyImage(r->bcUploadScratch,GL_TEXTURE_2D,0,0,0,0,
                              texture->id,GL_TEXTURE_2D_ARRAY,entry->level,x,y,z+i,w,h,1);
            error=glGetError();
        }
    }
    glBindTexture(GL_TEXTURE_2D,old2D);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL,base);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,max);
    glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,min);
    GLenum restored=glGetError();
    if(error||restored)return false;
    if(!entry->copyUpload&&r->profile.enabled)
        println("GladioCompatibility texture=%u level=%d native_bc_copy=1",texture->name,entry->level);
    entry->copyUpload=true;
    return true;
}

void gd_compressed_subimage_3d(GLenum target,GLint level,GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,GLenum format,GLsizei size,const void* data) {
    if(format<0x83f0||format>0x83f3){glCompressedTexSubImage3D(target,level,x,y,z,w,h,d,format,size,data);return;}
    if(!bc_volume_target(target)||!bc_volume_size(format,w,h,d,size,data))return;
    GDBCLevel* entry=gd_bc_level(GLTexture_getBound(target),target,level);
    if(!entry||entry->format!=format){gd_api_error(GL_INVALID_OPERATION);return;}
    if(x<0||y<0||z<0||x>entry->width||y>entry->height||z>entry->depth||w>entry->width-x||h>entry->height-y||d>entry->depth-z||x%4||y%4||(w%4&&x+w!=entry->width)||(h%4&&y+h!=entry->height)){gd_api_error(GL_INVALID_VALUE);return;}
    if(!data&&!GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER)){gd_api_error(GL_INVALID_OPERATION);return;}
    bool pbo=GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER)!=NULL;
    GLenum prior=glGetError();if(prior)gd_api_error(prior);
    if(entry->decoded) {
        if(!upload_decoded_volume(target,level,x,y,z,w,h,d,format,data)||!upload_ok())return;
    } else {
        bool partial=x||y||z||w!=entry->width||h!=entry->height||d!=entry->depth;
        GLTexture* texture=GLTexture_getBound(target);
        bool copied=entry->copyUpload&&partial&&bc_copy_array_upload(texture,entry,x,y,z,w,h,d,data);
        GLenum failure=GL_NO_ERROR;
        if(!copied){
#ifdef GLADIO_HOST_X11_TEST
            if(target==GL_TEXTURE_2D_ARRAY&&(getenv("GLADIO_TEST_REJECT_BC_ARRAY")||
               (partial&&getenv("GLADIO_TEST_REJECT_BC_ARRAY_PARTIAL"))))failure=GL_INVALID_VALUE;
            else
#endif
            {
                glCompressedTexSubImage3D(target,level,x,y,z,w,h,d,format,size,data);
                failure=glGetError();
            }
        }
        if(failure){
            if(currentRenderer->profile.enabled)
                println("GladioBCUploadFailed target=0x%x level=%d offset=%d,%d,%d size=%dx%dx%d format=0x%x bytes=%d error=0x%x",
                    target,level,x,y,z,w,h,d,format,size,failure);
            if(failure!=GL_INVALID_VALUE&&failure!=GL_INVALID_OPERATION){gd_api_error(failure);return;}
            if(!copied&&bc_copy_array_upload(texture,entry,x,y,z,w,h,d,data)){
                if(!gd_bc_update_layers(entry,x,y,z,w,h,d,data,pbo))gd_api_error(GL_OUT_OF_MEMORY);
                return;
            }
#ifdef GLADIO_HOST_X11_TEST
            /* This test must demonstrate a native-copy recovery, not pass
               accidentally through the older decoded fallback. */
            if(getenv("GLADIO_TEST_REJECT_BC_ARRAY_PARTIAL"))abort();
#endif
            /* Only after the native copy fails, preserve existing compressed
               contents before re-creating mutable levels. */
            if(target!=GL_TEXTURE_2D_ARRAY||texture_storage_immutable(target,texture,NULL)){gd_api_error(failure);return;}
            if(!gd_bc_update_layers(entry,x,y,z,w,h,d,data,pbo)){gd_api_error(GL_OUT_OF_MEMORY);return;}
            if(!bc_recover_mutable_array(texture,target))gd_api_error(failure);
            return;
        }
    }
    if(!gd_bc_update_layers(entry,x,y,z,w,h,d,data,pbo))gd_api_error(GL_OUT_OF_MEMORY);
}
