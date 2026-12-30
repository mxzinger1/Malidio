extern void gd_dsa_materialize(unsigned keep);
#include "display_lists.h"
#include "gl_context.h"
#include "call_watch.h"
#include "direct.h"
#include "target.h"
#include "attrib_stack.h"
#include "thread_pool.h"
#include <unistd.h>
#include <dlfcn.h>
#include <stdarg.h>
#include <sys/socket.h>
#include <limits.h>
#include <stdatomic.h>
#ifdef __ANDROID__
#include <android/hardware_buffer.h>
#endif

typedef struct GDShare { GDListStore* lists; unsigned refs;ArrayList retiredTextures,retiredBuffers; } GDShare;
struct GDTarget {
    int width, height, refs, kind;
    bool deleted, direct;
    EGLSurface surface;
    EGLImageKHR image;
#ifdef __ANDROID__
    AHardwareBuffer* buffer;
#endif
    struct GDTarget* depthOwner;
    struct GDTarget* next;
};
typedef struct GDDepth { GLuint id; unsigned refs; } GDDepth;
typedef struct GDView {
    GDTarget* target;
    GLuint fbo, texture, depth;
    GDDepth* sharedDepth;
    struct GDView* next;
} GDView;
typedef struct GDResolveMetadata {
    uint64_t epoch;
    GLuint fbo;
    GLint samples,width,height,format;
    bool colorValid;
} GDResolveMetadata;
/* Renderbuffers/textures can be shared between contexts. Invalidate the
 * small per-context cache whenever frontend storage/attachments change. */
static atomic_uint_fast64_t resolveEpoch=1;
void gd_invalidate_resolve_metadata(void) {
    atomic_fetch_add_explicit(&resolveEpoch,1,memory_order_relaxed);
}
struct GDContext {
    EGLContext egl;
    EGLSurface surface;
    GLRenderer renderer;
    GDShare* share;
    ThreadPool* decodePool;
    GDTarget *draw, *read;
    GDView* views;
    GLuint default_draw, default_read;
    GLuint resolveFbo, resolveColor;
    GLint resolveWidth, resolveHeight, resolveFormat;
    unsigned resolveMessages;
    GDResolveMetadata resolveMetadata[8];
    bool initialized, owned, deleted;
    pthread_t owner;
    struct GDContext* next;
};
#define EGL_API_LIST(X) \
 X(Terminate, PFNEGLTERMINATEPROC) X(GetDisplay, PFNEGLGETDISPLAYPROC) X(Initialize, PFNEGLINITIALIZEPROC) \
 X(ChooseConfig, PFNEGLCHOOSECONFIGPROC) X(BindAPI, PFNEGLBINDAPIPROC) \
 X(CreateContext, PFNEGLCREATECONTEXTPROC) X(DestroyContext, PFNEGLDESTROYCONTEXTPROC) \
 X(CreatePbufferSurface, PFNEGLCREATEPBUFFERSURFACEPROC) \
 X(DestroySurface, PFNEGLDESTROYSURFACEPROC) X(MakeCurrent, PFNEGLMAKECURRENTPROC) \
 X(GetError, PFNEGLGETERRORPROC) X(GetProcAddress, PFNEGLGETPROCADDRESSPROC)
#define DECLARE(name, type) static type host_##name;
EGL_API_LIST(DECLARE)
static void* egl_library;
static void* gles_library;
static EGLDisplay display;
/* Guarded by runtime_mutex; all backend contexts use the same GLES config. */
static bool rgbaBgraUploadVerified;
static EGLConfig config;
#ifndef EGL_SYNC_NATIVE_FENCE_ANDROID
#define EGL_SYNC_NATIVE_FENCE_ANDROID 0x3144
#endif
#ifndef EGL_NO_NATIVE_FENCE_FD_ANDROID
#define EGL_NO_NATIVE_FENCE_FD_ANDROID -1
#endif
typedef EGLint (EGLAPIENTRYP GD_PFNEGLDUPNATIVEFENCEFDANDROIDPROC)(EGLDisplay dpy, EGLSyncKHR sync);
static PFNEGLCREATESYNCKHRPROC create_sync;
static PFNEGLCLIENTWAITSYNCKHRPROC wait_sync;
static PFNEGLDESTROYSYNCKHRPROC destroy_sync;
static GD_PFNEGLDUPNATIVEFENCEFDANDROIDPROC dup_native_fence_fd;
static bool fence_sync;
static bool native_fence_sync;
static GDContext* contexts;
static GDTarget* targets;
static pthread_mutex_t runtime_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t current_key;
static pthread_once_t key_once = PTHREAD_ONCE_INIT;
static _Thread_local char error_text[256];
static void error(const char* fmt, ...) {
    va_list args; va_start(args, fmt);
    vsnprintf(error_text, sizeof(error_text), fmt, args); va_end(args);
}
const char* gd_runtime_error(void) { return error_text; }
static GDContext* lookup(GDContext* ctx) {
    for (GDContext* p = contexts; p; p = p->next) if (p == ctx) return p;
    return NULL;
}
static GDProc resolve_gles(const char* name, void* unused) {
    (void)unused;
    GDProc p = gles_library ? (GDProc)dlsym(gles_library, name) : NULL;
    return p ? p : (GDProc)host_GetProcAddress(name);
}
const char* gd_host_renderer(void) {
    return gd_context_current() ? (const char*)glGetString(GL_RENDERER) : NULL;
}
#ifdef __ANDROID__
static const char* const egl_local_names[] = {"libEGL_panfrost.so", "libEGL.so", "libEGL.so.1", NULL};
static const char* const gles_local_names[] = {"libGLESv2_panfrost.so", "libGLESv2.so", "libGLESv2.so.2", NULL};
static char egl_local_path[PATH_MAX];
static char gles_local_path[PATH_MAX];
/* Prefer a driver shipped beside libGL.so.1 (Panfrost), then the system EGL/GLES. */
static const char* local_library(const char* const* names, char* out, size_t out_size) {
    Dl_info info;
    if (!dladdr((void*)&initialize, &info) || !info.dli_fname) return NULL;
    const char* slash = strrchr(info.dli_fname, '/');
    if (!slash) return NULL;
    size_t dir = (size_t)(slash - info.dli_fname);
    for (int i = 0; names[i]; i++) {
        size_t n = strlen(names[i]);
        if (dir + 1 + n + 1 > out_size) continue;
        memcpy(out, info.dli_fname, dir);
        out[dir] = '/';
        memcpy(out + dir + 1, names[i], n + 1);
        FILE* f = fopen(out, "r");
        if (f) { fclose(f); setenv("PAN_EXPERIMENTAL_KBASE_GL", "1", 0); return out; }
    }
    return NULL;
}
static int initialize(void);
#endif
static int initialize(void) {
    if (display) return 1;
#ifdef __ANDROID__
    const char* egl_default = "/system/lib64/libEGL.so";
    const char* gles_default = "/system/lib64/libGLESv2.so";
#else
    const char* egl_default = "libEGL.so.1";
    const char* gles_default = "libGLESv2.so.2";
#endif
    const char* path = getenv("GLADIO_EGL_LIBRARY");
#ifdef __ANDROID__
    if (!egl_library && (!path || !path[0])) path = local_library(egl_local_names, egl_local_path, sizeof(egl_local_path));
#endif
    if (!egl_library) egl_library = dlopen(path ? path : egl_default, RTLD_NOW | RTLD_LOCAL);
    if (!egl_library) { error("Cannot load EGL: %s", dlerror()); return 0; }
#define LOAD(name, type) host_##name = (type)dlsym(egl_library, "egl" #name); \
    if (!host_##name) { error("Missing egl%s", #name); goto fail; }
    EGL_API_LIST(LOAD)
    EGLDisplay candidate = host_GetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major, minor;
    if (!candidate || !host_Initialize(candidate, &major, &minor)) {
        error("EGL initialization failed: 0x%x", host_GetError()); goto fail;
    }
    const EGLint attrs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE};
    EGLint count;
    if (!host_ChooseConfig(candidate, attrs, &config, 1, &count) || count != 1) {
        error("No RGBA8/depth24/stencil8 GLES pbuffer config"); goto fail;
    }
    path = getenv("GLADIO_GLES_LIBRARY");
#ifdef __ANDROID__
    if (!gles_library && (!path || !path[0])) path = local_library(gles_local_names, gles_local_path, sizeof(gles_local_path));
#endif
    if (!gles_library) gles_library = dlopen(path ? path : gles_default, RTLD_NOW | RTLD_LOCAL);
    /* eglGetProcAddress is sufficient on GLVND hosts without libGLESv2. */
    const char* missing;
    if (!gd_load_gles(resolve_gles, NULL, &missing)) {
        error("Missing GLES entry point: %s", missing ? missing : "unknown");
        if (gles_library) dlclose(gles_library);
        gles_library = NULL; goto fail;
    }
    PFNEGLQUERYSTRINGPROC query=(PFNEGLQUERYSTRINGPROC)dlsym(egl_library,"eglQueryString");
    const char* extensions=query?query(candidate,EGL_EXTENSIONS):NULL;
    create_sync=(PFNEGLCREATESYNCKHRPROC)host_GetProcAddress("eglCreateSyncKHR");
    wait_sync=(PFNEGLCLIENTWAITSYNCKHRPROC)host_GetProcAddress("eglClientWaitSyncKHR");
    destroy_sync=(PFNEGLDESTROYSYNCKHRPROC)host_GetProcAddress("eglDestroySyncKHR");
    dup_native_fence_fd=(GD_PFNEGLDUPNATIVEFENCEFDANDROIDPROC)host_GetProcAddress("eglDupNativeFenceFDANDROID");
    const char* synchronous=getenv("GLADIO_SYNC_PRESENT");
    const bool allow_async=!synchronous||strcmp(synchronous,"1")!=0;
    static const char fence_extension[]="EGL_KHR_fence_sync";
    const char* extension=extensions?strstr(extensions,fence_extension):NULL;
    fence_sync=extension&&(extension==extensions||extension[-1]==' ')&&
        (extension[sizeof(fence_extension)-1]==' '||extension[sizeof(fence_extension)-1]=='\0')&&create_sync&&wait_sync&&destroy_sync&&allow_async;
    static const char native_fence_ext[]="EGL_ANDROID_native_fence_sync";
    const char* nf_ext=extensions?strstr(extensions,native_fence_ext):NULL;
    native_fence_sync=nf_ext&&(nf_ext==extensions||nf_ext[-1]==' ')&&
        (nf_ext[sizeof(native_fence_ext)-1]==' '||nf_ext[sizeof(native_fence_ext)-1]=='\0')&&
        create_sync&&destroy_sync&&dup_native_fence_fd&&allow_async;
    display = candidate;
    return 1;
fail:
    dlclose(egl_library); egl_library = NULL;
    return 0;
}
static PFNEGLCREATEIMAGEKHRPROC create_image;
static PFNEGLDESTROYIMAGEKHRPROC destroy_image;
static void thread_exit(void* value);
static void make_key(void) { pthread_key_create(&current_key, thread_exit); }
static bool target_valid(GDTarget* t) {
    for (GDTarget* p = targets; p; p = p->next) if (p == t) return !p->deleted;
    return false;
}
static void target_unref(GDTarget* t) {
    if (!t || --t->refs) return;
    GDTarget** p = &targets;
    while (*p != t) p = &(*p)->next;
    *p = t->next;
    if (t->surface) host_DestroySurface(display,t->surface);
    if (t->image) destroy_image(display,t->image);
#ifdef __ANDROID__
    if (t->buffer) AHardwareBuffer_release(t->buffer);
#endif
    target_unref(t->depthOwner);
    free(t);
}
GDTarget* gd_target_create(int width, int height, int native) {
    if (width <= 0 || height <= 0 || width > 32767 || height > 32767) return NULL;
    pthread_mutex_lock(&runtime_mutex);
    GDTarget* t = NULL;
    if (!initialize()) goto out;
    t = calloc(1,sizeof(*t));
    if (!t) goto out;
    t->width=width; t->height=height; t->kind=native; t->refs=1;
#ifdef __ANDROID__
    if (native) {
        PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC client_buffer =
            (PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC)host_GetProcAddress("eglGetNativeClientBufferANDROID");
        create_image = (PFNEGLCREATEIMAGEKHRPROC)host_GetProcAddress("eglCreateImageKHR");
        destroy_image = (PFNEGLDESTROYIMAGEKHRPROC)host_GetProcAddress("eglDestroyImageKHR");
        if (!client_buffer || !create_image || !destroy_image) goto fail;
        AHardwareBuffer_Desc desc = {.width=width,.height=height,.layers=1,
            /* Keep GL alpha even when X11 presents an opaque depth-24 visual. */
            .format=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,
            .usage=AHARDWAREBUFFER_USAGE_GPU_COLOR_OUTPUT|AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE};
        int alloc_rc = -1;
        if (native > 0) {
            const char* dx_env = getenv("GLADIO_DISPLAYX");
            const char* ahb_mode = getenv("GLADIO_AHB_MODE");
            const bool dx_mode = (dx_env && strcmp(dx_env, "1") == 0) || (ahb_mode && ahb_mode[0] != '\0');
            const uint64_t legacy_usage = desc.usage | AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN | AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN;
            if (!dx_mode) {
                desc.usage = legacy_usage;
                alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
            } else {
                const uint64_t base_usage = desc.usage | AHARDWAREBUFFER_USAGE_COMPOSER_OVERLAY;
                const uint64_t ubwc_usage = base_usage | (1ULL << 28);
                const uint64_t plain_usage = base_usage | AHARDWAREBUFFER_USAGE_CPU_READ_RARELY;
                uint64_t primary = plain_usage;
                uint64_t fallback = legacy_usage;
                if (ahb_mode && ahb_mode[0] != '\0') {
                    if (strcmp(ahb_mode, "legacy") == 0) { primary = legacy_usage; fallback = legacy_usage; }
                    else if (strcmp(ahb_mode, "plain") == 0) { primary = plain_usage; fallback = legacy_usage; }
                    else if (strcmp(ahb_mode, "gpu") == 0) { primary = base_usage; fallback = plain_usage; }
                    else if (strcmp(ahb_mode, "ubwc") == 0) { primary = ubwc_usage; fallback = base_usage; }
                } else {
                    const char* rend = gd_host_renderer();
                    const bool is_adreno = rend && (strstr(rend, "Adreno") || strstr(rend, "Turnip") || strstr(rend, "Freedreno"));
                    if (is_adreno) {
                        primary = ubwc_usage;
                        fallback = base_usage;
                    } else {
                        primary = plain_usage;
                        fallback = legacy_usage;
                    }
                }
                desc.usage = primary;
                alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
                if (alloc_rc != 0 && fallback != desc.usage) {
                    desc.usage = fallback;
                    alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
                }
                if (alloc_rc != 0 && desc.usage != plain_usage) {
                    desc.usage = plain_usage;
                    alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
                }
                if (alloc_rc != 0 && desc.usage != legacy_usage) {
                    desc.usage = legacy_usage;
                    alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
                }
            }
        } else {
            alloc_rc = AHardwareBuffer_allocate(&desc, &t->buffer);
        }
        if (alloc_rc) goto fail;
        EGLint attrs[] = {EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
        t->image=create_image(display,EGL_NO_CONTEXT,EGL_NATIVE_BUFFER_ANDROID,client_buffer(t->buffer),attrs);
        if (!t->image) goto fail;
    } else
#else
#ifndef GLADIO_HOST_X11_TEST
    if (native) goto fail;
#endif
#endif
    {
        EGLint size[] = {EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        t->surface=host_CreatePbufferSurface(display,config,size);
        if (!t->surface) goto fail;
    }
    t->next=targets; targets=t; goto out;
fail:
    error("Cannot allocate %dx%d %s target: EGL 0x%x",width,height,native?"AHB":"pbuffer",host_GetError());
    if (t->image) destroy_image(display,t->image);
#ifdef __ANDROID__
    if (t->buffer) AHardwareBuffer_release(t->buffer);
#endif
    free(t); t=NULL;
out:
    pthread_mutex_unlock(&runtime_mutex); return t;
}
bool gd_target_enable_direct(GDTarget* t, GDTarget* depthOwner) {
    pthread_mutex_lock(&runtime_mutex);
    bool enabled = target_valid(t) && t->kind > 0 && !t->direct &&
        target_valid(depthOwner) && depthOwner->kind < 0 &&
        depthOwner->width == t->width && depthOwner->height == t->height;
    if (enabled) {
        t->direct = true; t->depthOwner = depthOwner; ++depthOwner->refs;
    }
    pthread_mutex_unlock(&runtime_mutex);
    return enabled;
}
void gd_target_destroy(GDTarget* t) {
    pthread_mutex_lock(&runtime_mutex);
    if (target_valid(t)) { t->deleted=true; target_unref(t); }
    pthread_mutex_unlock(&runtime_mutex);
}
int gd_target_send(GDTarget* t, int fd) {
    int result=-1;
    pthread_mutex_lock(&runtime_mutex);
    if (!target_valid(t) || t->kind<=0) goto out;
#ifdef __ANDROID__
    result=AHardwareBuffer_sendHandleToUnixSocket(t->buffer,fd);
#elif defined(GLADIO_HOST_X11_TEST)
    /* Protocol-only host test: matches Ludashi's existing host AHB stub. */
    struct {uint32_t width,height,layers,format;uint64_t usage;uint32_t stride,rfu0;uint64_t rfu1;} desc={
        .width=t->width,.height=t->height,.layers=1,.format=t->kind==24?2:1,.stride=t->width};
    result=send(fd,&desc,sizeof(desc),MSG_NOSIGNAL)==sizeof(desc)?0:-1;
#endif
out:
    pthread_mutex_unlock(&runtime_mutex); return result;
}
#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
/* Exercise the same EGLImage/FBO and presentation code on Mesa. Only the
   Unix-socket AHB transport is simulated by the existing server host fixture. */
static int host_image(GDContext* c,GDTarget* t){
    create_image=(PFNEGLCREATEIMAGEKHRPROC)host_GetProcAddress("eglCreateImageKHR");
    destroy_image=(PFNEGLDESTROYIMAGEKHRPROC)host_GetProcAddress("eglDestroyImageKHR");
    if(!create_image||!destroy_image)return 0;
    GLint previous,pbo;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&pbo);
    GLuint texture;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,t->width,t->height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
    t->image=create_image(display,c->egl,EGL_GL_TEXTURE_2D_KHR,(EGLClientBuffer)(uintptr_t)texture,attrs);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
    glBindTexture(GL_TEXTURE_2D,previous);
    glDeleteTextures(1,&texture);
    return t->image!=NULL;
}
#endif
/* Color export slots rotate; GLX depth/stencil storage does not. Keep one
   direct-orientation attachment per drawable/context and reference it from
   all of that drawable's color FBOs. The unflipped escape target stays separate. */
static void release_view_depth(GDView* v) {
    if (v->sharedDepth) {
        if (--v->sharedDepth->refs == 0) {
            glDeleteRenderbuffers(1, &v->sharedDepth->id);
            free(v->sharedDepth);
        }
    } else glDeleteRenderbuffers(1, &v->depth);
}
static GDView* view(GDContext* c, GDTarget* t) {
#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
    if(t&&t->kind&&!t->image&&!host_image(c,t))return NULL;
#endif
    if (!t || !t->image) return NULL;
    for (GDView* v=c->views;v;v=v->next) if (v->target==t) return v;
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC image_texture=
        (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)host_GetProcAddress("glEGLImageTargetTexture2DOES");
    if (!image_texture) return NULL;
    GDView* v=calloc(1,sizeof(*v)); if(!v) return NULL;
    GLint tex,rb,draw,read;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex); glGetIntegerv(GL_RENDERBUFFER_BINDING,&rb);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw); glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGenTextures(1,&v->texture); glBindTexture(GL_TEXTURE_2D,v->texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    image_texture(GL_TEXTURE_2D,t->image);
    glGenFramebuffers(1,&v->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,v->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,v->texture,0);
    if(t->kind<0||t->direct){
        if(t->direct && t->depthOwner) {
            for(GDView* other=c->views;other;other=other->next) {
                if(other->target->direct && other->target->depthOwner==t->depthOwner && other->sharedDepth) {
                    v->sharedDepth=other->sharedDepth;
                    ++v->sharedDepth->refs;
                    v->depth=v->sharedDepth->id;
                    break;
                }
            }
        }
        if(!v->depth) {
            glGenRenderbuffers(1,&v->depth);
            glBindRenderbuffer(GL_RENDERBUFFER,v->depth);
            glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,t->width,t->height);
            if(t->direct && t->depthOwner) {
                v->sharedDepth=calloc(1,sizeof(*v->sharedDepth));
                if(!v->sharedDepth) {
                    glDeleteFramebuffers(1,&v->fbo);glDeleteTextures(1,&v->texture);
                    glDeleteRenderbuffers(1,&v->depth);
                    glBindTexture(GL_TEXTURE_2D,tex);glBindRenderbuffer(GL_RENDERBUFFER,rb);
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
                    free(v);return NULL;
                }
                v->sharedDepth->id=v->depth;v->sharedDepth->refs=1;
            }
        }
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,v->depth);
    }
    bool complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    glBindTexture(GL_TEXTURE_2D,tex); glBindRenderbuffer(GL_RENDERBUFFER,rb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw); glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    if (!complete) {
        glDeleteFramebuffers(1,&v->fbo); glDeleteTextures(1,&v->texture);release_view_depth(v);
        free(v); return NULL;
    }
    v->target=t; ++t->refs;v->next=c->views;c->views=v;return v;
}
static void sweep_views(GDContext* c, bool all) {
    GDView** slot=&c->views;
    while (*slot) {
        GDView* v=*slot;
        if (all || (v->target->deleted && v->target!=c->draw && v->target!=c->read)) {
            *slot=v->next;glDeleteFramebuffers(1,&v->fbo);glDeleteTextures(1,&v->texture);
            release_view_depth(v);target_unref(v->target);free(v);
        } else slot=&v->next;
    }
}
static EGLSurface surface(GDContext* c,GDTarget* t) { return t && t->surface?t->surface:c->surface; }
GDContext* gd_context_create(int width,int height,GDContext* shared) {
    const char* profile = getenv("GLADIO_PROFILE");
    GD_CALL_WATCH("context-create", profile && !strcmp(profile,"1"));
    error_text[0]=0;
    if(width<=0||height<=0||width>32767||height>32767)return NULL;
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    GDContext* c=NULL;
    if(shared&&(!lookup(shared)||shared->deleted))goto out;
    if(!initialize()||!host_BindAPI(EGL_OPENGL_ES_API))goto out;
    c=calloc(1,sizeof(*c));if(!c)goto out;
    EGLint attrs[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,2,EGL_NONE};
    EGLint size[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
    c->egl=host_CreateContext(display,config,shared?shared->egl:EGL_NO_CONTEXT,attrs);
    if(!c->egl)goto fail;
    c->surface=host_CreatePbufferSurface(display,config,size);
    c->share=shared?shared->share:calloc(1,sizeof(GDShare));
    if(!c->surface||!c->share)goto fail;
    if(!shared) c->share->lists=gd_lists_create();
    if(!c->share->lists)goto fail;
    c->renderer.listStore=c->share->lists;
    ++c->share->refs; c->renderer.displaySize[0]=width;c->renderer.displaySize[1]=height;
    static int id;c->renderer.contextId=++id;c->renderer.apiMajor=3;c->renderer.apiMinor=3;c->renderer.apiProfile=2;
    GLClientState_init(&c->renderer.clientState,shared?&shared->renderer.clientState:NULL);
    GLVertexArrayObject_setBound(&c->renderer.clientState,0);
    c->next=contexts;contexts=c;goto out;
fail:
    error("Cannot create GLES 3.2 context/surface: EGL 0x%x",host_GetError());
    if(c->surface)host_DestroySurface(display,c->surface);
    if(c->egl)host_DestroyContext(display,c->egl);
    if(!shared) { if(c->share)gd_lists_destroy(c->share->lists); free(c->share); }free(c);c=NULL;
out:
    pthread_mutex_unlock(&runtime_mutex);return c;
}
static void collect_shared_locked(GDContext* c);
static void dispose(GDContext* c) {
    /* The caller has made c native-current. Match both frontend context
       selectors before any renderer/object destruction; they must never
       refer to the unrelated context temporarily suspended by EGL. */
    pthread_setspecific(current_key,c);
    currentRenderer=&c->renderer;
    gd_lists_discard(c->renderer.compilingList);
    ThreadPool_destroy(c->decodePool);
    if(c->renderer.bcUploadScratch)glDeleteTextures(1,&c->renderer.bcUploadScratch);
    if(c->initialized){ShaderConverter_useProgram(0);GLRenderer_destroy(&c->renderer);}
    if(c->resolveFbo)glDeleteFramebuffers(1,&c->resolveFbo);
    if(c->resolveColor)glDeleteRenderbuffers(1,&c->resolveColor);
    sweep_views(c,true);target_unref(c->draw);target_unref(c->read);
    c->renderer.clientState.usingSharedState=--c->share->refs!=0;
    GLClientState_destroy(&c->renderer.clientState);
    if(!c->share->refs){for(int i=0;i<c->share->retiredTextures.size;i++){GLTexture* t=c->share->retiredTextures.elements[i];glDeleteTextures(1,&t->id);gd_bc_clear(t);free(t);}ArrayList_free(&c->share->retiredTextures,false);ArrayList_free(&c->share->retiredBuffers,false);}
    GDContext** slot=&contexts;while(*slot!=c)slot=&(*slot)->next;*slot=c->next;
    if(c->share->refs)collect_shared_locked(c);else { gd_lists_destroy(c->share->lists); free(c->share); }
    host_MakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    host_DestroySurface(display,c->surface);host_DestroyContext(display,c->egl);
    pthread_setspecific(current_key,NULL);currentRenderer=NULL;free(c);
}
unsigned gd_context_id(GDContext* c){pthread_mutex_lock(&runtime_mutex);unsigned id=lookup(c)?c->renderer.contextId:0;pthread_mutex_unlock(&runtime_mutex);return id;}
GDContext* gd_context_current(void) { pthread_once(&key_once,make_key);return pthread_getspecific(current_key); }
unsigned gd_default_framebuffer(unsigned target) {
    GDContext* c=gd_context_current();return !c?0:target==GL_READ_FRAMEBUFFER?c->default_read:c->default_draw;
}
int gd_clip_y(int height, int y, int extent) {
    if(!height)return y;
    int64_t flipped=(int64_t)height-y-extent;
    return flipped<INT_MIN?INT_MIN:flipped>INT_MAX?INT_MAX:(int)flipped;
}
bool gd_context_can_direct(void) {
    const char* opt=getenv("GLADIO_DIRECT_PRESENT");
    return currentRenderer&&currentRenderer->host.clipControl&&(!opt||strcmp(opt,"0")!=0);
}
bool gd_context_has_direct(void) {
    GDContext* c=gd_context_current();
    return c&&((c->draw&&c->draw->direct)||(c->read&&c->read->direct));
}
int gd_context_direct_height(unsigned target) {
    GDContext* c=gd_context_current();
    if(!c)return 0;
    bool read=target==GL_READ_FRAMEBUFFER;
    GDTarget* t=read?c->read:c->draw;
    GLuint bound=c->renderer.clientState.framebuffer[read?2:1];
    return t&&t->direct&&bound==(read?c->default_read:c->default_draw)?t->height:0;
}
static void update_clip(GDContext* c) {
    GLRenderer* r=&c->renderer;
    int height=c->draw&&c->draw->direct&&r->clientState.framebuffer[1]==c->default_draw?c->draw->height:0;
    if(height==r->clipHeight)return;
    GLint vp[4],scissor[4];
    glGetIntegerv(GL_VIEWPORT,vp);glGetIntegerv(GL_SCISSOR_BOX,scissor);
    vp[1]=gd_clip_y(r->clipHeight,vp[1],vp[3]);
    scissor[1]=gd_clip_y(r->clipHeight,scissor[1],scissor[3]);
    r->host.clipControl(height?0x8CA2:0x8CA1,0x935E); /* UPPER/LOWER_LEFT, NEGATIVE_ONE_TO_ONE */
    r->clipHeight=height;
    glViewport(vp[0],gd_clip_y(height,vp[1],vp[3]),vp[2],vp[3]);
    glScissor(scissor[0],gd_clip_y(height,scissor[1],scissor[3]),scissor[2],scissor[3]);
    r->vpKnown = r->scissorKnown = false;
}
void gd_context_update_clip(void) {
    GDContext* c=gd_context_current();if(c)update_clip(c);
}
/* Verify BGRA subimages in RGBA storage. This keeps framebuffer storage in
   the display channel order and avoids CPU channel conversion on capable hosts. */
static bool probe_rgba_bgra_upload(GLRenderer* renderer) {
    if(!renderer->hostBGRA)return false;
    GLenum prior=glGetError();if(prior&&!renderer->apiError)renderer->apiError=prior;
    GLint texture,read,unpack,pack;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&unpack);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack);
    GLuint image=0,fbo=0,pbo=0;
    bool ok=false;
    GLenum error=GL_NO_ERROR;
    glGenTextures(1,&image);glGenFramebuffers(1,&fbo);glGenBuffers(1,&pbo);
    if(!image||!fbo||!pbo)goto cleanup;
    glBindTexture(GL_TEXTURE_2D,image);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    const unsigned char bgra[]={3,7,251,255};unsigned char rgba[4]={0};
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_BGRA,GL_UNSIGNED_BYTE,bgra);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image,0);
    ok=glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    if(ok)glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    ok=ok&&rgba[0]==251&&rgba[1]==7&&rgba[2]==3&&rgba[3]==255;
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
    const unsigned char second[]={199,13,17,101};
    glBufferData(GL_PIXEL_UNPACK_BUFFER,sizeof(second),second,GL_STATIC_DRAW);
    glTexSubImage2D(GL_TEXTURE_2D,0,0,0,1,1,GL_BGRA,GL_UNSIGNED_BYTE,NULL);
    if(ok)glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    ok=ok&&rgba[0]==17&&rgba[1]==13&&rgba[2]==199&&rgba[3]==101;
cleanup:
    error=glGetError();
    while(glGetError()!=GL_NO_ERROR) {}
    glBindFramebuffer(GL_READ_FRAMEBUFFER,read);glDeleteFramebuffers(1,&fbo);
    glBindTexture(GL_TEXTURE_2D,texture);glDeleteTextures(1,&image);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,unpack);glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
    glDeleteBuffers(1,&pbo);
    return ok&&error==GL_NO_ERROR;
}
/* Synchronous delivery keeps the context-owned counter valid through teardown.
   Never call GL here: the application's pending error must remain observable. */
static void GL_APIENTRY driver_error(GLenum source, GLenum type, GLuint id, GLenum severity,
                                    GLsizei length, const GLchar* message, const void* user) {
    GLRenderer* renderer = (GLRenderer*)user;
    if (type != GL_DEBUG_TYPE_ERROR || renderer->driverErrorMessages >= 16)
        return;
    unsigned size = message ? (unsigned)MIN(MAX(length, 0), 768) : 0;
    uint32_t hash = fnv1aHash32(message ? message : "", size);
    for (unsigned i=0; i<renderer->driverErrorMessages; i++)
        if (renderer->driverErrorHashes[i] == hash) return;
    renderer->driverErrorHashes[renderer->driverErrorMessages] = hash;
    renderer->driverErrorMessages++;
    println("GladioDriverError source=0x%04x type=0x%04x id=%u severity=0x%04x message=%.*s",
            source, type, id, severity, (int)MIN(MAX(length, 0), 768), message ? message : "");
}
/* One-time, profile-only capability experiment. A format-compatible texture
 * view is not proof of renderability: require real FBO completeness and a
 * negative signed value surviving a write/read. Never enable a new backend
 * from extension strings or completeness alone. */
static void probe_snorm_view(PFNGLTEXTUREVIEWOESPROC view) {
    if(!currentRenderer->profile.enabled)return;
    if(!view){println("GladioSnormViewProbe available=0");return;}
    GLint oldTexture,oldRead,oldDraw,oldPack,oldUnpack,oldAlignment;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldTexture);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&oldRead);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&oldDraw);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&oldPack);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&oldUnpack);
    glGetIntegerv(GL_PACK_ALIGNMENT,&oldAlignment);
    GLenum prior=glGetError();if(prior&&!currentRenderer->apiError)currentRenderer->apiError=prior;
    GLuint images[2]={0},fb=0;GLenum status=0,error=0;
    GLbyte pixel[4]={0};
    glGenTextures(2,images);glGenFramebuffers(1,&fb);
    glBindTexture(GL_TEXTURE_2D,images[0]);glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,1,1);
    view(images[1],GL_TEXTURE_2D,images[0],GL_RGBA8_SNORM,0,1,0,1);
    error=glGetError();
    if(!error){
        glBindFramebuffer(GL_FRAMEBUFFER,fb);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[1],0);
        status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if(status==GL_FRAMEBUFFER_COMPLETE){
            const GLfloat negative[4]={-1,-0.5f,1,0};
            glClearBufferfv(GL_COLOR,0,negative);
            glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);
            glReadPixels(0,0,1,1,GL_RGBA,GL_BYTE,pixel);
            error=glGetError();
        }
    }
    for(unsigned i=0;i<16&&glGetError()!=GL_NO_ERROR;i++){}
    glBindFramebuffer(GL_READ_FRAMEBUFFER,oldRead);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,oldDraw);
    glBindTexture(GL_TEXTURE_2D,oldTexture);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,oldPack);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,oldUnpack);
    glPixelStorei(GL_PACK_ALIGNMENT,oldAlignment);
    glDeleteFramebuffers(1,&fb);glDeleteTextures(2,images);
    bool signedWrite=!error&&status==GL_FRAMEBUFFER_COMPLETE&&pixel[0]<=-127&&pixel[1]<-60&&pixel[1]>-68&&pixel[2]==127;
    println("GladioSnormViewProbe available=1 status=0x%x error=0x%x signed_write=%d values=%d,%d,%d,%d active_backend=rgba16f",
            status,error,signedWrite,pixel[0],pixel[1],pixel[2],pixel[3]);
}
static void detect_host_capabilities(GLRenderer* renderer) {
    GLint count = 0;
    bool disjointTimerQuery = false;
    bool debugOutput = false;
    PFNGLTEXTUREVIEWOESPROC textureView = NULL;
    GDHostExtensions* host = &renderer->host;
    host->copyImage=(PFNGLCOPYIMAGESUBDATAPROC)resolve_gles("glCopyImageSubData",NULL);
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count; i++) {
        const char* name = (const char*)glGetStringi(GL_EXTENSIONS, i);
        if (!name)
            continue;
        if (strcmp(name,"GL_OES_texture_view")==0)
            textureView=(PFNGLTEXTUREVIEWOESPROC)resolve_gles("glTextureViewOES",NULL);
        else if (strcmp(name, "GL_EXT_texture_format_BGRA8888") == 0)
            renderer->hostBGRA = true;
        else if (strcmp(name, "GL_EXT_texture_filter_anisotropic") == 0)
            renderer->hostAnisotropy = true;
        else if (strcmp(name, "GL_EXT_render_snorm") == 0)
            renderer->hostRenderSnorm = true;
        else if (strcmp(name, "GL_EXT_color_buffer_float") == 0)
            renderer->hostColorFloat = true;
        else if (strcmp(name, "GL_EXT_color_buffer_half_float") == 0)
            renderer->hostColorHalfFloat = true;
        else if (strcmp(name, "GL_EXT_clip_control") == 0)
            host->clipControl = (void (*)(GLenum,GLenum))resolve_gles("glClipControlEXT", NULL);
        else if (strcmp(name, "GL_EXT_provoking_vertex") == 0)
            host->provokingVertex = (void (*)(GLenum))resolve_gles("glProvokingVertexEXT", NULL);
        else if (strcmp(name, "GL_ANGLE_provoking_vertex") == 0)
            host->provokingVertex = (void (*)(GLenum))resolve_gles("glProvokingVertexANGLE", NULL);
        else if (strcmp(name, "GL_EXT_buffer_storage") == 0)
            host->bufferStorage = (PFNGLBUFFERSTORAGEEXTPROC)resolve_gles("glBufferStorageEXT", NULL);
        else if (strcmp(name, "GL_EXT_depth_clamp") == 0)
            host->depthClamp = true;
        else if (strcmp(name, "GL_EXT_texture_border_clamp") == 0 ||
                 strcmp(name, "GL_OES_texture_border_clamp") == 0)
            host->textureBorderClamp = true;
        else if (strcmp(name, "GL_EXT_disjoint_timer_query") == 0)
            disjointTimerQuery = true;
        else if (strcmp(name, "GL_KHR_debug") == 0)
            debugOutput = true;
    }
#ifdef GLADIO_HOST_X11_TEST
    /* Fault injection is compiled only into the host test build. */
    if (getenv("GLADIO_TEST_NO_RENDER_SNORM")) renderer->hostRenderSnorm = false;
#endif
    if(!renderer->hostRenderSnorm)probe_snorm_view(textureView);
    if (disjointTimerQuery) {
#define LOAD_TIMER(member, type, name) host->member = (type)resolve_gles(name, NULL)
        LOAD_TIMER(beginQuery, PFNGLBEGINQUERYEXTPROC, "glBeginQueryEXT");
        LOAD_TIMER(endQuery, PFNGLENDQUERYEXTPROC, "glEndQueryEXT");
        LOAD_TIMER(getQuery, PFNGLGETQUERYIVEXTPROC, "glGetQueryivEXT");
        LOAD_TIMER(getQueryObject, PFNGLGETQUERYOBJECTIVEXTPROC, "glGetQueryObjectivEXT");
        LOAD_TIMER(getQueryObjectUnsigned, PFNGLGETQUERYOBJECTUIVEXTPROC, "glGetQueryObjectuivEXT");
        LOAD_TIMER(getQueryObject64, PFNGLGETQUERYOBJECTI64VEXTPROC, "glGetQueryObjecti64vEXT");
        LOAD_TIMER(getQueryObjectUnsigned64, PFNGLGETQUERYOBJECTUI64VEXTPROC, "glGetQueryObjectui64vEXT");
        LOAD_TIMER(getTimestamp, PFNGLGETINTEGER64VPROC, "glGetInteger64vEXT");
        LOAD_TIMER(queryCounter, PFNGLQUERYCOUNTEREXTPROC, "glQueryCounterEXT");
#undef LOAD_TIMER
        if (!host->getTimestamp)
            host->getTimestamp = glGetInteger64v;
        host->timerQuery = host->beginQuery && host->endQuery && host->getQuery &&
                           host->getQueryObject && host->getQueryObjectUnsigned &&
                           host->getQueryObject64 && host->getQueryObjectUnsigned64 &&
                           host->getTimestamp && host->queryCounter;
    }
    if(renderer->hostBGRA && !rgbaBgraUploadVerified)
        rgbaBgraUploadVerified=probe_rgba_bgra_upload(renderer);
    renderer->nativeBGRAUpload=renderer->hostBGRA&&rgbaBgraUploadVerified;
    if(renderer->profile.enabled)println("GladioBGRA rgba_storage_native_upload=%d",renderer->nativeBGRAUpload);
    /* Profiling only: no new error polling or validation cost in normal play.
       Do not advertise a desktop debug extension merely for this private hook. */
    bool diagnosticsEnabled = false;
    if (renderer->profile.enabled && debugOutput) {
        PFNGLDEBUGMESSAGECALLBACKKHRPROC callback =
            (PFNGLDEBUGMESSAGECALLBACKKHRPROC)resolve_gles("glDebugMessageCallbackKHR", NULL);
        if (callback) {
            callback(driver_error, renderer);
            glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
            glEnable(GL_DEBUG_OUTPUT);
            diagnosticsEnabled = true;
        }
    }
    if (renderer->profile.enabled)
        println("GladioDriverDiagnostics enabled=%d limit=16", diagnosticsEnabled);
    const char* software = getenv("GLADIO_EMULATE_BCN");
    if (software && strcmp(software, "1") == 0)
        return;
    glGetIntegerv(GL_NUM_COMPRESSED_TEXTURE_FORMATS, &count);
    if (count <= 0 || count > 4096)
        return;
    GLint* formats = malloc((size_t)count * sizeof(*formats));
    if (!formats)
        return;
    glGetIntegerv(GL_COMPRESSED_TEXTURE_FORMATS, formats);
    for (int i = 0; i < count; i++) {
        if (formats[i] >= 0x83f0 && formats[i] <= 0x83f3)
            renderer->hostS3TC |= 1u << (formats[i] - 0x83f0);
    }
    free(formats);
}
struct ThreadPool* gd_decode_pool(void) {
    GDContext* c = gd_context_current();
    if (!c)
        return NULL;
    if (!c->decodePool) {
        long cpus = sysconf(_SC_NPROCESSORS_ONLN);
        if (cpus > 1)
            c->decodePool = ThreadPool_init(MIN(cpus, 4));
    }
    return c->decodePool;
}
int gd_context_bind(GDContext* c,GDTarget* draw,GDTarget* read) {
    const char* profile = getenv("GLADIO_PROFILE");
    GD_CALL_WATCH("context-bind", c && !c->renderer.startupPresented && profile && !strcmp(profile,"1"));
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    GDContext* old=pthread_getspecific(current_key);
    if(c&&(!lookup(c)||c->deleted||(c->owned&&!pthread_equal(c->owner,pthread_self()))))goto fail;
    if((draw&&!target_valid(draw))||(read&&!target_valid(read)))goto fail;
    if(!display){pthread_mutex_unlock(&runtime_mutex);return c==NULL;}
    if(old&&old->initialized)gd_dsa_materialize(0);
    if(old&&old!=c&&old->initialized){GLRenderer_drawImmediate(&old->renderer);glFlush();}
    if(c&&old==c&&draw==c->draw&&read==c->read){
        if(c->initialized && ((c->draw&&c->draw->direct)||(c->read&&c->read->direct))){
            GLClientState* s=&c->renderer.clientState;
            if(s->framebuffer[1]==c->default_draw) glBindFramebuffer(GL_DRAW_FRAMEBUFFER,c->default_draw);
            if(s->framebuffer[2]==c->default_read) glBindFramebuffer(GL_READ_FRAMEBUFFER,c->default_read);
            update_clip(c);
        }
        sweep_views(c,false);
        pthread_mutex_unlock(&runtime_mutex);
        return 1;
    }
    bool same_surfaces=c&&old==c&&surface(c,draw)==surface(c,c->draw)&&surface(c,read)==surface(c,c->read);
    if(!same_surfaces&&(!host_BindAPI(EGL_OPENGL_ES_API)||!host_MakeCurrent(display,c?surface(c,draw):EGL_NO_SURFACE,
            c?surface(c,read):EGL_NO_SURFACE,c?c->egl:EGL_NO_CONTEXT)))goto fail;
    pthread_setspecific(current_key,NULL);currentRenderer=NULL;
    if(old&&old!=c){old->owned=false;if(old->deleted){
        if(host_MakeCurrent(display,old->surface,old->surface,old->egl)){
            currentRenderer=&old->renderer;dispose(old);currentRenderer=NULL;
            if(c&&!host_MakeCurrent(display,surface(c,draw),surface(c,read),c->egl))goto fail;
        }
    }}
    if(c){
        currentRenderer=&c->renderer;
        GDView *dv=view(c,draw),*rv=draw==read?dv:view(c,read);
        if((draw&&draw->kind&&!dv)||(read&&read->kind&&!rv))goto failed_current;
        if(((draw&&draw->direct)||(read&&read->direct))&&
           (!c->initialized||!c->renderer.host.clipControl))goto failed_current;
        GLuint df=dv?dv->fbo:0,rf=rv?rv->fbo:0;
        if(!c->initialized){GLRenderer_initOnEGLContext(&c->renderer);detect_host_capabilities(&c->renderer);if(c->renderer.profile.enabled)println("GladioPersistent enabled=%d supported=%d",c->renderer.persistentStreams,c->renderer.host.bufferStorage!=NULL);c->initialized=true;for(int k=0;k<MAX_GENERIC_VERTEX_ATTRIBS;k++)c->renderer.genericValues[k][3]=1;
            if(draw){glViewport(0,0,draw->width,draw->height);glScissor(0,0,draw->width,draw->height);c->renderer.vpKnown=c->renderer.scissorKnown=false;}}
        /* Entering the direct color ring changes only color storage. Seed
           its persistent depth/stencil from the lower-left private target,
           converting orientation once rather than copying on every swap. */
        if(draw && draw->direct && c->draw==draw->depthOwner && !c->draw->direct) {
            GDView* source=view(c,c->draw);
            if(!source||!dv||!source->depth||!dv->depth)goto failed_current;
            GLint savedDraw,savedRead;
            glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&savedDraw);
            glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&savedRead);
            GLboolean scissor=GLRenderer_scissorEnabled(currentRenderer);
            if(scissor)glDisable(GL_SCISSOR_TEST);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,source->fbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,dv->fbo);
            glBlitFramebuffer(0,draw->height,draw->width,0,0,0,draw->width,draw->height,
                              GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT,GL_NEAREST);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,savedDraw);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,savedRead);
            if(scissor)glEnable(GL_SCISSOR_TEST);
        }
        bool preserveDraw=c->draw&&draw&&(c->draw->direct||draw->direct)&&
            c->renderer.clientState.framebuffer[1]==c->default_draw;
        bool preserveRead=c->read&&read&&(c->read->direct||read->direct)&&
            c->renderer.clientState.framebuffer[2]==c->default_read;
        GLint oldDraw=GL_COLOR_ATTACHMENT0,oldRead=GL_COLOR_ATTACHMENT0;
        if(preserveDraw)glGetIntegerv(GL_DRAW_BUFFER0,&oldDraw);
        if(preserveRead)glGetIntegerv(GL_READ_BUFFER,&oldRead);
        if(draw)++draw->refs;if(read)++read->refs;
        target_unref(c->draw);target_unref(c->read);c->draw=draw;c->read=read;
        GLClientState* s=&c->renderer.clientState;
        if(s->framebuffer[1]==c->default_draw){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,df);s->framebuffer[1]=df;s->framebuffer[0]=df;}
        if(s->framebuffer[2]==c->default_read){glBindFramebuffer(GL_READ_FRAMEBUFFER,rf);s->framebuffer[2]=rf;}
        c->default_draw=df;c->default_read=rf;c->renderer.displayBuffer=df;
        if(preserveDraw){GLenum value=oldDraw==GL_NONE?GL_NONE:df?GL_COLOR_ATTACHMENT0:GL_BACK;glDrawBuffers(1,&value);}
        if(preserveRead)glReadBuffer(oldRead==GL_NONE?GL_NONE:rf?GL_COLOR_ATTACHMENT0:GL_BACK);
        update_clip(c);
        if(draw){c->renderer.displaySize[0]=draw->width;c->renderer.displaySize[1]=draw->height;}
        sweep_views(c,false);collect_shared_locked(c);c->owned=true;c->owner=pthread_self();
    }
    pthread_setspecific(current_key,c);currentRenderer=c?&c->renderer:NULL;
    pthread_mutex_unlock(&runtime_mutex);return 1;
failed_current:
    if(old==c&&(same_surfaces||host_MakeCurrent(display,surface(c,c->draw),surface(c,c->read),c->egl))){
        pthread_setspecific(current_key,c);
        currentRenderer=&c->renderer;
        goto fail;
    }
    c->owned=false;host_MakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);currentRenderer=NULL;
fail:
    error("Cannot bind context/drawables: EGL 0x%x",display?host_GetError():0);
    pthread_mutex_unlock(&runtime_mutex);return 0;
}
int gd_context_make_current(GDContext* c){return gd_context_bind(c,NULL,NULL);}
int gd_context_release(void){return gd_context_bind(NULL,NULL,NULL);}
void gd_context_destroy(GDContext* c){
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    if(lookup(c)){
        c->deleted=true;
        if(!c->owned){
            GDContext* old=pthread_getspecific(current_key);
            /* Apply pending named state and flush queued draws in their
               owner before switching to a different native share group. */
            if(old&&old->initialized){
                gd_dsa_materialize(0);
                GLRenderer_drawImmediate(&old->renderer);
                glFlush();
            }
            if(host_BindAPI(EGL_OPENGL_ES_API)&&
               host_MakeCurrent(display,c->surface,c->surface,c->egl)){
                dispose(c);
                if(old&&host_MakeCurrent(display,surface(old,old->draw),surface(old,old->read),old->egl)){
                    pthread_setspecific(current_key,old);currentRenderer=&old->renderer;
                }else if(old)old->owned=false;
            }
        }
    }
    pthread_mutex_unlock(&runtime_mutex);
}
static void thread_exit(void* value){pthread_setspecific(current_key,value);gd_glx_release_thread();}
int gd_runtime_shutdown(void){
    pthread_mutex_lock(&runtime_mutex);
    if(contexts||targets){error("Contexts or targets still exist");pthread_mutex_unlock(&runtime_mutex);return 0;}
    int ok=!display||host_Terminate(display);
    if(ok){display=EGL_NO_DISPLAY;rgbaBgraUploadVerified=false;}
    pthread_mutex_unlock(&runtime_mutex);return ok;
}
static bool buffer_in_vao(GLVertexArrayObject* vao,GLBuffer* b){
    for(unsigned i=0;i<MAX_GENERIC_VERTEX_ATTRIBS;i++)if(vao->bindings[i].buffer==b->id)return true;
    for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(vao->buffer[i]==b)return true;
    for(unsigned i=0;i<VERTEX_ATTRIB_COUNT;i++)if(vao->attribs[i].boundArrayBuffer==b->id)return true;
    return false;
}
static bool buffer_referenced(GDShare* share,GLBuffer* b){
    for(GDContext* c=contexts;c;c=c->next)if(c->share==share){GLClientState* s=&c->renderer.clientState;
        if(buffer_in_vao(&s->defaultVAO,b))return true;
        for(int i=0;i<s->vertexArrays.size;i++)if(buffer_in_vao(s->vertexArrays.entries[i].value,b))return true;}
    return false;
}
static bool texture_referenced(GDShare* share,GLTexture* t){
    for(GDContext* c=contexts;c;c=c->next)if(c->share==share){
        for(unsigned i=0;i<MAX_TEXTURE_BINDINGS;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(c->renderer.clientState.texture[i][j]==t)return true;
        for(int k=0;k<c->renderer.attribStacks.size;k++){AttribStack* stack=c->renderer.attribStacks.elements[k];
            for(unsigned i=0;i<MAX_TEXTURE_BINDINGS;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(stack->boundTexture[i][j]==t)return true;}
    }return false;
}
static void collect_shared_locked(GDContext* c){
    if(!c->share->retiredBuffers.size&&!c->share->retiredTextures.size)return;
    GLX_CONTEXT_LOCK();
    SparseArray* buffers=c->renderer.clientState.buffers;
    for(int i=c->share->retiredBuffers.size-1;i>=0;i--){
        GLBuffer* b=c->share->retiredBuffers.elements[i];
        if(buffer_referenced(c->share,b))continue;
        glDeleteBuffers(1,&b->id);
        SparseArray_remove(buffers,b->id);
        ArrayList_removeAt(&c->share->retiredBuffers,i);
        free(b->mappedData);
        free(b);
    }
    for(int i=c->share->retiredTextures.size-1;i>=0;i--){GLTexture* t=c->share->retiredTextures.elements[i];
        if(!texture_referenced(c->share,t)){glDeleteTextures(1,&t->id);gd_bc_clear(t);free(t);ArrayList_removeAt(&c->share->retiredTextures,i);}}
    GLX_CONTEXT_UNLOCK();
}
void gd_collect_shared(void){pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(c)collect_shared_locked(c);pthread_mutex_unlock(&runtime_mutex);}
static void forget_buffer(GLVertexArrayObject* vao,GLBuffer* b){
    for(unsigned i=0;i<MAX_GENERIC_VERTEX_ATTRIBS;i++)if(vao->bindings[i].buffer==b->id)vao->bindings[i].buffer=0;
    for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(vao->buffer[i]==b)vao->buffer[i]=NULL;
    for(unsigned i=0;i<VERTEX_ATTRIB_COUNT;i++)if(vao->attribs[i].boundArrayBuffer==b->id){vao->attribs[i].boundArrayBuffer=0;vao->attribs[i].pointer=NULL;vao->attribs[i].state=0;}
}
void gd_delete_shared_buffer(unsigned id){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(!c)goto out;
    GLX_CONTEXT_LOCK();GLClientState* s=&c->renderer.clientState;GLBuffer* b=SparseArray_get(s->buffers,id);
    if(b){
        const GLenum targets[]={GL_ARRAY_BUFFER,GL_ELEMENT_ARRAY_BUFFER,GL_PIXEL_PACK_BUFFER,GL_PIXEL_UNPACK_BUFFER,GL_UNIFORM_BUFFER,GL_TEXTURE_BUFFER,GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,GL_TRANSFORM_FEEDBACK_BUFFER,GL_SHADER_STORAGE_BUFFER,GL_DRAW_INDIRECT_BUFFER,GL_DISPATCH_INDIRECT_BUFFER,GL_ATOMIC_COUNTER_BUFFER};
        for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(s->vao->buffer[i]==b)glBindBuffer(targets[i],0);
        forget_buffer(&s->defaultVAO,b);for(int i=0;i<s->vertexArrays.size;i++)forget_buffer(s->vertexArrays.entries[i].value,b);
        if(!b->deletePending){
            b->deletePending=true;
            ArrayList_add(&c->share->retiredBuffers,b);
        }
    }else glDeleteBuffers(1,&id);
    GLX_CONTEXT_UNLOCK();collect_shared_locked(c);
out:pthread_mutex_unlock(&runtime_mutex);
}
void gd_delete_shared_texture(unsigned id){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(!c)goto out;
    GLX_CONTEXT_LOCK();GLClientState* s=&c->renderer.clientState;GLTexture* t=SparseArray_get(s->textures,id);
    if(t){GLint active;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        for(unsigned i=0;i<MAX_TEXTURE_BINDINGS;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(s->texture[i][j]==t){s->texture[i][j]=NULL;glActiveTexture(GL_TEXTURE0+i);glBindTexture(getTexTargetAt(j),0);}
        glActiveTexture(active);SparseArray_remove(s->textures,id);ArrayList_add(&c->share->retiredTextures,t);}
    GLX_CONTEXT_UNLOCK();collect_shared_locked(c);
out:pthread_mutex_unlock(&runtime_mutex);
}

/* GLES requires identical native rectangle bounds when resolving MSAA.
 * Resolve in the existing unflipped private attachment, then perform the
 * orientation-changing single-sample blit to the export image. No new
 * image, fence, readback or copy on the normal single-sample path. */
static bool resolve_direct_depth_msaa(int sx0,int sy0,int sx1,int sy1,
        int dx0,int dy0,int dx1,int dy1,unsigned mask,unsigned filter) {
    GDContext* c=gd_context_current();
    if(!c||!c->draw||!c->draw->direct||!c->draw->depthOwner||
       !gd_context_direct_height(GL_DRAW_FRAMEBUFFER)||
       gd_context_direct_height(GL_READ_FRAMEBUFFER)||filter!=GL_NEAREST||
       !mask||(mask&~(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT)))
        return false;
    GDTarget* privateTarget=c->draw->depthOwner;
    /* Do not reinterpret invalid or unsupported desktop operations. */
    if(sx0<0||sy0<0||sx1<=sx0||sy1<=sy0||
       sx1>privateTarget->width||sy1>privateTarget->height||
       sx0!=dx0||sy0!=dy0||sx1!=dx1||sy1!=dy1)
        return false;
    GLint read=c->renderer.clientState.framebuffer[2];
    GLint draw=c->renderer.clientState.framebuffer[1];
    if(read==draw||!read)return false;
    /* GL_SAMPLES describes the DRAW framebuffer, not READ. */
    GLint samples=0;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,read);
    glGetIntegerv(GL_SAMPLES,&samples);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    if(samples<=0)return false;
    pthread_mutex_lock(&runtime_mutex);
    GDView* tmp=view(c,privateTarget);
    if(!tmp){pthread_mutex_unlock(&runtime_mutex);return false;}
    GLenum prior=glGetError();
    if(prior&&!c->renderer.apiError)c->renderer.apiError=prior;
    GLboolean scissor=GLRenderer_scissorEnabled(currentRenderer);
    if(scissor)glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,tmp->fbo);
    GLint tmpDraw=GL_COLOR_ATTACHMENT0;
    glGetIntegerv(GL_DRAW_BUFFER0,&tmpDraw);
    const GLenum color=GL_COLOR_ATTACHMENT0;
    glDrawBuffers(1,&color);
    glBlitFramebuffer(sx0,sy0,sx1,sy1,sx0,sy0,sx1,sy1,mask,GL_NEAREST);
    GLenum result=glGetError();
    const GLenum restore=(GLenum)tmpDraw;
    glDrawBuffers(1,&restore);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    if(scissor)glEnable(GL_SCISSOR_TEST);
    if(!result) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,tmp->fbo);
        GLint tmpRead=GL_COLOR_ATTACHMENT0;
        glGetIntegerv(GL_READ_BUFFER,&tmpRead);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glBlitFramebuffer(sx0,sy0,sx1,sy1,dx0,c->draw->height-dy0,
                          dx1,c->draw->height-dy1,mask,GL_NEAREST);
        result=glGetError();
        glReadBuffer(tmpRead);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    }
    if(result&&!c->renderer.apiError)c->renderer.apiError=result;
    pthread_mutex_unlock(&runtime_mutex);
    return true;
}

/* Read the actual source storage, not the application's requested format.
 * A multisample color resolve must preserve integer/float/sRGB formats. */
static bool resolve_color_info(GDContext* c, GLint* w, GLint* h, GLint* format) {
    GLint attachment=GL_NONE,kind=GL_NONE,name=0;
    glGetIntegerv(GL_READ_BUFFER,&attachment);
    if(attachment<GL_COLOR_ATTACHMENT0||attachment>GL_COLOR_ATTACHMENT31)return false;
    glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&kind);
    if(kind!=GL_RENDERBUFFER&&kind!=GL_TEXTURE)return false;
    glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
    if(kind==GL_RENDERBUFFER){
        GLint old=0;glGetIntegerv(GL_RENDERBUFFER_BINDING,&old);
        glBindRenderbuffer(GL_RENDERBUFFER,name);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,w);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,h);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_INTERNAL_FORMAT,format);
        glBindRenderbuffer(GL_RENDERBUFFER,old);
        return *w>0&&*h>0&&*format!=0;
    }
    SparseArray* textures=c->renderer.clientState.textures;
    for(int i=0;i<textures->size;i++){
        GLTexture* texture=textures->entries[i].value;
        if(texture->id!=(GLuint)name)continue;
        GLenum target=texture->type,binding=0;
        switch(target){
        case GL_TEXTURE_2D_MULTISAMPLE:binding=GL_TEXTURE_BINDING_2D_MULTISAMPLE;break;
        case GL_TEXTURE_2D_MULTISAMPLE_ARRAY:binding=GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY;break;
        case GL_TEXTURE_2D:binding=GL_TEXTURE_BINDING_2D;break;
        case GL_TEXTURE_2D_ARRAY:binding=GL_TEXTURE_BINDING_2D_ARRAY;break;
        default:return false;
        }
        GLint old=0,level=0;glGetIntegerv(binding,&old);
        glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
        glBindTexture(target,name);
        glGetTexLevelParameteriv(target,level,GL_TEXTURE_WIDTH,w);
        glGetTexLevelParameteriv(target,level,GL_TEXTURE_HEIGHT,h);
        glGetTexLevelParameteriv(target,level,GL_TEXTURE_INTERNAL_FORMAT,format);
        glBindTexture(target,old);
        return *w>0&&*h>0&&*format!=0;
    }
    return false;
}
bool gd_context_resolve_direct_msaa(int sx0,int sy0,int sx1,int sy1,
        int dx0,int dy0,int dx1,int dy1,unsigned mask,unsigned filter) {
    GDContext* c=gd_context_current();
    if(!c)return false;
    if(mask!=GL_COLOR_BUFFER_BIT)
        return resolve_direct_depth_msaa(sx0,sy0,sx1,sy1,dx0,dy0,dx1,dy1,mask,filter);
    int sh=gd_context_direct_height(GL_READ_FRAMEBUFFER),dh=gd_context_direct_height(GL_DRAW_FRAMEBUFFER);
    sy0=gd_clip_y(sh,sy0,0);sy1=gd_clip_y(sh,sy1,0);
    dy0=gd_clip_y(dh,dy0,0);dy1=gd_clip_y(dh,dy1,0);
    /* Identical native bounds are a legal native resolve. The ordinary
       single-sample path does not allocate or copy any intermediate. */
    if(sx0==dx0&&sy0==dy0&&sx1==dx1&&sy1==dy1)return false;
    if(filter!=GL_NEAREST&&filter!=GL_LINEAR)return false;
    if(sx0==sx1||sy0==sy1||dx0==dx1||dy0==dy1)return false;
    GLint read=c->renderer.clientState.framebuffer[2],draw=c->renderer.clientState.framebuffer[1];
    if(read==draw||!read)return false;
    if(c->read&&read==(GLint)c->default_read)return false; /* private single-sample FBO */
    uint64_t epoch=atomic_load_explicit(&resolveEpoch,memory_order_relaxed);
    GDResolveMetadata* meta=&c->resolveMetadata[(unsigned)read%8];
    if(meta->epoch!=epoch||meta->fbo!=(GLuint)read){
        *meta=(GDResolveMetadata){.epoch=epoch,.fbo=(GLuint)read};
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,read);
        glGetIntegerv(GL_SAMPLES,&meta->samples);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    }
    GLint samples=meta->samples;
    if(samples<=0)return false;
    /* Export and private default attachments are always single-sampled. */
    if(!c->draw||draw!=(GLint)c->default_draw){
        GLint drawSamples=0;glGetIntegerv(GL_SAMPLES,&drawSamples);
        if(drawSamples)return false;
    }
    if(!meta->colorValid)
        meta->colorValid=resolve_color_info(c,&meta->width,&meta->height,&meta->format);
    if(!meta->colorValid)return false;
    GLint width=meta->width,height=meta->height,format=meta->format;
    /* Resolve the whole source storage only if the app's rectangle extends
       outside it; normally only the requested region is resolved. */
    GLint x0=MAX(0,MIN(sx0,sx1)),y0=MAX(0,MIN(sy0,sy1));
    GLint x1=MIN(width,MAX(sx0,sx1)),y1=MIN(height,MAX(sy0,sy1));
    if(x0>=x1||y0>=y1)return false;
    /* GLES clips against the scratch extent on the second pass, so retain
       source-sized storage and its coordinate space. */
    GLenum prior=glGetError();if(prior&&!c->renderer.apiError)c->renderer.apiError=prior;
    if(!c->resolveFbo)glGenFramebuffers(1,&c->resolveFbo);
    if(!c->resolveColor)glGenRenderbuffers(1,&c->resolveColor);
    GLboolean scissor=GLRenderer_scissorEnabled(currentRenderer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,c->resolveFbo);
    GLenum result=GL_NO_ERROR;
    if(c->resolveWidth!=width||c->resolveHeight!=height||c->resolveFormat!=format){
        GLint oldRb=0;glGetIntegerv(GL_RENDERBUFFER_BINDING,&oldRb);
        glBindRenderbuffer(GL_RENDERBUFFER,c->resolveColor);
        glRenderbufferStorage(GL_RENDERBUFFER,format,width,height);
        glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,c->resolveColor);
        result=glGetError();
        if(!result&&glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)result=GL_INVALID_FRAMEBUFFER_OPERATION;
        if(!result){c->resolveWidth=width;c->resolveHeight=height;c->resolveFormat=format;}
        else c->resolveWidth=c->resolveHeight=c->resolveFormat=0;
        glBindRenderbuffer(GL_RENDERBUFFER,oldRb);
    }
    if(!result){
        if(scissor)glDisable(GL_SCISSOR_TEST);
        glBlitFramebuffer(x0,y0,x1,y1,x0,y0,x1,y1,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        result=glGetError();
        if(scissor)glEnable(GL_SCISSOR_TEST);
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
    if(!result){
        glBindFramebuffer(GL_READ_FRAMEBUFFER,c->resolveFbo);
        glBlitFramebuffer(sx0,sy0,sx1,sy1,dx0,dy0,dx1,dy1,GL_COLOR_BUFFER_BIT,filter);
        result=glGetError();
        glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    }
    if(c->renderer.profile.enabled&&c->resolveMessages<8){
        c->resolveMessages++;
        println("GladioMSAA read=%d draw=%d samples=%d format=0x%x src=%d,%d,%d,%d dst=%d,%d,%d,%d result=0x%x",
            read,draw,samples,format,sx0,sy0,sx1,sy1,dx0,dy0,dx1,dy1,result);
    }
    if(result&&!c->renderer.apiError)c->renderer.apiError=result;
    return true;
}

/* Preserve logical color, depth and stencil when leaving direct rendering. */
int gd_context_copy_unflipped(GDTarget* target) {
    pthread_mutex_lock(&runtime_mutex);
    GDContext* c=gd_context_current();int ok=0;
    if(!c||!c->draw||!c->draw->direct||!target_valid(target))goto out;
    GDView* src=view(c,c->draw);GDView* dst=view(c,target);
    if(!src||!dst||!src->depth||!dst->depth||target->width!=c->draw->width||target->height!=c->draw->height)goto out;
    GLenum prior=glGetError();if(prior&&!c->renderer.apiError)c->renderer.apiError=prior;
    GLint draw=c->renderer.clientState.framebuffer[1],read=c->renderer.clientState.framebuffer[2];
    GLboolean scissor=GLRenderer_scissorEnabled(currentRenderer);
    if(scissor)glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,src->fbo);
    GLint oldRead;glGetIntegerv(GL_READ_BUFFER,&oldRead);glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,dst->fbo);
    GLint oldDraw;glGetIntegerv(GL_DRAW_BUFFER0,&oldDraw);
    const GLenum color=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&color);
    int w=target->width,h=target->height;
    glBlitFramebuffer(0,h,w,0,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    glBlitFramebuffer(0,h,w,0,0,0,w,h,GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT,GL_NEAREST);
    const GLenum restore=oldDraw;glDrawBuffers(1,&restore);glReadBuffer(oldRead);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    if(scissor)glEnable(GL_SCISSOR_TEST);
    GLenum errorCode=glGetError();ok=errorCode==GL_NO_ERROR;
    if(!ok)println("gladio: direct migration failed: 0x%x",errorCode);
out:
    pthread_mutex_unlock(&runtime_mutex);return ok;
}

/* One stable render attachment per drawable. Only the exported color image
   rotates, so steady-state presentation never rebinds the EGL context. */
int gd_context_prepare_present(GDTarget* output) {
    pthread_mutex_lock(&runtime_mutex);
    GDContext* c = gd_context_current();
    int ok = 0;
    if (!c || !c->draw || !target_valid(output))
        goto out;
    if(c->draw==output&&output->direct){ok=1;goto out;}
    sweep_views(c, false);
    GDView* src = view(c, c->draw);
    GDView* dst = view(c, output);
    if (!src || !dst)
        goto out;
    GLint draw = c->renderer.clientState.framebuffer[1];
    GLint read = c->renderer.clientState.framebuffer[2];
    GLboolean scissor = GLRenderer_scissorEnabled(currentRenderer);
    if (scissor)
        glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, src->fbo);
    GLint source_buffer;
    glGetIntegerv(GL_READ_BUFFER, &source_buffer);
    if (source_buffer != GL_COLOR_ATTACHMENT0)
        glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst->fbo);
    int w = output->width, h = output->height;
    glBlitFramebuffer(0, 0, w, h, 0, h, w, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (source_buffer != GL_COLOR_ATTACHMENT0)
        glReadBuffer(source_buffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
    if (scissor)
        glEnable(GL_SCISSOR_TEST);
    ok = 1;
out:
    pthread_mutex_unlock(&runtime_mutex);
    return ok;
}

#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
int gd_test_read_present(GDTarget* output, int x, int y, void* pixel) {
    GDContext* c = gd_context_current();
    if (!c || !output)
        return 0;
    pthread_mutex_lock(&runtime_mutex);
    GDView* v = view(c, output);
    if (v) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, v->fbo);
        glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, c->renderer.clientState.framebuffer[2]);
    }
    pthread_mutex_unlock(&runtime_mutex);
    return v != NULL;
}
#endif

/* The worker only waits on an EGLSync. It never binds the game's context,
   accesses GL state or acquires the runtime lock. The window keeps EGL alive. */
bool gd_present_can_fence(void) {
    return fence_sync;
}
bool gd_present_can_fence_fd(void) {
    return native_fence_sync;
}
void* gd_present_create_fence(uint64_t* create_ns, uint64_t* flush_ns) {
    if (!fence_sync)
        return NULL;
    uint64_t start = create_ns ? gd_profile_now() : 0;
    EGLSyncKHR fence = create_sync(display, EGL_SYNC_FENCE_KHR, NULL);
    if (create_ns) *create_ns += gd_profile_now() - start;
    if (fence) {
        start = flush_ns ? gd_profile_now() : 0;
        glFlush();
        if (flush_ns) *flush_ns += gd_profile_now() - start;
    }
    return fence;
}
int gd_present_create_fence_fd(uint64_t* create_ns, uint64_t* flush_ns) {
    if (!native_fence_sync)
        return -1;
    uint64_t start = create_ns ? gd_profile_now() : 0;
    EGLSyncKHR fence = create_sync(display, EGL_SYNC_NATIVE_FENCE_ANDROID, NULL);
    if (create_ns) *create_ns += gd_profile_now() - start;
    if (!fence || fence == EGL_NO_SYNC_KHR)
        return -1;
    start = flush_ns ? gd_profile_now() : 0;
    glFlush();
    if (flush_ns) *flush_ns += gd_profile_now() - start;
    int fd = dup_native_fence_fd(display, fence);
    destroy_sync(display, fence);
    return fd >= 0 ? fd : -1;
}
bool gd_present_wait_fence(void* fence) {
    return !fence || wait_sync(display, fence, 0, 5000000000ull) == EGL_CONDITION_SATISFIED_KHR;
}
void gd_present_destroy_fence(void* fence) {
    if (fence)
        destroy_sync(display, fence);
}
