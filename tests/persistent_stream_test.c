#include "gladio.h"
#include "gl_renderer.h"
#include <assert.h>

static unsigned char memory[GD_STREAM_PAGES * GD_STREAM_PAGE_BYTES];
static unsigned char payload[GD_STREAM_PAGE_BYTES];
static GLuint bound;
static unsigned stores, maps, writes, fences, deletes, unmaps, syncDeletes, waits;
static bool ready, failMap, failFence, failWait;
static GLenum errorCode;
static void noop(void) {}
static void GL_APIENTRY bind_buffer(GLenum target, GLuint id) {
    assert(target == GL_ARRAY_BUFFER || target == GL_ELEMENT_ARRAY_BUFFER || target == GL_COPY_WRITE_BUFFER);
    bound = id;
}
static GLenum GL_APIENTRY get_error(void) {
    GLenum e=errorCode; errorCode=0; return e;
}
static void GL_APIENTRY gen_buffers(GLsizei n, GLuint* ids) { assert(n==1); *ids=8; }
static void GL_APIENTRY delete_buffers(GLsizei n, const GLuint* ids) {
    assert(n==1 && *ids==8); ++deletes;
}
static void GL_APIENTRY storage(GLenum target, GLsizeiptr size, const void* data, GLbitfield flags) {
    assert(bound==8 && size==sizeof(memory) && !data);
    assert(flags==(GL_MAP_WRITE_BIT|GL_MAP_PERSISTENT_BIT_EXT|GL_MAP_COHERENT_BIT_EXT));
    memset(memory,0,sizeof(memory)); ++stores;
}
static void* GL_APIENTRY map_range(GLenum target, GLintptr offset, GLsizeiptr size, GLbitfield flags) {
    assert(bound==8 && !offset && size==sizeof(memory));
    assert(flags==(GL_MAP_WRITE_BIT|GL_MAP_PERSISTENT_BIT_EXT|GL_MAP_COHERENT_BIT_EXT));
    ++maps; return failMap?NULL:memory;
}
static GLboolean GL_APIENTRY unmap(GLenum target) { assert(bound==8); ++unmaps; return GL_TRUE; }
static void GL_APIENTRY buffer_data(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
    assert(bound==7 && usage==GL_STREAM_DRAW);
    if (data && size > 0) memcpy(payload,data,size <= sizeof(payload) ? size : sizeof(payload));
}
static void GL_APIENTRY buffer_sub_data(GLenum target, GLintptr offset, GLsizeiptr size, const void* data) {
    assert(bound==7 && data && size > 0);
    if (size <= sizeof(payload)) memcpy(payload,data,size);
    ++writes;
}
static GLsync GL_APIENTRY fence(GLenum condition, GLbitfield flags) {
    assert(condition==GL_SYNC_GPU_COMMANDS_COMPLETE&&!flags);
    return failFence?NULL:(GLsync)(uintptr_t)++fences;
}
static GLenum GL_APIENTRY wait_sync(GLsync sync, GLbitfield flags, GLuint64 timeout) {
    assert(sync&&!flags&&!timeout); ++waits;
    return failWait?GL_WAIT_FAILED:ready?GL_ALREADY_SIGNALED:GL_TIMEOUT_EXPIRED;
}
static void GL_APIENTRY delete_sync(GLsync sync) { assert(sync); ++syncDeletes; }
static GDProc resolve(const char* name, void* user) {
    (void)user;
#define RESOLVE(gl,fn) if(!strcmp(name,#gl))return (GDProc)fn
    RESOLVE(glBindBuffer,bind_buffer);
    RESOLVE(glGetError,get_error);
    RESOLVE(glGenBuffers,gen_buffers);
    RESOLVE(glDeleteBuffers,delete_buffers);
    RESOLVE(glMapBufferRange,map_range);
    RESOLVE(glUnmapBuffer,unmap);
    RESOLVE(glBufferData,buffer_data);
    RESOLVE(glBufferSubData,buffer_sub_data);
    RESOLVE(glFenceSync,fence);
    RESOLVE(glClientWaitSync,wait_sync);
    RESOLVE(glDeleteSync,delete_sync);
#undef RESOLVE
    return noop;
}
static void init(GLRenderer* r) {
    memset(r,0,sizeof(*r)); r->bufferIds[1]=7;
    r->streamDisabled=r->persistentStreams=r->profile.enabled=true;
    r->host.bufferStorage=storage;
}
int main(void) {
    assert(gd_load_gles(resolve,NULL,NULL));
    GLRenderer r;
    static unsigned char data[64*1024];
    const unsigned perPage = GD_STREAM_PAGE_BYTES / sizeof(data);
    const unsigned totalChunks = GD_STREAM_PAGES * perPage;
    init(&r);
    errorCode=GL_INVALID_ENUM;
    for(unsigned i=0;i<totalChunks;i++) {
        memset(data,i+1,sizeof(data));
        GDStreamUpload upload=GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,sizeof(data),data);
        size_t offset=upload.offset;
        assert(upload.buffer==bound);
        assert(offset==i*sizeof(data)&&bound==8 && r.bufferIds[1]==7);
        assert(!memcmp(memory+offset,data,sizeof(data)));
    }
    assert(r.apiError==GL_INVALID_ENUM&&stores==1&&maps==1&&fences==GD_STREAM_PAGES-1&&!writes);
    /* A full, busy ring must not overwrite any in-flight page or block. */
    memset(data,99,sizeof(data));
    assert(!GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,sizeof(data),data).offset);
    assert(r.bufferIds[1]==7&&writes==1&&fences==GD_STREAM_PAGES&&waits==1&&memory[0]==1);
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,31,data).buffer==7);
    assert(writes==2&&fences==GD_STREAM_PAGES&&memory[0]==1);
    ready=true;
    assert(!GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,31,data).offset);
    assert(bound==8 && r.bufferIds[1]==7&&memory[0]==99&&syncDeletes==1);
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,17,data).offset==32);
    /* Oversized fallback must preserve the live immutable store. */
    static unsigned char large[GD_STREAM_PAGE_BYTES / 2 + 4096];
    assert(!GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,sizeof(large),large).offset);
    assert(r.bufferIds[1]==7&&writes==3);
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).offset==64&&bound==8 && r.bufferIds[1]==7);
    GLRenderer_destroyPersistentStreams(&r);
    assert(r.bufferIds[1]==7&&deletes==1&&unmaps==1&&syncDeletes==GD_STREAM_PAGES);
    /* Unsupported extension never allocates an immutable store. */
    init(&r);r.host.bufferStorage=NULL;
    assert(!GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).offset&&r.bufferIds[1]==7&&stores==1);
    GLRenderer_destroyPersistentStreams(&r);
    /* Failed map permanently disables this slot, not the other slots. */
    init(&r);failMap=true;
    assert(!GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).offset&&r.bufferIds[1]==7);
    assert(r.persistent[1].disabled&&r.profile.persistentFailures==1&&deletes==2);
    unsigned before=stores;
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).buffer==7&&stores==before);
    GLRenderer_destroyPersistentStreams(&r);failMap=false;
    /* A failed fence or wait must never authorize a page reuse. */
    init(&r);failFence=true;
    for(unsigned i=0;i<perPage;i++)GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,sizeof(data),data);
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).buffer==7&&r.bufferIds[1]==7&&r.persistent[1].disabled);
    GLRenderer_destroyPersistentStreams(&r);failFence=false;
    init(&r);failWait=true;
    for(unsigned i=0;i<totalChunks;i++)GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,sizeof(data),data);
    assert(GLRenderer_stream(&r,GL_ARRAY_BUFFER,1,16,data).buffer==7&&r.bufferIds[1]==7&&r.persistent[1].disabled);
    GLRenderer_destroyPersistentStreams(&r);
    return 0;
}
