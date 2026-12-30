#ifndef GD_DIRECT_API_H
#define GD_DIRECT_API_H
#include "gl_context.h"
#include "call_watch.h"
#define GD_STARTUP_WATCH() GD_CALL_WATCH(__func__, currentRenderer && currentRenderer->profile.enabled && !currentRenderer->startupPresented)
#include "direct.h"
#include "target.h"
#define API(ret,name,args) GD_PUBLIC ret api_##name args __asm__(#name); GD_PUBLIC ret api_##name args
GLenum gd_check_framebuffer_status(GLenum target);
enum { GD_DSA_BUFFER=1, GD_DSA_READ=2, GD_DSA_DRAW=4, GD_DSA_TEXTURE=8 };
void gd_dsa_materialize(unsigned keep);
int gd_dsa_enter(unsigned keep);
void gd_dsa_leave(unsigned dirty);
int gd_api_ready(void);
int gd_api_state_change(void);
void gd_api_error_at(GLenum error, const char* operation);
#define gd_api_error(error) gd_api_error_at(error, __func__)
void gd_texture_storage_3d(GLenum,GLsizei,GLenum,GLsizei,GLsizei,GLsizei);
void gd_compressed_image_3d(GLenum,GLint,GLenum,GLsizei,GLsizei,GLsizei,GLint,GLsizei,const void*);
void gd_compressed_subimage_3d(GLenum,GLint,GLint,GLint,GLint,GLsizei,GLsizei,GLsizei,GLenum,GLsizei,const void*);
void gd_cached_clear_depth(double);
void gd_cached_depth_range(double,double);
#endif
