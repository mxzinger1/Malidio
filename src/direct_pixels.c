#include "direct_api.h"
#include <limits.h>

/* The GLES read itself retains its native format, clipping and validation.
   Clamp only successful floating-point color reads, respecting PACK state
   and PBO offsets without modifying row padding. */
static void read_clamped(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format,
                         GLenum type, unsigned components, void* pixels) {
    GLint align, row, rows, cols, pbo;
    glGetIntegerv(GL_PACK_ALIGNMENT,&align); glGetIntegerv(GL_PACK_ROW_LENGTH,&row);
    glGetIntegerv(GL_PACK_SKIP_ROWS,&rows); glGetIntegerv(GL_PACK_SKIP_PIXELS,&cols);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);
    unsigned elem=type==GL_FLOAT?4:2;
    uint64_t stride=((uint64_t)(row?row:w)*components*elem+align-1)&~(uint64_t)(align-1);
    uint64_t start=(uint64_t)rows*stride+(uint64_t)cols*components*elem;
    uint64_t end=start+(uint64_t)(h-1)*stride+(uint64_t)w*components*elem;
    if(stride>INT_MAX||start>INT_MAX||end>INT_MAX){gd_api_error(GL_OUT_OF_MEMORY);return;}
    GLBuffer* buffer=GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
    if(pbo&&(!buffer||(uintptr_t)pixels>(uint64_t)buffer->size||end>(uint64_t)buffer->size-(uintptr_t)pixels)){
        gd_api_error(GL_INVALID_OPERATION);return;
    }
    if(!pbo&&!pixels){gd_api_error(GL_INVALID_OPERATION);return;}
    GLenum old=glGetError();
    if(old)gd_api_error(old);
    glReadPixels(x,y,w,h,format,type,pixels);
    GLenum error=glGetError();
    if(error){gd_api_error(error);return;}
    unsigned char* data=pixels;
    if(pbo){
        data=glMapBufferRange(GL_PIXEL_PACK_BUFFER,(GLintptr)pixels,end,GL_MAP_READ_BIT|GL_MAP_WRITE_BIT);
        if(!data){gd_api_error(GL_INVALID_OPERATION);return;}
    }
    for(int j=0;j<h;j++){
        unsigned char* p=data+start+(uint64_t)j*stride;
        for(uint64_t i=0;i<(uint64_t)w*components;i++,p+=elem){
            if(type==GL_FLOAT){
                float v;memcpy(&v,p,4);
                if(v<0.f)v=0.f;else if(v>1.f)v=1.f;
                memcpy(p,&v,4);
            }else{
                uint16_t v;memcpy(&v,p,2);
                if((v&0x7fffu)<=0x7c00u){
                    if(v&0x8000u)v=0;else if(v>0x3c00u)v=0x3c00u;
                }
                memcpy(p,&v,2);
            }
        }
    }
    if(pbo&&!glUnmapBuffer(GL_PIXEL_PACK_BUFFER))gd_api_error(GL_INVALID_OPERATION);
}
/* Convert the desktop byte formats GLES does not guarantee for glReadPixels.
   Stage with dense RGBA, then apply desktop pixel pack layout/PBO offsets. */
static void desktop_read_pixels(GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLenum type,void* pixels){
    if(!gd_api_state_change())return;
    if(w<0||h<0){gd_api_error(GL_INVALID_VALUE);return;}if(!w||!h)return;
    if(gd_context_direct_height(GL_READ_FRAMEBUFFER)&&!gd_glx_require_unflipped("read-pixels"))return;
    /* On little-endian Android, reversed 8888 has the same byte layout as
       UNSIGNED_BYTE. GLES does not accept the desktop packed readback enum. */
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    if ((format == GL_BGRA || format == GL_RGBA) && type == GL_UNSIGNED_INT_8_8_8_8_REV)
        type = GL_UNSIGNED_BYTE;
#endif
    int components=0;
    switch(format){case GL_BGRA:components=4;break;case GL_RGB:case GL_BGR:components=3;break;
        case GL_RED:case GL_GREEN:case GL_BLUE:case GL_ALPHA:case GL_LUMINANCE:components=1;break;
        case GL_LUMINANCE_ALPHA:components=2;break;default:break;}
    unsigned floatComponents=format==GL_RGBA?4:components;
    if(floatComponents&&(type==GL_FLOAT||type==GL_HALF_FLOAT)&&currentRenderer->state.clampReadColor==GL_TRUE){
        read_clamped(x,y,w,h,format,type,floatComponents,pixels);return;
    }
    if(!components||type!=GL_UNSIGNED_BYTE){glReadPixels(x,y,w,h,format,type,pixels);return;}
    GLint align,row,rows,cols,pbo;
    glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);
    glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);glGetIntegerv(GL_PACK_SKIP_PIXELS,&cols);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);
    uint64_t stride=((uint64_t)(row?row:w)*components+align-1)&~(uint64_t)(align-1);
    uint64_t start=(uint64_t)rows*stride+(uint64_t)cols*components;
    uint64_t end=start+(uint64_t)(h-1)*stride+(uint64_t)w*components;
    uint64_t dense=(uint64_t)w*h*4;
    if(dense>INT_MAX||end>INT_MAX){gd_api_error(GL_OUT_OF_MEMORY);return;}
    GLBuffer* buffer=GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
    if(pbo&&(!buffer||(uintptr_t)pixels>(uint64_t)buffer->size||end>(uint64_t)buffer->size-(uintptr_t)pixels)){gd_api_error(GL_INVALID_OPERATION);return;}
    if(!pbo&&!pixels){gd_api_error(GL_INVALID_OPERATION);return;}
    unsigned char* rgba=malloc(dense);
    if(!rgba){gd_api_error(GL_OUT_OF_MEMORY);return;}
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glReadPixels(x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,rgba);GLenum error=glGetError();
    glPixelStorei(GL_PACK_ALIGNMENT,align);glPixelStorei(GL_PACK_ROW_LENGTH,row);
    glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_SKIP_PIXELS,cols);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);
    if(error){gd_api_error(error);goto out;}
    unsigned char* mapped=pixels;
    if(pbo){
        mapped=glMapBufferRange(GL_PIXEL_PACK_BUFFER,(GLintptr)pixels,end,GL_MAP_WRITE_BIT);
        if(!mapped){gd_api_error(GL_INVALID_OPERATION);goto out;}
    }
    for(int j=0;j<h;j++){
        unsigned char* dstRow=mapped+start+(uint64_t)j*stride;
        for(int i=0;i<w;i++){
            unsigned char* src=rgba+((size_t)j*w+i)*4;
            unsigned char* dst=dstRow+(size_t)i*components;
            switch(format){
            case GL_BGRA:case GL_BGR:dst[0]=src[2];dst[1]=src[1];dst[2]=src[0];if(components==4)dst[3]=src[3];break;
            case GL_RGB:memcpy(dst,src,3);break;
            case GL_RED:case GL_LUMINANCE:dst[0]=src[0];break;
            case GL_GREEN:dst[0]=src[1];break;case GL_BLUE:dst[0]=src[2];break;case GL_ALPHA:dst[0]=src[3];break;
            case GL_LUMINANCE_ALPHA:dst[0]=src[0];dst[1]=src[3];break;}
        }
    }
    if(pbo&&!glUnmapBuffer(GL_PIXEL_PACK_BUFFER))gd_api_error(GL_INVALID_OPERATION);
out:free(rgba);
}

API(void,glReadPixels,(GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLenum type,void* pixels)) { GD_STARTUP_WATCH();
    if(!currentRenderer)return;
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    desktop_read_pixels(x,y,w,h,format,type,pixels);
    gd_profile_end(&currentRenderer->profile,GD_READBACK,profile,0);
}
