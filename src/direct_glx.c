extern void gd_dsa_materialize(unsigned keep);
#include "gl_context.h"
#include "call_watch.h"
#include "glx_client.h"
#include "target.h"
#include "x11_wire.h"
#include "displayx_wire.h"
#include <dlfcn.h>
#include <time.h>

enum GDSwapStage {
    SWAP_PENDING, SWAP_EVENTS, SWAP_ACQUIRE, SWAP_PREPARE, SWAP_FENCE,
    SWAP_FLUSH, SWAP_FINISH, SWAP_ROTATE, SWAP_PRESENT, SWAP_COMPLETE,
    SWAP_RESIZE, SWAP_STAGES
};
static const char* swapStageNames[SWAP_STAGES] = {
    "pending_draws", "events_geometry", "acquire", "prepare", "egl_fence",
    "gl_flush", "gl_finish", "rotate_bind", "present_submit", "complete_wait", "resize"
};
typedef struct GDDisplay GDDisplay;
typedef struct GDFrame {GDTarget* target;uint32_t pixmap,serial,waitFence;bool busy,direct;struct GDFrame* next;} GDFrame;
typedef struct GDDrawable {
    GLXDrawable id;uint32_t window,eid;unsigned width,height,depth;
    bool pbuffer,hudPublished,profile;int interval;
    uint64_t profileStart,profileSwapNs,profileReuseNs,profilePrepareNs;
    uint64_t profileLastSwap,profileMaxGap,profileMaxSwap;
    uint64_t swapStageNs[SWAP_STAGES], swapStageMax[SWAP_STAGES];
    unsigned profileGaps[17],profileGapCount;
    unsigned profileFrames;GDWire* wire;GDTarget* render;
    GDDisplayX* dx;uint8_t dxSwapchainId;bool dxCreated,dxNeedsReset;uint64_t dxPresentId;
    #define GD_FRAME_SLOTS 6
    GDFrame* frames[GD_FRAME_SLOTS];GDFrame* retired;unsigned nextSlot;uint32_t serial,complete;
    GDFrame* active;unsigned directOwner,profileDirectFrames;bool directDisabled;
    unsigned pendingWidth,pendingHeight;
    bool recheckGeometry;
    uint64_t msc,ust,queuedMsc;unsigned long events;
    struct GDDrawable* next;
} GDDrawable;
struct __GLXFBConfigRec {GDDisplay* display;GDVisual visual;int id;bool doubleBuffered;};
struct __GLXcontextRec {
    GDDisplay* display;GDContext* backend;GLXFBConfig config;
    GLXDrawable draw,read;unsigned token;bool deleted,everBound;int major,minor,profile,flags;
    struct __GLXcontextRec* next;
};
struct GDDisplay {Display* dpy;char* name;GDWire* wire;struct __GLXFBConfigRec configs[32];unsigned nconfig;
    GDDrawable* drawables;struct GDDisplay* next;};
static GDDisplay* displays;
static GLXContext contexts;
static uint8_t nextDxSwapchainId;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t xlib_once=PTHREAD_ONCE_INIT;
static const char* (*xdisplay_string)(Display*);
static int (*xsync)(Display*,Bool);
static XVisualInfo* (*xvisual_info)(Display*,long,XVisualInfo*,int*);
static void load_xlib(void){
    void* lib=dlopen("libX11.so.6",RTLD_NOW|RTLD_LOCAL);if(!lib)lib=dlopen("libX11.so",RTLD_NOW|RTLD_LOCAL);
    if(lib){xdisplay_string=dlsym(lib,"XDisplayString");xsync=dlsym(lib,"XSync");xvisual_info=dlsym(lib,"XGetVisualInfo");}
}
static GDDisplay* get_display(Display* dpy){
    for(GDDisplay* d=displays;d;d=d->next)if(d->dpy==dpy)return d;
    pthread_once(&xlib_once,load_xlib);
    const char* name=dpy&&xdisplay_string?xdisplay_string(dpy):getenv("DISPLAY");
    GDWire* wire=gd_wire_open(name);if(!wire)return NULL;
    GDDisplay* d=calloc(1,sizeof(*d));if(!d){gd_wire_close(wire);return NULL;}
    d->dpy=dpy;d->wire=wire;d->name=strdup(name?name:":0");
    GDVisual v[16];unsigned n=gd_wire_visuals(wire,v,16);d->nconfig=n*2;
    for(unsigned i=0;i<n;i++)for(unsigned b=0;b<2;b++){unsigned j=i*2+b;d->configs[j]=(struct __GLXFBConfigRec){d,v[i],j+1,!b};}
    d->next=displays;displays=d;return d;
}
static bool valid_config(GDDisplay* d,GLXFBConfig c){for(unsigned i=0;i<d->nconfig;i++)if(c==&d->configs[i])return true;return false;}
static bool valid_context(GLXContext c){for(GLXContext p=contexts;p;p=p->next)if(p==c)return true;return false;}
static GLXContext current(void){GDContext* b=gd_context_current();unsigned token=gd_context_id(b);for(GLXContext c=contexts;c;c=c->next)if(c->backend==b&&c->token==token)return c;return NULL;}
static void reap_contexts(void){GLXContext* slot=&contexts;while(*slot){GLXContext c=*slot;if(c->deleted&&gd_context_id(c->backend)!=c->token){*slot=c->next;free(c);}else slot=&c->next;}}
static GDDrawable* find_drawable(GDDisplay* d,GLXDrawable id){for(GDDrawable* p=d->drawables;p;p=p->next)if(p->id==id)return p;return NULL;}
static int config_value(GLXFBConfig c,int attr,int* v){
    switch(attr){
    case GLX_USE_GL:case GLX_RGBA:case GLX_X_RENDERABLE:*v=1;break;
    case GLX_DOUBLEBUFFER:*v=c->doubleBuffered;break;
    case GLX_RED_SIZE:case GLX_GREEN_SIZE:case GLX_BLUE_SIZE:*v=8;break;
    /* X visual depth excludes alpha; the GL backbuffer is RGBA8. */
    case GLX_ALPHA_SIZE:*v=8;break;
    case GLX_DEPTH_SIZE:*v=24;break;case GLX_STENCIL_SIZE:*v=8;break;
    case GLX_BUFFER_SIZE:*v=32;break;
    case GLX_STEREO:case GLX_LEVEL:case GLX_AUX_BUFFERS:case GLX_ACCUM_RED_SIZE:case GLX_ACCUM_GREEN_SIZE:
    case GLX_ACCUM_BLUE_SIZE:case GLX_ACCUM_ALPHA_SIZE:case GLX_SAMPLE_BUFFERS:case GLX_SAMPLES:case GLX_SCREEN:*v=0;break;
    case GLX_FBCONFIG_ID:*v=c->id;break;case GLX_VISUAL_ID:*v=c->visual.id;break;
    case GLX_X_VISUAL_TYPE:*v=GLX_TRUE_COLOR;break;
    case GLX_CONFIG_CAVEAT:case GLX_TRANSPARENT_TYPE:*v=GLX_NONE;break;
    case GLX_RENDER_TYPE:*v=GLX_RGBA_BIT;break;
    case GLX_DRAWABLE_TYPE:*v=GLX_WINDOW_BIT|GLX_PBUFFER_BIT;break;
    case GLX_MAX_PBUFFER_WIDTH:case GLX_MAX_PBUFFER_HEIGHT:*v=16384;break;
    case GLX_MAX_PBUFFER_PIXELS:*v=16384*16384;break;
    default:return GLX_BAD_ATTRIBUTE;
    }return 0;
}
static bool match(GLXFBConfig c,const int* attrs){
    if(!attrs)return true;
    for(int i=0;i<128&&attrs[i];i+=2){int attr=attrs[i],want=attrs[i+1],have;
        if(want==(int)GLX_DONT_CARE)continue;
        if(config_value(c,attr,&have))return false;
        switch(attr){
        case GLX_RED_SIZE:case GLX_GREEN_SIZE:case GLX_BLUE_SIZE:case GLX_ALPHA_SIZE:
        case GLX_DEPTH_SIZE:case GLX_STENCIL_SIZE:case GLX_BUFFER_SIZE:
        case GLX_SAMPLES:case GLX_SAMPLE_BUFFERS:case GLX_AUX_BUFFERS:
        case GLX_ACCUM_RED_SIZE:case GLX_ACCUM_GREEN_SIZE:case GLX_ACCUM_BLUE_SIZE:case GLX_ACCUM_ALPHA_SIZE:
            if(have<want)return false;break;
        case GLX_RENDER_TYPE:case GLX_DRAWABLE_TYPE:if((have&want)!=want)return false;break;
        default:if(have!=want)return false;
        }
    }return true;
}
GLXFBConfig* glXChooseFBConfig(Display* dpy,int screen,const int* attrs,int* count){
    if(count)*count=0;if(screen)return NULL;
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);GLXFBConfig* list=NULL;
    if(d){list=calloc(d->nconfig,sizeof(*list));if(list){unsigned n=0;for(unsigned i=0;i<d->nconfig;i++)if(match(&d->configs[i],attrs))list[n++]=&d->configs[i];
        if(count)*count=n;if(!n){free(list);list=NULL;}}}
    pthread_mutex_unlock(&mutex);return list;
}
GLXFBConfig* glXGetFBConfigs(Display* dpy,int screen,int* count){return glXChooseFBConfig(dpy,screen,NULL,count);}
int glXGetFBConfigAttrib(Display* dpy,GLXFBConfig config,int attr,int* value){
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);int result=d&&valid_config(d,config)?config_value(config,attr,value):GLX_BAD_VALUE;
    pthread_mutex_unlock(&mutex);return result;
}
XVisualInfo* glXGetVisualFromFBConfig(Display* dpy,GLXFBConfig c){
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);XVisualInfo* result=NULL;
    if(d&&valid_config(d,c)&&xvisual_info){XVisualInfo templ={.visualid=c->visual.id};int n;result=xvisual_info(dpy,1,&templ,&n);}
    pthread_mutex_unlock(&mutex);return result;
}
XVisualInfo* glXChooseVisual(Display* dpy,int screen,int* attrs){
    int converted[128],n=0;bool double_buffer=false;if(attrs)for(int i=0;i<120&&attrs[i]&&n<124;){int a=attrs[i++];if(a==GLX_DOUBLEBUFFER)double_buffer=true;
        if(a==GLX_RGBA)continue;
        converted[n++]=a;converted[n++]=(a==GLX_DOUBLEBUFFER||a==GLX_STEREO||a==GLX_USE_GL)?1:attrs[i++];}
    if(!double_buffer){converted[n++]=GLX_DOUBLEBUFFER;converted[n++]=0;}converted[n]=0;int count;GLXFBConfig* cs=glXChooseFBConfig(dpy,screen,converted,&count);
    XVisualInfo* v=cs?glXGetVisualFromFBConfig(dpy,cs[0]):NULL;free(cs);return v;
}
int glXGetConfig(Display* dpy,XVisualInfo* v,int a,int* out){
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);int result=GLX_BAD_VISUAL;
    if(d&&v)for(unsigned i=0;i<d->nconfig;i++)if(d->configs[i].visual.id==v->visualid){result=config_value(&d->configs[i],a,out);break;}
    pthread_mutex_unlock(&mutex);return result;
}
GLXContext glXCreateContextAttribsARB(Display* dpy,GLXFBConfig config,GLXContext shared,Bool direct,const int* attrs){
    (void)direct;pthread_mutex_lock(&mutex);reap_contexts();GDDisplay* d=get_display(dpy);GLXContext c=NULL;
    int major=3,minor=3,profile=GLX_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,flags=0;
    if(!d||!valid_config(d,config)||(shared&&(!valid_context(shared)||shared->deleted||shared->display!=d)))goto out;
    const char* legacy=getenv("GLADIO_LEGACY_VERSION");
    if(legacy&&strcmp(legacy,"1")==0){major=2;minor=1;}
    if(attrs)for(int i=0;i<128&&attrs[i];i+=2){
        if(attrs[i]==GLX_CONTEXT_MAJOR_VERSION_ARB||attrs[i]==GLX_CONTEXT_MINOR_VERSION_ARB){major=1;minor=0;break;}
    }
    if(attrs)for(int i=0;i<128&&attrs[i];i+=2)switch(attrs[i]){
        case GLX_CONTEXT_MAJOR_VERSION_ARB:major=attrs[i+1];break;case GLX_CONTEXT_MINOR_VERSION_ARB:minor=attrs[i+1];break;
        case GLX_CONTEXT_PROFILE_MASK_ARB:profile=attrs[i+1];break;case GLX_CONTEXT_FLAGS_ARB:flags=attrs[i+1];break;default:goto out;}
    if(major<1||major>3||minor<0||(major==1&&minor>5)||(major==2&&minor>1)||(major==3&&minor>3)||(profile!=1&&profile!=2)||(flags&~3))goto out;
    c=calloc(1,sizeof(*c));if(!c)goto out;
    c->backend=gd_context_create(1,1,shared?shared->backend:NULL);if(!c->backend){free(c);c=NULL;goto out;}
    c->token=gd_context_id(c->backend);c->display=d;c->config=config;c->major=major;c->minor=minor;c->profile=profile;c->flags=flags;c->next=contexts;contexts=c;
out:
    {const char* p=getenv("GLADIO_PROFILE");if(p&&!strcmp(p,"1"))
        println("GladioContextRequest version=%d.%d profile=%d accepted=%d",major,minor,profile,c!=NULL);}
    pthread_mutex_unlock(&mutex);return c;
}
GLXContext glXCreateNewContext(Display* dpy,GLXFBConfig config,int type,GLXContext shared,Bool direct){
    if(type!=GLX_RGBA_TYPE)return NULL;return glXCreateContextAttribsARB(dpy,config,shared,direct,NULL);
}
GLXContext glXCreateContext(Display* dpy,XVisualInfo* visual,GLXContext shared,Bool direct){
    int count;GLXFBConfig* configs=glXGetFBConfigs(dpy,visual?visual->screen:0,&count);GLXFBConfig chosen=NULL;
    for(int i=0;i<count;i++)if(!visual||configs[i]->visual.id==visual->visualid){chosen=configs[i];break;}
    GLXContext c=chosen?glXCreateNewContext(dpy,chosen,GLX_RGBA_TYPE,shared,direct):NULL;free(configs);return c;
}
static void frame_free(GDDrawable* p,GDFrame* f){if(!f)return;if(f->pixmap)gd_wire_free_pixmap(p->wire,f->pixmap);gd_wire_destroy_fence(p->wire,f->waitFence);gd_target_destroy(f->target);free(f);}
static uint32_t dx_present_mode(const GDDrawable* p) {
    const char* mode = getenv("DISPLAYX_PRESENT_MODE");
    if (mode) {
        if (strcmp(mode, "fifo") == 0) return 2;
        if (strcmp(mode, "mailbox") == 0 || strcmp(mode, "immediate") == 0) return 1;
    }
    return p->interval > 0 ? 2 : 1;
}
static int dx_drain(GDDrawable* p, int timeout_ms) {
    if (!p->dx || !p->dxCreated) return 0;
    uint32_t mask = 0;
    bool reset = false;
    int r = gd_displayx_poll(p->dx, timeout_ms, p->dxSwapchainId, &mask, &reset);
    if (r < 0) return -1;
    if (r > 0) {
        for (unsigned i = 0; i < GD_FRAME_SLOTS; ++i)
            if ((mask & (1u << i)) && p->frames[i]) p->frames[i]->busy = false;
        if (reset) p->dxNeedsReset = true;
    }
    return r;
}
static void dx_teardown(GDDrawable* p) {
    if (p->dx && p->dxCreated) {
        gd_displayx_destroy(p->dx, p->dxSwapchainId);
        p->dxCreated = false;
        p->dxNeedsReset = false;
        for (unsigned i = 0; i < GD_FRAME_SLOTS; ++i)
            if (p->frames[i]) p->frames[i]->busy = false;
    }
}
static void dx_disable(GDDrawable* p) {
    if (!p->dx) return;
    gd_displayx_close(p->dx);
    p->dx = NULL;
    p->dxCreated = false;
    p->dxNeedsReset = false;
}
static bool dx_ensure_swapchain(GDDrawable* p) {
    if (!p->dx) return false;
    if (p->dxCreated) return true;
    GDTarget* targets[GD_FRAME_SLOTS] = {0};
    for (unsigned i = 0; i < GD_FRAME_SLOTS; ++i) {
        if (!p->frames[i]) {
            GDFrame* f = calloc(1, sizeof(*f));
            if (!f) goto fail;
            f->target = gd_target_create(p->width, p->height, p->depth);
            if (!f->target) { free(f); goto fail; }
            if (!p->directDisabled && gd_context_can_direct())
                f->direct = gd_target_enable_direct(f->target, p->render);
            p->frames[i] = f;
        }
        p->frames[i]->busy = false;
        targets[i] = p->frames[i]->target;
    }
    uint8_t sid = ++nextDxSwapchainId;
    if (!sid) sid = ++nextDxSwapchainId;
    if (!gd_displayx_create(p->dx, sid, p->window, dx_present_mode(p), targets, GD_FRAME_SLOTS))
        goto fail;
    p->dxSwapchainId = sid;
    p->dxCreated = true;
    p->dxNeedsReset = false;
    return true;
fail:
    dx_disable(p);
    if (!p->active) {
        for (unsigned i = 0; i < GD_FRAME_SLOTS; ++i) {
            if (p->frames[i] && !p->frames[i]->pixmap) {
                frame_free(p, p->frames[i]);
                p->frames[i] = NULL;
            }
        }
    }
    return false;
}
static int events(GDDrawable* p,int wait){
    GDWireEvent e;int result=gd_wire_event(p->wire,&e,wait);if(result<=0)return result;
    if(e.type==0&&e.width&&e.height){p->pendingWidth=e.width;p->pendingHeight=e.height;}
    if(e.type==1){p->complete=e.serial;p->msc=e.msc;p->ust=e.ust;}
    if(e.type==2){for(unsigned i=0;i<GD_FRAME_SLOTS;i++)if(p->frames[i]&&p->frames[i]->pixmap==e.pixmap&&p->frames[i]->serial==e.serial)p->frames[i]->busy=false;
        for(GDFrame* f=p->retired;f;f=f->next)if(f->pixmap==e.pixmap&&f->serial==e.serial)f->busy=false;}
    GDFrame** slot=&p->retired;while(*slot){GDFrame* f=*slot;if(!f->busy){*slot=f->next;frame_free(p,f);}else slot=&f->next;}
    return 1;
}
static int resize(GDDrawable* p, unsigned width, unsigned height, unsigned depth, GLXContext ctx) {
    if (width > 16383)
        return 0;
    GDTarget* render = gd_target_create(width, height, -1);
    if (!render)
        return 0;
    if (ctx) {
        GDDrawable* read = find_drawable(ctx->display, ctx->read);
        if (!read || !gd_context_bind(ctx->backend, render, read == p ? render : read->render)) {
            gd_target_destroy(render);
            return 0;
        }
    }
    dx_teardown(p);
    for (unsigned i = 0; i < GD_FRAME_SLOTS; i++) {
        GDFrame* old = p->frames[i];
        if (old) {
            if (!old->pixmap) {
                frame_free(p, old);
            } else {
                old->next = p->retired;
                p->retired = old;
            }
            p->frames[i] = NULL;
        }
    }
    if (p->render)
        gd_target_destroy(p->render);
    p->render = render;
    p->width = width;
    p->height = height;
    p->depth = depth;
    p->nextSlot = 0;
    p->active=NULL;p->directOwner=0;
    return 1;
}
static GDFrame* dx_acquire_slot(GDDrawable* p, unsigned preferred, int excludeSlot, unsigned* outSlot) {
    if (!dx_ensure_swapchain(p))
        return NULL;
    while (dx_drain(p, 0) > 0) {
    }
    for (;;) {
        for (unsigned offset = 0; offset < GD_FRAME_SLOTS; ++offset) {
            unsigned idx = (preferred + offset) % GD_FRAME_SLOTS;
            if ((int)idx == excludeSlot)
                continue;
            GDFrame* frame = p->frames[idx];
            if (!frame || !frame->busy) {
                if (outSlot) *outSlot = idx;
                return frame;
            }
        }
        if (dx_drain(p, 5000) <= 0) {
            dx_disable(p);
            return NULL;
        }
    }
}
static GDFrame* frame_for_slot(GDDrawable* p,unsigned slot) {
    if (p->dx)
        return dx_acquire_slot(p, slot, -1, NULL);
x11_slot:;
    GDFrame* frame = p->frames[slot];
    if (!frame) {
        frame = calloc(1, sizeof(*frame));
        if (!frame)
            return NULL;
        frame->target = gd_target_create(p->width, p->height, p->depth);
        if (frame->target && !p->directDisabled && gd_context_can_direct())
            frame->direct = gd_target_enable_direct(frame->target,p->render);
        uint32_t pixmap = gd_wire_id(p->wire);
        if (!frame->target || !pixmap ||
            !gd_wire_import(p->wire, p->window, pixmap, p->width, p->height, p->depth, frame->target)) {
            frame_free(p, frame);
            return NULL;
        }
        frame->pixmap = pixmap;
        if (!(gd_wire_supports_fence_fd(p->wire) && gd_present_can_fence_fd()))
            frame->waitFence = gd_wire_create_fence(p->wire, p->window);
        p->frames[slot] = frame;
    }
    while (frame->busy) {
        if (events(p, 5000) <= 0)
            return NULL;
    }
    return frame;
}

static GDDrawable* window(GDDisplay* d,GLXDrawable id){
    GDDrawable* p=find_drawable(d,id);if(p)return p;
    if(d->dpy&&xsync)xsync(d->dpy,0);
    p=calloc(1,sizeof(*p));if(!p)return NULL;p->id=id;p->window=id;p->interval=0;
    const char* profile=getenv("GLADIO_PROFILE");
    p->profile=!profile||strcmp(profile,"0")!=0;
    p->wire=gd_wire_open(d->name);if(!p->wire)goto fail;
    unsigned width,height,depth;if(!gd_wire_geometry(p->wire,id,&width,&height,&depth))goto fail;
    p->eid=gd_wire_id(p->wire);if(!gd_wire_select(p->wire,id,p->eid)||!resize(p,width,height,depth,NULL))goto fail;
    p->dx=gd_displayx_open();
    p->next=d->drawables;d->drawables=p;return p;
fail:
    if(p->wire)gd_wire_close(p->wire);free(p);return NULL;
}
static GDTarget* back(GDDrawable* p){return p->active?p->active->target:p->render;}
static int leave_direct(GLXContext c,GDDrawable* p,const char* reason) {
    if(!p||!p->active)return 1;
    if(p->directOwner!=c->token)return 0;
    GLRenderer_drawImmediate(currentRenderer);
    if(!gd_context_copy_unflipped(p->render)||!gd_context_bind(c->backend,p->render,p->render))return 0;
    p->active=NULL;p->directOwner=0;p->directDisabled=true;
    if(p->profile)println("GladioPresent fallback=%s",reason);
    return 1;
}
int gd_glx_require_unflipped(const char* reason) {
    if(!gd_context_has_direct())return 1;
    pthread_mutex_lock(&mutex);
    GLXContext c=current();
    int ok=c&&leave_direct(c,find_drawable(c->display,c->draw),reason);
    pthread_mutex_unlock(&mutex);
    if(!ok&&currentRenderer&&!currentRenderer->apiError)currentRenderer->apiError=GL_INVALID_OPERATION;
    return ok;
}
void gd_glx_release_thread(void) {
    pthread_mutex_lock(&mutex);
    GLXContext c = current();
    GDDrawable* p = c ? find_drawable(c->display, c->draw) : NULL;
    if (p && p->active && p->directOwner == c->token && !leave_direct(c, p, "thread-release")) {
        /* The owner is exiting even when migration fails. Do not leave a
           drawable pinned to a context that can no longer update it. */
        p->active = NULL;
        p->directOwner = 0;
        p->directDisabled = true;
    }
    gd_context_release();
    reap_contexts();
    pthread_mutex_unlock(&mutex);
}
Bool glXMakeContextCurrent(Display* dpy,GLXDrawable draw,GLXDrawable read,GLXContext c){
    pthread_mutex_lock(&mutex);int ok=0;
    if (c ? (!valid_context(c) || c->deleted || c->display->dpy != dpy || !draw || !read)
          : (draw || read)) goto out;
    GDDrawable *d = NULL, *r = NULL;
    if (c) {
        d = window(c->display, draw);
        r = draw == read ? d : window(c->display, read);
        if (!d || !r) goto out;
    }
    GLXContext old=current();
    if(old&&(old!=c||old->draw!=draw||old->read!=read)){
        GDDrawable* previous=find_drawable(old->display,old->draw);
        if(previous&&previous->active){
            if(old->deleted){previous->active=NULL;previous->directOwner=0;previous->directDisabled=true;}
            else if(!leave_direct(old,previous,"context-switch"))goto out;
        }
    }
    if(!c){ok=gd_context_release();goto out;}
    if((d->active&&(d->directOwner!=c->token||d!=r))||
       (r->active&&(r->directOwner!=c->token||d!=r)))goto out;
    ok=gd_context_bind(c->backend,back(d),back(r));if(ok){c->draw=draw;c->read=read;
        currentRenderer->apiMajor=c->major;currentRenderer->apiMinor=c->minor;currentRenderer->apiProfile=c->profile;currentRenderer->apiFlags=c->flags;currentRenderer->doubleBuffered=!d->pbuffer&&c->config->doubleBuffered;
        if(!c->everBound){currentRenderer->drawFront=!c->config->doubleBuffered;c->everBound=true;}
        if(!d->pbuffer&&!d->hudPublished)
            d->hudPublished=gd_wire_publish_driver(d->wire,d->window,gd_host_renderer());}
out:reap_contexts();pthread_mutex_unlock(&mutex);return ok;
}
Bool glXMakeCurrent(Display* dpy,GLXDrawable draw,GLXContext c){return glXMakeContextCurrent(dpy,draw,draw,c);}
GLXPbuffer glXCreatePbuffer(Display* dpy,GLXFBConfig config,const int* attrs){
    unsigned width=1,height=1;if(attrs)for(int i=0;i<128&&attrs[i];i+=2)switch(attrs[i]){
        case GLX_PBUFFER_WIDTH:width=attrs[i+1];break;case GLX_PBUFFER_HEIGHT:height=attrs[i+1];break;
        case GLX_PRESERVED_CONTENTS:case GLX_LARGEST_PBUFFER:break;default:return 0;}
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);GDDrawable* p=NULL;
    if(d&&valid_config(d,config)){p=calloc(1,sizeof(*p));if(p){p->render=gd_target_create(width,height,0);
        if(!p->render){free(p);p=NULL;}else{p->id=gd_wire_id(d->wire);p->width=width;p->height=height;p->pbuffer=true;p->next=d->drawables;d->drawables=p;}}}
    GLXPbuffer id=p?p->id:0;pthread_mutex_unlock(&mutex);return id;
}
GLXWindow glXCreateWindow(Display* dpy,GLXFBConfig config,Window id,const int* attrs){
    if(attrs&&attrs[0])return 0;pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);
    int ok=d&&valid_config(d,config)&&window(d,id);pthread_mutex_unlock(&mutex);return ok?id:0;
}
static void drawable_free(GDDrawable* p){
    dx_teardown(p);
    dx_disable(p);
    gd_wire_close(p->wire);
    if(p->render)gd_target_destroy(p->render);
    for(unsigned i=0;i<GD_FRAME_SLOTS;i++)if(p->frames[i]){gd_target_destroy(p->frames[i]->target);free(p->frames[i]);}
    while(p->retired){GDFrame* f=p->retired;p->retired=f->next;gd_target_destroy(f->target);free(f);}
    free(p);
}
static void destroy_drawable(Display* dpy,GLXDrawable id){
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);if(d){GDDrawable** s=&d->drawables;
        while(*s&&(*s)->id!=id)s=&(*s)->next;if(*s){GDDrawable* p=*s;*s=p->next;drawable_free(p);}}
    pthread_mutex_unlock(&mutex);
}
void glXDestroyPbuffer(Display* dpy,GLXPbuffer id){destroy_drawable(dpy,id);}
void glXDestroyWindow(Display* dpy,GLXWindow id){destroy_drawable(dpy,id);}
void glXDestroyContext(Display* dpy,GLXContext c){
    pthread_mutex_lock(&mutex);if(valid_context(c)&&c->display->dpy==dpy){
        if(current()==c)(void)leave_direct(c,find_drawable(c->display,c->draw),"context-destroy");
        c->deleted=true;if(gd_context_id(c->backend)==c->token)gd_context_destroy(c->backend);}
    reap_contexts();pthread_mutex_unlock(&mutex);
}
static uint64_t profile_time(void) {
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC,&value);
    return (uint64_t)value.tv_sec*1000000000ull+value.tv_nsec;
}

/* Opt-in producer metrics. Reuse includes waiting for a previous GPU job and
   Present Idle, while submit measures CPU time in SwapBuffers itself. */
static void profile_frame(GDDrawable* window,uint64_t start,uint64_t reuse,uint64_t prepare,bool async,bool direct,const uint64_t stages[SWAP_STAGES]) {
    if(!start)return;
    uint64_t now=profile_time();
    if(!window->profileStart)window->profileStart=start;
    window->profileFrames++;
    for(unsigned i=0;i<SWAP_STAGES;i++) {
        window->swapStageNs[i]+=stages[i];
        if(stages[i]>window->swapStageMax[i])window->swapStageMax[i]=stages[i];
    }
    window->profileDirectFrames+=direct;
    window->profileSwapNs+=now-start;
    if(now-start>window->profileMaxSwap)window->profileMaxSwap=now-start;
    if(window->profileLastSwap){
        uint64_t gap=start-window->profileLastSwap;
        if(gap>window->profileMaxGap)window->profileMaxGap=gap;
        unsigned bucket=0;while(bucket<16&&gap>((uint64_t)1<<bucket)*1000000ull)++bucket;
        ++window->profileGaps[bucket];++window->profileGapCount;
    }
    window->profileLastSwap=start;
    window->profileReuseNs+=reuse;
    window->profilePrepareNs+=prepare;
    uint64_t elapsed=now-window->profileStart;
    if(elapsed<2000000000ull)return;
    double n=window->profileFrames;
    println("GladioProfile window=%lu frames=%u producer_fps=%.1f swap_cpu_ms=%.3f reuse_wait_ms=%.3f prepare_ms=%.3f sync=%s",
            (unsigned long)window->window,window->profileFrames,n*1e9/elapsed,
            window->profileSwapNs/n/1e6,window->profileReuseNs/n/1e6,window->profilePrepareNs/n/1e6,
            async?"EGL/XSync":"glFinish");
    for(unsigned i=0;i<SWAP_STAGES;i++) {
        if(window->swapStageNs[i])
            println("GladioSwapCost stage=%s avg_ms=%.3f max_ms=%.3f",
                    swapStageNames[i], window->swapStageNs[i]/n/1e6, window->swapStageMax[i]/1e6);
    }
    memset(window->swapStageNs,0,sizeof(window->swapStageNs));
    memset(window->swapStageMax,0,sizeof(window->swapStageMax));
    unsigned p95=0,p99=0,cumulative=0;
    for(unsigned i=0;i<17;i++){
        cumulative+=window->profileGaps[i];
        if(cumulative*100<window->profileGapCount*95)p95=i+1;
        if(cumulative*100<window->profileGapCount*99)p99=i+1;
    }
    println("GladioFrameGap max_ms=%.3f p95_bucket_ms=%u p99_bucket_ms=%u max_swap_ms=%.3f",
        window->profileMaxGap/1e6,1u<<p95,1u<<p99,window->profileMaxSwap/1e6);
    println("GladioPresent direct_frames=%u copied_frames=%u",window->profileDirectFrames,
        window->profileFrames-window->profileDirectFrames);
    window->profileDirectFrames=0;
    if(currentRenderer)GLRenderer_profileReport(currentRenderer);
    if(currentRenderer && !currentRenderer->profile.enabled) window->profile = false;
    window->profileMaxGap=window->profileMaxSwap=window->profileGapCount=0;
    memset(window->profileGaps,0,sizeof(window->profileGaps));
    window->profileFrames=0;
    window->profileSwapNs=window->profileReuseNs=window->profilePrepareNs=0;
    window->profileStart=now;
}

static void profile_swap_stage(GDDrawable* p, uint64_t stages[SWAP_STAGES],
                               enum GDSwapStage stage, uint64_t start) {
    if(p->profile)stages[stage]+=profile_time()-start;
}
static void tbdr_invalidate_before_present(void) {
    /* On TBDR (Mali-G52), discard depth & stencil before SwapBuffers/present
     * so the GPU does not flush transient depth/stencil tiles back to RAM. */
    GLuint drawFb = currentRenderer->clientState.framebuffer[indexOfGLTarget(GL_DRAW_FRAMEBUFFER)];
    if (drawFb == 0 || drawFb == currentRenderer->displayBuffer) {
        static const GLenum defaultDiscard[2] = { GL_DEPTH, GL_STENCIL };
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 2, defaultDiscard);
    } else {
        static const GLenum fboDiscard[2] = { GL_DEPTH_ATTACHMENT, GL_STENCIL_ATTACHMENT };
        glInvalidateFramebuffer(GL_DRAW_FRAMEBUFFER, 2, fboDiscard);
    }
}

static int swap_buffers(Display* dpy, GLXDrawable id, bool finish, bool front) {
    pthread_mutex_lock(&mutex);
    int submitted = 0;
    GLXContext c = current();
    GDDrawable* p = c ? find_drawable(c->display, id) : NULL;
    if (!c || c->display->dpy != dpy || !p || c->draw != id)
        goto out;
    gd_dsa_materialize(0);
    uint64_t swap_start=p->profile?profile_time():0;
    uint64_t stages[SWAP_STAGES]={0};
    uint64_t stage_start=swap_start;
    GLRenderer_drawImmediate(currentRenderer);
    GLRenderer_profileError(currentRenderer, "before-present");
    if (p->pbuffer) {
        if (!finish)
            glFlush();
        goto out;
    }
            
    /* Discard finished depth/stencil tiles before presenting */
    tbdr_invalidate_before_present();

    profile_swap_stage(p,stages,SWAP_PENDING,stage_start);
    stage_start=p->profile?profile_time():0;
    while (events(p, 0) > 0) {
    }
    if (p->dx) {
        while (dx_drain(p, 0) > 0) {
        }
        if (p->dxNeedsReset) {
            if (p->active) {
                gd_context_bind(c->backend, p->render, p->render);
                p->active = NULL;
                p->directOwner = 0;
            }
            dx_teardown(p);
            dx_ensure_swapchain(p);
        }
    }
    unsigned width = p->pendingWidth ? p->pendingWidth : p->width;
    unsigned height = p->pendingHeight ? p->pendingHeight : p->height;
    unsigned depth = p->depth;
    p->pendingWidth = p->pendingHeight = 0;
    if (p->recheckGeometry) {
        p->recheckGeometry = false;
        if (!gd_wire_geometry(p->wire, p->window, &width, &height, &depth))
            goto out;
    }
    profile_swap_stage(p,stages,SWAP_EVENTS,stage_start);
    uint64_t reuse_start=p->profile?profile_time():0;
    GDFrame* frame = p->active?p->active:frame_for_slot(p,p->nextSlot);
    bool direct=p->active!=NULL;
    profile_swap_stage(p,stages,SWAP_ACQUIRE,reuse_start);
    uint64_t reuse_ns=p->profile?profile_time()-reuse_start:0;
    uint64_t prepare_start=p->profile?profile_time():0;
    if (!frame)
        goto out;
    if (!gd_context_prepare_present(frame->target)) {

        println("gladio: AHB presentation preparation failed");
        goto out;
    }
    uint64_t prepare_ns=p->profile?profile_time()-prepare_start:0;
    if(p->profile)stages[SWAP_PREPARE]=prepare_ns;
    const bool use_dx = p->dx && p->dxCreated;
    const bool use_x11_fd = !use_dx && gd_wire_supports_fence_fd(p->wire) && gd_present_can_fence_fd();
    int fence_fd = -1;
    void* gpu_fence = NULL;
    if (use_dx || use_x11_fd) {
        if (!finish)
            fence_fd = gd_present_create_fence_fd(p->profile?&stages[SWAP_FENCE]:NULL,
                                                  p->profile?&stages[SWAP_FLUSH]:NULL);
        if (fence_fd < 0) {
            stage_start=p->profile?profile_time():0;
            glFinish();
            profile_swap_stage(p,stages,SWAP_FINISH,stage_start);
        }
    } else {
        gpu_fence = frame->waitFence && !finish ?
            gd_present_create_fence(p->profile?&stages[SWAP_FENCE]:NULL,
                                    p->profile?&stages[SWAP_FLUSH]:NULL) : NULL;
        if (!gpu_fence) {
            stage_start=p->profile?profile_time():0;
            glFinish();
            profile_swap_stage(p,stages,SWAP_FINISH,stage_start);
        }
    }
    GLRenderer_resetStreamKicks(currentRenderer);
    /* Bind the next idle image before handing the current one to X11/DisplayX. */
    bool resize_pending=width!=p->width||height!=p->height||depth!=p->depth;
    bool eligible=!p->directDisabled&&gd_context_can_direct()&&c->draw==c->read&&
        c->config->doubleBuffered&&!currentRenderer->drawFront&&!front&&!finish;
    bool rotate=eligible&&!resize_pending;
    unsigned currentSlot = p->nextSlot;
    for (unsigned i = 0; i < GD_FRAME_SLOTS; ++i)
        if (p->frames[i] == frame) { currentSlot = i; break; }
    unsigned next=(currentSlot+1)%GD_FRAME_SLOTS;
    stage_start=p->profile?profile_time():0;
    if(rotate){
        uint64_t acquire=p->profile?profile_time():0;
        GDFrame* candidate=use_dx?dx_acquire_slot(p,next,(int)currentSlot,&next):frame_for_slot(p,next);
        if(candidate && candidate->direct &&
           gd_context_bind(c->backend, candidate->target, candidate->target)){
            p->active=candidate;p->directOwner=c->token;
        }else rotate=false;
        if(p->profile)reuse_ns+=profile_time()-acquire;
    }
    if(!rotate&&direct){
        /* Explicit swaps do not promise preserved back-buffer contents. */
        if(!gd_context_bind(c->backend,p->render,p->render)){
            if (fence_fd >= 0) close(fence_fd);
            gd_present_destroy_fence(gpu_fence);goto out;
        }
        p->active=NULL;p->directOwner=0;
    }
    if(eligible&&!rotate&&!resize_pending){
        p->directDisabled=true;
        if(p->profile)println("GladioPresent fallback=target-allocation");
    }
    profile_swap_stage(p,stages,SWAP_ROTATE,stage_start);
    uint32_t serial = ++p->serial;
    stage_start=p->profile?profile_time():0;
    /* Present the newest frame as soon as it is ready. Asking the server to
       wait for a target refresh makes fps step in whole refresh counts (60/n)
       and adds up to one refresh of delay on every frame. */
    const int pace = 0;
    if (use_dx) {
        if (!gd_displayx_present(p->dx, p->dxSwapchainId, currentSlot, ++p->dxPresentId, fence_fd)) {
            dx_disable(p);
            p->nextSlot = next;
            goto out;
        }
        fence_fd = -1;
    } else if (use_x11_fd && fence_fd >= 0) {
        if (!gd_wire_present_fd(p->wire, p->window, frame->pixmap, serial, pace, fence_fd)) {
            p->nextSlot = next;
            goto out;
        }
        fence_fd = -1;
    } else {
        /* Queue consecutive MSC targets without synchronously awaiting each
           CompleteNotify. Present Idle and the three export slots bound reuse. */
        uint64_t presentBase=p->msc>p->queuedMsc?p->msc:p->queuedMsc;
        if(pace && presentBase>UINT64_MAX-(unsigned)pace) {
            if (fence_fd >= 0) close(fence_fd);
            gd_present_destroy_fence(gpu_fence);goto out;
        }
        if (!gd_wire_present(p->wire, p->window, frame->pixmap, serial, pace, presentBase, frame->waitFence,
                             gpu_fence)){
            p->nextSlot=next;
            goto out;
        }
        if(pace)p->queuedMsc=presentBase+(unsigned)pace;
    }

    profile_swap_stage(p,stages,SWAP_PRESENT,stage_start);
    submitted = 1;
    currentRenderer->defaultBlitPending = false;
    frame->serial = serial;
    frame->busy = true;
    p->nextSlot = next;
    if (resize_pending) {
        stage_start=p->profile?profile_time():0;
        /* Present the rendered image first, then update the GL default target. */
        if (!resize(p, width, height, depth, c)) {
            p->pendingWidth = width;
            p->pendingHeight = height;
        }
        profile_swap_stage(p,stages,SWAP_RESIZE,stage_start);
    }
    profile_frame(p,swap_start,reuse_ns,prepare_ns,gpu_fence!=NULL||use_dx||use_x11_fd,direct,stages);
out:
    if (p && p->dx && *gd_displayx_error(p->dx))
        println("gladio: DisplayX presentation failed: %s", gd_displayx_error(p->dx));
    if (p && p->wire && *gd_wire_error(p->wire))
        println("gladio: presentation failed: %s", gd_wire_error(p->wire));
    pthread_mutex_unlock(&mutex);
    return submitted;
}
void glXSwapBuffers(Display* dpy, GLXDrawable drawable) {
    GD_CALL_WATCH("glXSwapBuffers", currentRenderer && currentRenderer->profile.enabled && !currentRenderer->startupPresented);
    if (swap_buffers(dpy, drawable, false, false) && currentRenderer)
        currentRenderer->startupPresented = true;
}
#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
GD_PUBLIC int gd_test_last_present_complete(void) {
    pthread_mutex_lock(&mutex);
    GLXContext c=current();GDDrawable* p=c?find_drawable(c->display,c->draw):NULL;
    int complete=p&&p->complete==p->serial;
    pthread_mutex_unlock(&mutex);return complete;
}
GD_PUBLIC unsigned gd_test_outstanding_presents(void) {
    pthread_mutex_lock(&mutex);
    GLXContext c=current();GDDrawable* p=c?find_drawable(c->display,c->draw):NULL;
    unsigned busy=0;
    if(p)for(unsigned i=0;i<GD_FRAME_SLOTS;i++)if(p->frames[i]&&p->frames[i]->busy)++busy;
    pthread_mutex_unlock(&mutex);return busy;
}
GD_PUBLIC int gd_test_direct_active(void) {
    pthread_mutex_lock(&mutex);
    GLXContext c=current();GDDrawable* p=c?find_drawable(c->display,c->draw):NULL;
    int active=p&&p->active&&gd_context_has_direct();
    pthread_mutex_unlock(&mutex);return active;
}
GD_PUBLIC int gd_test_direct_supported(void) {return gd_context_can_direct();}
GD_PUBLIC int gd_test_uses_present_fence(void) {
    pthread_mutex_lock(&mutex);
    GLXContext c = current();
    GDDrawable* p = c ? find_drawable(c->display, c->draw) : NULL;
    GDFrame* f = p && !p->pbuffer ? p->frames[(p->nextSlot + GD_FRAME_SLOTS - 1) % GD_FRAME_SLOTS] : NULL;
    int uses = f && f->waitFence;
    pthread_mutex_unlock(&mutex);
    return uses;
}
GD_PUBLIC int gd_test_present_pixel(int x, int y, void* pixel) {
    pthread_mutex_lock(&mutex);
    GLXContext c = current();
    GDDrawable* p = c ? find_drawable(c->display, c->draw) : NULL;
    GDFrame* f = p && !p->pbuffer ? p->frames[(p->nextSlot + GD_FRAME_SLOTS - 1) % GD_FRAME_SLOTS] : NULL;
    int ok = f && gd_test_read_present(f->target, x, y, pixel);
    pthread_mutex_unlock(&mutex);
    return ok;
}
#endif
GLXContext glXGetCurrentContext(void){pthread_mutex_lock(&mutex);GLXContext c=current();pthread_mutex_unlock(&mutex);return c;}
Display* glXGetCurrentDisplay(void){GLXContext c=glXGetCurrentContext();return c?c->display->dpy:NULL;}
GLXDrawable glXGetCurrentDrawable(void){GLXContext c=glXGetCurrentContext();return c?c->draw:0;}
GLXDrawable glXGetCurrentReadDrawable(void){GLXContext c=glXGetCurrentContext();return c?c->read:0;}
Bool glXIsDirect(Display* dpy,GLXContext c){pthread_mutex_lock(&mutex);int ok=valid_context(c)&&c->display->dpy==dpy;pthread_mutex_unlock(&mutex);return ok;}
int glXQueryContext(Display* dpy,GLXContext c,int attr,int* value){
    pthread_mutex_lock(&mutex);int result=GLX_BAD_CONTEXT;if(valid_context(c)&&c->display->dpy==dpy){result=0;
        switch(attr){case GLX_FBCONFIG_ID:*value=c->config->id;break;case GLX_RENDER_TYPE:*value=GLX_RGBA_TYPE;break;
        case GLX_SCREEN:*value=0;break;default:result=GLX_BAD_ATTRIBUTE;}}
    pthread_mutex_unlock(&mutex);return result;
}
void glXQueryDrawable(Display* dpy,GLXDrawable id,int attr,unsigned* value){
    pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);GDDrawable* p=d?find_drawable(d,id):NULL;*value=0;
    if(p){switch(attr){case GLX_WIDTH:*value=p->width;break;case GLX_HEIGHT:*value=p->height;break;case GLX_EVENT_MASK:*value=p->events;break;case 0x20f1:*value=p->interval;break;case 0x20f2:*value=1;break;}}
    pthread_mutex_unlock(&mutex);
}
Bool glXQueryVersion(Display* dpy,int* major,int* minor){(void)dpy;if(major)*major=1;if(minor)*minor=4;return 1;}
Bool glXQueryExtension(Display* dpy,int* error,int* event){pthread_mutex_lock(&mutex);int ok=get_display(dpy)!=NULL;pthread_mutex_unlock(&mutex);if(error)*error=0;if(event)*event=0;return ok;}
const char* glXQueryExtensionsString(Display* dpy,int screen){(void)dpy;return screen?"":"GLX_ARB_get_proc_address GLX_ARB_create_context GLX_ARB_create_context_profile GLX_EXT_visual_info GLX_EXT_visual_rating GLX_EXT_swap_control GLX_MESA_swap_control GLX_SGI_swap_control";}
const char* glXGetClientString(Display* dpy,int name){(void)dpy;return name==GLX_VENDOR?"Gladio":name==GLX_VERSION?"1.4":name==GLX_EXTENSIONS?glXQueryExtensionsString(dpy,0):NULL;}
const char* glXQueryServerString(Display* dpy,int screen,int name){return screen?NULL:glXGetClientString(dpy,name);}
void glXSwapIntervalEXT(Display* dpy,GLXDrawable id,int interval){if(interval<0||interval>1)return;pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);GDDrawable* p=d?find_drawable(d,id):NULL;if(p)p->interval=interval;pthread_mutex_unlock(&mutex);}
int glXSwapIntervalMESA(unsigned interval){if(interval>1)return GLX_BAD_VALUE;GLXContext c=glXGetCurrentContext();if(!c)return GLX_BAD_CONTEXT;glXSwapIntervalEXT(c->display->dpy,c->draw,interval);return 0;}
int glXGetSwapIntervalMESA(void){pthread_mutex_lock(&mutex);GLXContext c=current();GDDrawable* p=c?find_drawable(c->display,c->draw):NULL;int i=p?p->interval:0;pthread_mutex_unlock(&mutex);return i;}
int glXSwapIntervalSGI(int interval){return interval<1?GLX_BAD_VALUE:glXSwapIntervalMESA(interval);}
void glXSelectEvent(Display* dpy,GLXDrawable id,unsigned long mask){pthread_mutex_lock(&mutex);GDDisplay* d=get_display(dpy);GDDrawable* p=d?find_drawable(d,id):NULL;if(p)p->events=mask;pthread_mutex_unlock(&mutex);}
void glXGetSelectedEvent(Display* dpy,GLXDrawable id,unsigned long* mask){unsigned value;glXQueryDrawable(dpy,id,GLX_EVENT_MASK,&value);*mask=value;}
void glXWaitGL(void){if(currentRenderer){GLRenderer_drawImmediate(currentRenderer);glFinish();}}
void glXWaitX(void){
    Display* dpy=glXGetCurrentDisplay();
    if(dpy&&xsync)xsync(dpy,0);
    pthread_mutex_lock(&mutex);
    GLXContext c=current();
    GDDrawable* p=c?find_drawable(c->display,c->draw):NULL;
    if(p&&!p->pbuffer)p->recheckGeometry=true;
    pthread_mutex_unlock(&mutex);
}
GLXPixmap glXCreatePixmap(Display* dpy,GLXFBConfig c,Pixmap p,const int* attrs){(void)dpy;(void)c;(void)p;(void)attrs;return 0;}
GLXPixmap glXCreateGLXPixmap(Display* dpy,XVisualInfo* v,Pixmap p){(void)dpy;(void)v;(void)p;return 0;}
void glXDestroyPixmap(Display* dpy,GLXPixmap p){destroy_drawable(dpy,p);}
void glXDestroyGLXPixmap(Display* dpy,GLXPixmap p){destroy_drawable(dpy,p);}
void glXCopyContext(Display* dpy,GLXContext src,GLXContext dst,unsigned long mask){(void)dpy;(void)src;(void)dst;(void)mask;println("gladio: glXCopyContext is unsupported");}
void glXUseXFont(Font font,int first,int count,int list){(void)font;(void)first;(void)count;(void)list;println("gladio: glXUseXFont is unsupported");}
int gd_glx_shutdown(void){
    pthread_mutex_lock(&mutex);if(gd_context_current()){pthread_mutex_unlock(&mutex);return 0;}
    while(contexts){GLXContext c=contexts;contexts=c->next;if(gd_context_id(c->backend)==c->token)gd_context_destroy(c->backend);free(c);}
    while(displays){GDDisplay* d=displays;displays=d->next;while(d->drawables){GDDrawable* p=d->drawables;d->drawables=p->next;drawable_free(p);}
        gd_wire_close(d->wire);free(d->name);free(d);}
    pthread_mutex_unlock(&mutex);return gd_runtime_shutdown();
}

int gd_glx_flush_front(bool finish){
    if(!currentRenderer||(!currentRenderer->drawFront&&!currentRenderer->defaultBlitPending))return 0;
    if(currentRenderer->clientState.framebuffer[1]!=gd_default_framebuffer(GL_DRAW_FRAMEBUFFER))return 0;
    GLXContext c=glXGetCurrentContext();
    if(c&&!gd_glx_require_unflipped("front-flush"))return 0;
    return c?swap_buffers(c->display->dpy,c->draw,finish,true):0;
}
