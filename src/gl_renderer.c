#include "gladio.h"
#include "gl_renderer.h"
#include "shader_material.h"
#include "gl_context.h"
#include "arb_program.h"
#include <stdio.h>

/* Diagnostic only: write the profile report to a file the tester can open. */
static FILE* diag_file(void) {
    static FILE* f; static bool tried;
    if (tried) return f;
    tried = true;
    const char* pre = getenv("WINEPREFIX");
    if (pre && *pre) {
        char path[512];
        snprintf(path, sizeof(path), "%s/drive_c/gladio_profile.txt", pre);
        f = fopen(path, "a");
    }
    if (!f) f = fopen("/sdcard/gladio_profile.txt", "a");
    if (!f) f = fopen("gladio_profile.txt", "a");
    return f;
}
#define PLOG(...) do { println(__VA_ARGS__); FILE* df = diag_file(); if (df) { fprintf(df, __VA_ARGS__); fputc('\n', df); fflush(df); } } while (0)

_Thread_local GLRenderer* currentRenderer = NULL;
unsigned gd_diagUseProgram, gd_diagUniforms, gd_diagUniformResets;

static void initRaster(GLRenderer* renderer) {
    if (renderer->raster) return;
    GLRaster* raster = calloc(1, sizeof(GLRaster));

    const float position[] = {0.0f, 0.0f, 0.0f, 1.0f};
    memcpy(raster->position, position, sizeof(position));

    raster->pixelZoom[0] = 1.0f;
    raster->pixelZoom[1] = 1.0f;

    glGenTextures(1, &raster->textureId);
    glBindTexture(GL_TEXTURE_2D, raster->textureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLTexture* texture = GLTexture_getBound(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture ? texture->id : 0);

    renderer->raster = raster;
}

static void initMaterials(GLRenderer* renderer) {
    if (renderer->materials) return;
    GLMaterial* materials = calloc(2, sizeof(GLMaterial));

    const float ambient[] = {0.2f, 0.2f, 0.2f};
    const float diffuse[] = {0.8f, 0.8f, 0.8f};

    memcpy(materials[0].ambient, ambient, sizeof(ambient));
    memcpy(materials[0].diffuse, diffuse, sizeof(diffuse));
    memcpy(materials[1].ambient, ambient, sizeof(ambient));
    memcpy(materials[1].diffuse, diffuse, sizeof(diffuse));
    materials[0].alpha = materials[1].alpha = 1.0f;

    for(int i=0;i<2;i++) {
        materials[i].ambient[3]=materials[i].diffuse[3]=materials[i].emission[3]=materials[i].specularAlpha=1.0f;
    }
    renderer->materials = materials;
}

// GL defaults: ambient is 0 for every light, diffuse and specular are 1 only for GL_LIGHT0
static void initLight(GLLight* light, int index) {
    const float ambient[] = {0.0f, 0.0f, 0.0f};
    const float diffuse[] = {1.0f, 1.0f, 1.0f};
    const float black[] = {0.0f, 0.0f, 0.0f};
    const float position[] = {0.0f, 0.0f, 1.0f, 0.0f};
    const float attenuation[] = {1.0f, 0.0f, 0.0f};
    const float spotDirection[] = {0.0f, 0.0f, -1.0f};

    memcpy(light->ambient, ambient, sizeof(ambient));
    memcpy(light->diffuse, index == 0 ? diffuse : black, sizeof(diffuse));
    memcpy(light->specular, index == 0 ? diffuse : black, sizeof(diffuse));
    memcpy(light->position, position, sizeof(position));
    memcpy(light->attenuation, attenuation, sizeof(attenuation));
    memcpy(light->spotDirection, spotDirection, sizeof(spotDirection));
    light->ambient[3]=light->diffuse[3]=light->specular[3]=1.0f;
    light->spotCutoffExponent[0] = TO_RADIANS(180);
}

void GLRenderer_initOnEGLContext(GLRenderer* renderer) {
    const float color[] = {1.0f, 1.0f, 1.0f, 1.0f};
    const float normal[] = {0.0f, 0.0f, 1.0f};
    const float texCoord[] = {0.0f, 0.0f, 0.0f, 1.0f};
    const float lightModelAmbient[] = {0.2f, 0.2f, 0.2f, 1.0f};

    memcpy(renderer->state.color, color, sizeof(color));
    memcpy(renderer->state.normal, normal, sizeof(normal));
    renderer->state.secondaryColor[3] = 1.0f;
    renderer->state.fogCoordSource = GL_FRAGMENT_DEPTH;
    memcpy(renderer->state.lightModelAmbient, lightModelAmbient, sizeof(lightModelAmbient));

    for (int i = 0; i < MAX_TEXTURES; i++) {
        memcpy(renderer->state.texCoords[i], texCoord, sizeof(texCoord));

        renderer->state.texEnv[i].combineRGBA[1]=GL_MODULATE;
        const GLint sources[]={GL_TEXTURE,GL_PREVIOUS,GL_TEXTURE,GL_PREVIOUS};
        const GLint operands[]={GL_SRC_COLOR,GL_SRC_COLOR,GL_SRC_ALPHA,GL_SRC_ALPHA};
        const GLint sources2[]={GL_CONSTANT,GL_CONSTANT};
        const GLint operands2[]={GL_SRC_ALPHA,GL_SRC_ALPHA};
        memcpy(renderer->state.texEnv[i].sourceRGBA,sources,sizeof(sources));
        memcpy(renderer->state.texEnv[i].operandRGBA,operands,sizeof(operands));
        memcpy(renderer->state.texEnv[i].sourceRGBA2,sources2,sizeof(sources2));
        memcpy(renderer->state.texEnv[i].operandRGBA2,operands2,sizeof(operands2));
        GLfloat param = GL_MODULATE;
        GLfloat scale = 1.0f;
        renderer->clientState.activeTexture = i;
        GLRenderer_setTexEnvParams(renderer, GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &param);
        GLRenderer_setTexEnvParams(renderer, GL_TEXTURE_ENV, GL_COMBINE_RGB, &param);
        GLRenderer_setTexEnvParams(renderer, GL_TEXTURE_ENV, GL_RGB_SCALE, &scale);
        GLRenderer_setTexEnvParams(renderer, GL_TEXTURE_ENV, GL_ALPHA_SCALE, &scale);
    }
    renderer->clientState.activeTexture = 0;
    renderer->state.polygonMode = GL_FILL;

    renderer->state.point.size = 1.0f;
    renderer->state.point.sizeMin = 0.0f;
    renderer->state.point.sizeMax = 1.0f;
    renderer->state.point.fadeThresholdSize = 1.0f;
    renderer->state.point.spriteCoordOrigin = GL_UPPER_LEFT;
    const float distanceAttenuation[] = {1.0f, 0.0f, 0.0f};
    memcpy(renderer->state.point.distanceAttenuation, distanceAttenuation, sizeof(distanceAttenuation));

    renderer->state.fog.mode = GL_EXP;
    renderer->state.fog.end = 1.0f;
    renderer->state.fog.density = 1.0f;

    renderer->state.alphaTest.func = GL_ALWAYS;
    renderer->state.alphaTest.ref = 0.0f;

    renderer->state.colorMaterial.face = GL_FRONT_AND_BACK;
    renderer->state.colorMaterial.mode = GL_AMBIENT_AND_DIFFUSE;

    renderer->state.shadeModel = GL_SMOOTH;
    renderer->state.clampReadColor = GL_FIXED_ONLY;

    for (int i = 0; i < MAX_LIGHTS; i++) initLight(&renderer->lights[i], i);
    for(unsigned unit=0;unit<MAX_TEXTURES;unit++)for(unsigned c=0;c<4;c++) {
        renderer->state.texGen[unit].mode[c]=GL_EYE_LINEAR;
        renderer->state.texGen[unit].objectPlane[c*4+c]=c<2;
        renderer->state.texGen[unit].eyePlane[c*4+c]=c<2;
    }
    // the default material applies even if the program never calls glMaterial
    initMaterials(renderer);

    glGenBuffers(ARRAY_SIZE(renderer->bufferIds), renderer->bufferIds);
    const char* stream=getenv("GLADIO_LEGACY_STREAM");
    renderer->streamDisabled=!stream||strcmp(stream,"1")!=0;
    const char* batch = getenv("GLADIO_BATCH_SMALL");
    renderer->batchSmallUploads = !batch || strcmp(batch, "0") != 0;
    const char* persistent = getenv("GLADIO_PERSISTENT_STREAM");
    renderer->persistentStreams = renderer->streamDisabled &&
        (!persistent || strcmp(persistent, "0") != 0);
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&renderer->textureUnitCount);
    renderer->textureUnitCount=MIN(renderer->textureUnitCount,MAX_TEXTURE_BINDINGS);
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS,&renderer->fragmentTextureUnits);
    const char* profile=getenv("GLADIO_PROFILE");
    renderer->profile.enabled=profile&&strcmp(profile,"1")==0;
    if(renderer->profile.enabled)PLOG("GladioDiag profile on for the first 10 seconds");
    if (renderer->profile.enabled) {
        const char* upload = "append";
        if (renderer->streamDisabled)
            upload = renderer->batchSmallUploads ? "batched-small+payload-orphan" : "payload-orphan";
        println("GladioContext path=stream-v43 upload=%s gles=%s gpu=%s", upload,
                glGetString(GL_VERSION), glGetString(GL_RENDERER));
    }

    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);

    renderer->queriesStartTime = nanoTime();
}

/* Private streams are append-only until orphaned. Never overwrite GPU ranges. */
#define MALI_STREAM_RING_BYTES (2u * 1024u * 1024u)

static size_t reserve_stream(GLRenderer *r, GLenum target, unsigned slot, size_t bytes) {
    glBindBuffer(target, r->bufferIds[slot]);
    size_t offset = (r->streamOffset[slot] + 15u) & ~(size_t)15u;
    size_t capacity = r->streamCapacity[slot];

    if (bytes > MALI_STREAM_RING_BYTES) {
        glBufferData(target, bytes, NULL, GL_STREAM_DRAW);
        r->streamCapacity[slot] = r->streamOffset[slot] = 0;
        if (r->profile.enabled) ++r->profile.orphans;
        return 0;
    }

    if (capacity < bytes || offset > capacity || bytes > capacity - offset) {
        /* Grow the ring only as far as this slot actually needs: TBDR phones
           have little RAM, so a 2 MB store per attribute slot is wasteful. */
        size_t next = capacity ? capacity : 64u * 1024u;
        while (next < offset + bytes)
            next *= 2;
        if (next > MALI_STREAM_RING_BYTES)
            next = MALI_STREAM_RING_BYTES;
        capacity = next;
        glBufferData(target, capacity, NULL, GL_STREAM_DRAW);
        if (r->profile.enabled) ++r->profile.orphans;
        r->streamCapacity[slot] = capacity;
        offset = 0;
    }

    r->streamOffset[slot] = offset + bytes;
    return offset;
}
static void persistent_fail(GLRenderer* r, GDPersistentStream* s) {
    s->disabled = true;
    if (r->profile.enabled) ++r->profile.persistentFailures;
}

static unsigned char* persistent_reserve_bound(GLRenderer* r, GLenum target, unsigned slot,
                                               size_t bytes, GDStreamUpload* result,
                                               GLuint* boundBuffer) {
    GDPersistentStream* s = &r->persistent[slot];
    if (!r->persistentStreams || !r->host.bufferStorage || s->disabled ||
        !bytes || bytes > GD_STREAM_PAGE_BYTES / 2)
        return NULL;
    if (!s->name) {
        /* Preserve an application error before probing an optional path. */
        GLenum prior = glGetError();
        if (prior && !r->apiError) r->apiError = prior;
        glGenBuffers(1, &s->name);
        if (!s->name) {
            (void)glGetError();
            persistent_fail(r, s);
            return NULL;
        }
        glBindBuffer(target, s->name);
        if (boundBuffer) *boundBuffer = s->name;
        const GLbitfield flags = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT_EXT |
                                 GL_MAP_COHERENT_BIT_EXT;
        const size_t capacity = GD_STREAM_PAGES * GD_STREAM_PAGE_BYTES;
        r->host.bufferStorage(target, capacity, NULL, flags);
        GLenum err = glGetError();
        if (!err) {
            s->map = glMapBufferRange(target, 0, capacity, flags);
            err = glGetError();
        }
        if (err || !s->map) {
            if (s->map) glUnmapBuffer(target);
            glDeleteBuffers(1, &s->name);
            s->name = 0;
            s->map = NULL;
            if (boundBuffer) *boundBuffer = UINT32_MAX;
            persistent_fail(r, s);
            return NULL;
        }
        s->kickOffset = GD_STREAM_KICK_BYTES;
        s->frameKicks = 0;
        if (r->profile.enabled) ++r->profile.persistentStores;
    }
    size_t offset = (s->offset + 15u) & ~(size_t)15u;
    if (s->sealed || offset > GD_STREAM_PAGE_BYTES - bytes) {
        /* All prior calls for this slot have already submitted their draws.
         * Seal once; an unsignalled next page falls back without blocking.
         * No range of the current store is overwritten before its fence. */
        if (!s->sealed) {
            s->fences[s->page] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
            if (!s->fences[s->page]) {
                (void)glGetError();
                persistent_fail(r, s);
                return NULL;
            }
            s->sealed = true;
        }
        unsigned next = (s->page + 1) % GD_STREAM_PAGES;
        if (s->fences[next]) {
            GLenum status = glClientWaitSync(s->fences[next], 0, 0);
            if (status == GL_TIMEOUT_EXPIRED) {
                if (r->profile.enabled) ++r->profile.persistentBusy;
                return NULL;
            }
            if (status != GL_ALREADY_SIGNALED && status != GL_CONDITION_SATISFIED) {
                (void)glGetError();
                persistent_fail(r, s);
                return NULL;
            }
            glDeleteSync(s->fences[next]);
            s->fences[next] = NULL;
        }
        s->page = next;
        s->offset = offset = 0;
        s->kickOffset = GD_STREAM_KICK_BYTES;
        s->sealed = false;
        if (r->profile.enabled) ++r->profile.persistentPages;
    }
    const size_t absolute = s->page * (size_t)GD_STREAM_PAGE_BYTES + offset;
    s->offset = offset + bytes;
    static int streamKickMode = -1;
    if (__builtin_expect(streamKickMode < 0, 0)) {
        const char* env = getenv("GLADIO_STREAM_KICK");
        if (!env || !*env || strcmp(env, "auto") == 0)
            streamKickMode = 2;
        else
            streamKickMode = (strcmp(env, "1") == 0) ? 1 : 0;
    }
    bool streamKickEnabled = streamKickMode == 1 || (streamKickMode == 2 && r->streamKickFrames > 0);
    if (streamKickEnabled && offset > 0 && s->frameKicks < GD_STREAM_MAX_FRAME_KICKS &&
        s->kickOffset && s->offset >= s->kickOffset) {
        /* Mid-frame kick for TBDR GPUs (e.g. Adreno) on games that call
         * glFinish() per frame; auto-enabled only while glFinish() is active
         * so heavy streaming games without glFinish() keep intact passes. */
        glFlush();
        ++s->frameKicks;
        s->kickOffset = ((s->offset / GD_STREAM_KICK_BYTES) + 1u) * GD_STREAM_KICK_BYTES;
    }
    if (!boundBuffer || *boundBuffer != s->name) {
        glBindBuffer(target, s->name);
        if (boundBuffer) *boundBuffer = s->name;
    }
    *result = (GDStreamUpload){s->name, absolute};
    if (r->profile.enabled) ++r->profile.persistentUploads;
    return s->map + absolute;
}

void GLRenderer_resetStreamKicks(GLRenderer* r) {
    if (!r) return;
    if (r->streamKickFrames > 0)
        --r->streamKickFrames;
    for (unsigned i = 0; i < ARRAY_SIZE(r->persistent); ++i) {
        GDPersistentStream* s = &r->persistent[i];
        s->frameKicks = 0;
        s->kickOffset = s->offset + GD_STREAM_KICK_BYTES;
    }
}

static bool persistent_upload_bound(GLRenderer* r, GLenum target, unsigned slot,
                                    size_t bytes, const void* data, GDStreamUpload* result,
                                    GLuint* boundBuffer) {
    if (!data) return false;
    unsigned char* dst = persistent_reserve_bound(r, target, slot, bytes, result, boundBuffer);
    if (!dst) return false;
    /* Coherent persistent mappings make CPU writes visible to subsequently
     * issued GL commands without a per-draw map, unmap or flush. */
    memcpy(dst, data, bytes);
    return true;
}

static bool persistent_upload(GLRenderer* r, GLenum target, unsigned slot,
                              size_t bytes, const void* data, GDStreamUpload* result) {
    return persistent_upload_bound(r, target, slot, bytes, data, result, NULL);
}

void GLRenderer_destroyPersistentStreams(GLRenderer* r) {
    for (unsigned i = 0; i < ARRAY_SIZE(r->persistent); ++i) {
        GDPersistentStream* s = &r->persistent[i];
        if (s->name) {
            for (unsigned page = 0; page < GD_STREAM_PAGES; ++page)
                if (s->fences[page]) glDeleteSync(s->fences[page]);
            if (s->map) {
                glBindBuffer(GL_COPY_WRITE_BUFFER, s->name);
                glUnmapBuffer(GL_COPY_WRITE_BUFFER);
            }
            glDeleteBuffers(1, &s->name);
        }
        memset(s, 0, sizeof(*s));
    }
}

static void upload_ring_data(GLRenderer* r, GLenum target, size_t offset, size_t bytes, const void* data) {
    if (!bytes || !data) return;
    glBufferSubData(target, (GLintptr)offset, (GLsizeiptr)bytes, data);
}

static GDStreamUpload stream_array_bound(GLRenderer* r, unsigned fallbackSlot, size_t bytes,
                                         const void* data, GLuint* boundArray) {
    uint64_t start = gd_profile_start(&r->profile);
    GDStreamUpload upload;
    if (persistent_upload_bound(r, GL_ARRAY_BUFFER, 1, bytes, data, &upload, boundArray)) {
        gd_profile_end(&r->profile, GD_STREAM, start, bytes);
        return upload;
    }
    size_t offset = reserve_stream(r, GL_ARRAY_BUFFER, fallbackSlot, bytes);
    upload_ring_data(r, GL_ARRAY_BUFFER, offset, bytes, data);
    if (boundArray) *boundArray = r->bufferIds[fallbackSlot];
    gd_profile_end(&r->profile, GD_STREAM, start, bytes);
    return (GDStreamUpload){r->bufferIds[fallbackSlot], offset};
}

GDStreamUpload GLRenderer_stream(GLRenderer *r, GLenum target, unsigned slot, size_t bytes, const void *data) {
    uint64_t start = gd_profile_start(&r->profile);
    GDStreamUpload upload;
    if (persistent_upload(r, target, slot, bytes, data, &upload)) {
        gd_profile_end(&r->profile, GD_STREAM, start, bytes);
        return upload;
    }
    size_t offset = reserve_stream(r, target, slot, bytes);
    upload_ring_data(r, target, offset, bytes, data);
    gd_profile_end(&r->profile, GD_STREAM, start, bytes);
    return (GDStreamUpload){r->bufferIds[slot], offset};
}
void GLRenderer_bindProgram(GLRenderer *r, GLuint program) {
    if (!r->programApplied || r->appliedProgram != program) {
        ++gd_diagUseProgram;
        glUseProgram(program);
        r->appliedProgram = program;
        r->programApplied = true;
        r->fastConstantMask = 0;
    }
}
void GLRenderer_profileError(GLRenderer *r, const char *stage) {
    if (!r->profile.enabled || r->apiError)
        return;
    uint64_t start = gd_profile_start(&r->profile);
    GLenum error = glGetError();
    gd_profile_end(&r->profile, GD_DIAGNOSTIC, start, 0);
    if (error) {
        if (!r->apiError)
            r->apiError = error;
        if (r->profile.driverErrors++ < 8)
            println("GladioDriverError stage=%s error=0x%x", stage, error);
    }
}
void GLRenderer_profileReport(GLRenderer *r) {
    GDRenderProfile *p = &r->profile;
    if (!p->enabled)
        return;
    const char *names[] = {"fast", "fallback", "modern", "immediate", "stream", "upload", "compile", "link", "finish", "framebuffer_bind", "framebuffer_blit", "readback", "index_scan", "diagnostic", "select", "setup", "attrib", "draw"};
    for (unsigned i = 0; i < GD_METRICS; i++) {
        GDMetric *m = &p->metric[i];
        if (!m->calls)
            continue;
        PLOG("GladioCost kind=%s calls=%llu total_ms=%.3f max_ms=%.3f over_1ms=%llu bytes=%llu", names[i],
                (unsigned long long)m->calls, m->ns / 1e6, m->maximum / 1e6, (unsigned long long)m->stalls,
                (unsigned long long)m->bytes);
    }
    PLOG("GladioFallback program=%llu pipeline=%llu points=%llu layout=%llu indices=%llu bounds=%llu "
            "material=%llu instance=%llu orphans=%llu errors=%llu",
            (unsigned long long)p->reject[0], (unsigned long long)p->reject[1],
            (unsigned long long)p->reject[2], (unsigned long long)p->reject[3],
            (unsigned long long)p->reject[4], (unsigned long long)p->reject[5],
            (unsigned long long)p->reject[6], (unsigned long long)p->reject[7],
            (unsigned long long)p->orphans, (unsigned long long)p->driverErrors);
    if (p->reject[GD_LAYOUT])
        PLOG("GladioLayout flat=%llu idx_quad=%llu mode=%llu nopos=%llu rect=%llu format=%llu",
                (unsigned long long)p->layoutReject[GD_LAYOUT_FLAT],
                (unsigned long long)p->layoutReject[GD_LAYOUT_INDEXED_QUADS],
                (unsigned long long)p->layoutReject[GD_LAYOUT_MODE],
                (unsigned long long)p->layoutReject[GD_LAYOUT_NO_POS],
                (unsigned long long)p->layoutReject[GD_LAYOUT_RECT],
                (unsigned long long)p->layoutReject[GD_LAYOUT_FORMAT]);
    if (r->persistentStreams)
        PLOG("GladioStream persistent_uploads=%llu stores=%llu pages=%llu busy=%llu failures=%llu",
                (unsigned long long)p->persistentUploads, (unsigned long long)p->persistentStores,
                (unsigned long long)p->persistentPages, (unsigned long long)p->persistentBusy,
                (unsigned long long)p->persistentFailures);
    if(p->dsaOps || p->dsaRestores)
        PLOG("GladioDSA named_ops=%llu binding_restores=%llu reused_selections=%llu",
                (unsigned long long)p->dsaOps,(unsigned long long)p->dsaRestores,(unsigned long long)p->dsaReused);
    PLOG("GladioDiagCounts use_program=%llu uniforms=%llu uniform_resets=%llu",
         (unsigned long long)gd_diagUseProgram, (unsigned long long)gd_diagUniforms,
         (unsigned long long)gd_diagUniformResets);
    gd_diagUseProgram = gd_diagUniforms = gd_diagUniformResets = 0;
    PLOG("GladioState fb=%u/%u disp=%u clip=%d size=%dx%d vp=%d:%d,%d,%d,%d sc=%d:%d,%d,%d,%d",
         r->clientState.framebuffer[1], r->clientState.framebuffer[2], r->displayBuffer, r->clipHeight,
         r->displaySize[0], r->displaySize[1], r->vpKnown, r->vpCache[0], r->vpCache[1], r->vpCache[2], r->vpCache[3],
         r->scissorKnown, r->scissorCache[0], r->scissorCache[1], r->scissorCache[2], r->scissorCache[3]);
    PLOG("GladioState2 depth=%d:%d/%d func=0x%x/%d range=%d:%.2f,%.2f cmask=%d:%d%d%d%d",
         r->capabilitiesKnown, r->capabilitiesEnabled, r->depthMaskKnown, r->depthMask,
         r->depthFuncCache, r->depthFuncKnown, r->depthRangeKnown, r->depthRangeCache[0],
         r->depthRangeCache[1], r->colorMaskKnown, r->colorMaskCache[0], r->colorMaskCache[1],
         r->colorMaskCache[2], r->colorMaskCache[3]);
    PLOG("GladioState3 clear=%d:%.2f,%.2f,%.2f,%.2f cdepth=%d:%.3f blend=%d:%d scis=%d:%d",
         r->clearColorKnown, r->clearColorCache[0], r->clearColorCache[1], r->clearColorCache[2],
         r->clearColorCache[3], r->clearDepthKnown, r->clearDepthCache, r->blendEnabledKnown,
         r->blendEnabled, r->scissorTestKnown, r->scissorTest);
    PLOG("GladioState4 caps=0x%x/0x%x mtx=%u stacks=%d,%d,%d light=%d alpha=%d fog=%d vao=%d/%d prog=%d:%u",
         r->capabilitiesKnown, r->capabilitiesEnabled, r->matrixIndex, r->matrixStack[0].count,
         r->matrixStack[1].count, r->matrixStack[2].count, r->state.lighting, r->state.alphaTest.enabled,
         r->state.fog.enabled, r->legacyFastVAO, r->legacyFastBound, r->programApplied, r->appliedProgram);
    memset(p, 0, sizeof(*p));
    static unsigned reportCount;
    const char* profileEnv = getenv("GLADIO_PROFILE");
    if ((profileEnv && strcmp(profileEnv, "1") == 0) || ++reportCount < 5) {
        p->enabled = true;
    } else {
        p->enabled = false;
        PLOG("GladioDiag profile off");
    }
}

static void bindVertexBuffer(GLRenderer* renderer, GLuint bufferId, GLint location, int itemSize, int size, const void* data, GLuint* boundArray) {
    unsigned slot=0;
    while(slot<ARRAY_SIZE(renderer->bufferIds)&&renderer->bufferIds[slot]!=bufferId)++slot;
    if(slot==ARRAY_SIZE(renderer->bufferIds))return;
    GDStreamUpload upload=stream_array_bound(renderer,slot,size,data,boundArray);
    GLRenderer_enableVertexAttribute(renderer, location);
    glVertexAttribPointer(location, itemSize, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)upload.offset);
}

static void normalizeTexCoords(GLTexture* texture, ArrayBuffer* texCoords) {
    float* vectors = (float*)texCoords->buffer;
    float invWidth = 1.0f / texture->width;
    float invHeight = 1.0f / texture->height;
    for (int i = 0, count = texCoords->size / sizeof(float); i < count; i += 4) {
        vectors[i+0] *= invWidth;
        vectors[i+1] *= invHeight;
    }
}

static void updateVertexBuffers(GLRenderer* renderer, int* attribLocations) {
    Geometry* geometry = &renderer->geometry;
    GLuint boundArray = UINT32_MAX;

    if (renderer->persistentStreams && !renderer->persistent[1].disabled) {
        size_t total = 0;
        size_t offPos = 0, offCol = 0, offNorm = 0, offSec = 0, offFog = 0, offIdx = 0;
        size_t offTex[MAX_TEXTURES] = {0};
        bool usePos = attribLocations[POSITION_ARRAY_INDEX] != -1 && geometry->vertices.size > 0;
        bool useCol = attribLocations[COLOR_ARRAY_INDEX] != -1 && geometry->colors.size > 0;
        bool useNorm = attribLocations[NORMAL_ARRAY_INDEX] != -1 && geometry->normals.size > 0;
        GLint secondary = attribLocations[SECONDARY_COLOR_ARRAY_INDEX];
        GLint fog = attribLocations[FOG_COORD_ARRAY_INDEX];
        bool useSec = secondary != -1 && geometry->secondaryColors.size > 0;
        bool useFog = fog != -1 && geometry->fogCoords.size > 0;
        bool useTex[MAX_TEXTURES] = {false};

        if (usePos) { offPos = total; total = (total + geometry->vertices.size + 15u) & ~(size_t)15u; }
        if (useCol) { offCol = total; total = (total + geometry->colors.size + 15u) & ~(size_t)15u; }
        if (useNorm) { offNorm = total; total = (total + geometry->normals.size + 15u) & ~(size_t)15u; }
        if (useSec) { offSec = total; total = (total + geometry->secondaryColors.size + 15u) & ~(size_t)15u; }
        if (useFog) { offFog = total; total = (total + geometry->fogCoords.size + 15u) & ~(size_t)15u; }
        for (int i = 0, j = TEXCOORD_ARRAY_INDEX; i < MAX_TEXTURES; i++, j++) {
            if (attribLocations[j] != -1 && geometry->texCoords[i].size > 0) {
                GLTexture* texture = renderer->clientState.texture[i][indexOfGLTarget(GL_TEXTURE_2D)];
                if (texture && texture->normalizeCoords) normalizeTexCoords(texture, &geometry->texCoords[i]);
                useTex[i] = true;
                offTex[i] = total;
                total = (total + geometry->texCoords[i].size + 15u) & ~(size_t)15u;
            }
        }
        offIdx = total;
        total += geometry->indices.size;

        if (total > 0 && total <= MALI_STREAM_RING_BYTES / 2) {
            if (renderer->immediateStateDirty && renderer->immediateBoundBuffer)
                boundArray = renderer->immediateBoundBuffer;
            uint64_t streamStart = gd_profile_start(&renderer->profile);
            GDStreamUpload upload = {0, 0};
            unsigned char* dst = persistent_reserve_bound(renderer, GL_ARRAY_BUFFER, 1, total, &upload, &boundArray);
            bool directMap = (dst != NULL);
            if (!directMap) {
                if (renderer->vertexScratchSize < total) {
                    void* next = realloc(renderer->vertexScratch, total);
                    if (next) {
                        renderer->vertexScratch = next;
                        renderer->vertexScratchSize = total;
                    }
                }
                if (renderer->vertexScratchSize >= total)
                    dst = renderer->vertexScratch;
            }
            if (dst) {
                if (usePos) memcpy(dst + offPos, geometry->vertices.buffer, geometry->vertices.size);
                if (useCol) memcpy(dst + offCol, geometry->colors.buffer, geometry->colors.size);
                if (useNorm) memcpy(dst + offNorm, geometry->normals.buffer, geometry->normals.size);
                if (useSec) memcpy(dst + offSec, geometry->secondaryColors.buffer, geometry->secondaryColors.size);
                if (useFog) memcpy(dst + offFog, geometry->fogCoords.buffer, geometry->fogCoords.size);
                for (int i = 0; i < MAX_TEXTURES; i++) {
                    if (useTex[i]) memcpy(dst + offTex[i], geometry->texCoords[i].buffer, geometry->texCoords[i].size);
                }
                if (geometry->indices.size > 0) memcpy(dst + offIdx, geometry->indices.buffer, geometry->indices.size);

                if (directMap) {
                    gd_profile_end(&renderer->profile, GD_STREAM, streamStart, total);
                } else {
                    upload = stream_array_bound(renderer, 1, total, dst, &boundArray);
                }
                if (!renderer->immediateStateDirty || renderer->immediateBoundBuffer != upload.buffer) {
                    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, upload.buffer);
                }
                renderer->immediateBoundBuffer = upload.buffer;
                renderer->immediateIndexOffset = upload.offset + offIdx;

                if (usePos) {
                    GLRenderer_enableVertexAttribute(renderer, attribLocations[POSITION_ARRAY_INDEX]);
                    glVertexAttribPointer(attribLocations[POSITION_ARRAY_INDEX], 4, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offPos));
                }
                if (attribLocations[COLOR_ARRAY_INDEX] != -1) {
                    if (useCol) {
                        GLRenderer_enableVertexAttribute(renderer, attribLocations[COLOR_ARRAY_INDEX]);
                        glVertexAttribPointer(attribLocations[COLOR_ARRAY_INDEX], 4, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offCol));
                    } else {
                        GLRenderer_disableVertexAttribute(renderer, attribLocations[COLOR_ARRAY_INDEX]);
                        glVertexAttrib4fv(attribLocations[COLOR_ARRAY_INDEX], renderer->state.color);
                    }
                }
                if (attribLocations[NORMAL_ARRAY_INDEX] != -1) {
                    if (useNorm) {
                        GLRenderer_enableVertexAttribute(renderer, attribLocations[NORMAL_ARRAY_INDEX]);
                        glVertexAttribPointer(attribLocations[NORMAL_ARRAY_INDEX], 3, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offNorm));
                    } else {
                        GLRenderer_disableVertexAttribute(renderer, attribLocations[NORMAL_ARRAY_INDEX]);
                        glVertexAttrib3fv(attribLocations[NORMAL_ARRAY_INDEX], renderer->state.normal);
                    }
                }
                if (secondary != -1) {
                    if (useSec) {
                        GLRenderer_enableVertexAttribute(renderer, secondary);
                        glVertexAttribPointer(secondary, 4, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offSec));
                    } else {
                        GLRenderer_disableVertexAttribute(renderer, secondary);
                        glVertexAttrib4fv(secondary, renderer->state.secondaryColor);
                    }
                }
                if (fog != -1) {
                    if (useFog) {
                        GLRenderer_enableVertexAttribute(renderer, fog);
                        glVertexAttribPointer(fog, 1, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offFog));
                    } else {
                        GLRenderer_disableVertexAttribute(renderer, fog);
                        glVertexAttrib4f(fog, renderer->state.fogCoord, 0, 0, 1);
                    }
                }
                for (int i = 0, j = TEXCOORD_ARRAY_INDEX; i < MAX_TEXTURES; i++, j++) {
                    if (useTex[i]) {
                        GLRenderer_enableVertexAttribute(renderer, attribLocations[j]);
                        glVertexAttribPointer(attribLocations[j], 4, GL_FLOAT, GL_FALSE, 0, (void*)(uintptr_t)(upload.offset + offTex[i]));
                    } else if (attribLocations[j] != -1) {
                        GLRenderer_disableVertexAttribute(renderer, attribLocations[j]);
                        float texCoord[4];
                        memcpy(texCoord, renderer->state.texCoords[i], sizeof(texCoord));
                        GLTexture* texture = renderer->clientState.texture[i][indexOfGLTarget(GL_TEXTURE_2D)];
                        if (texture && texture->normalizeCoords && texture->width > 0 && texture->height > 0) {
                            texCoord[0] /= texture->width;
                            texCoord[1] /= texture->height;
                        }
                        glVertexAttrib4fv(attribLocations[j], texCoord);
                    }
                    geometry->texCoords[i].size = 0;
                }
                geometry->secondaryColors.size = geometry->fogCoords.size = 0;
                geometry->indices.size = 0;
                geometry->vertices.size = 0;
                geometry->colors.size = 0;
                geometry->normals.size = 0;
                renderer->batchAttribMask = 0;
                return;
            }
        }
    }

    renderer->immediateBoundBuffer = 0;
    renderer->immediateIndexOffset=GLRenderer_stream(renderer,GL_ELEMENT_ARRAY_BUFFER,0,geometry->indices.size,geometry->indices.buffer).offset;

    if (attribLocations[POSITION_ARRAY_INDEX] != -1) {
        bindVertexBuffer(renderer, renderer->bufferIds[1], attribLocations[POSITION_ARRAY_INDEX], 4, geometry->vertices.size, geometry->vertices.buffer, &boundArray);
    }

    if (attribLocations[COLOR_ARRAY_INDEX] != -1) {
        if (geometry->colors.size > 0) {
            bindVertexBuffer(renderer, renderer->bufferIds[2], attribLocations[COLOR_ARRAY_INDEX], 4, geometry->colors.size, geometry->colors.buffer, &boundArray);
        }
        else {
            GLRenderer_disableVertexAttribute(renderer, attribLocations[COLOR_ARRAY_INDEX]);
            glVertexAttrib4fv(attribLocations[COLOR_ARRAY_INDEX], renderer->state.color);
        }
    }

    if (attribLocations[NORMAL_ARRAY_INDEX] != -1) {
        if (geometry->normals.size > 0) {
            bindVertexBuffer(renderer, renderer->bufferIds[3], attribLocations[NORMAL_ARRAY_INDEX], 3, geometry->normals.size, geometry->normals.buffer, &boundArray);
        }
        else {
            // current normal for the whole batch (glNormal without a normal array)
            GLRenderer_disableVertexAttribute(renderer, attribLocations[NORMAL_ARRAY_INDEX]);
            glVertexAttrib3fv(attribLocations[NORMAL_ARRAY_INDEX], renderer->state.normal);
        }
    }

    GLint secondary = attribLocations[SECONDARY_COLOR_ARRAY_INDEX];
    GLint fog = attribLocations[FOG_COORD_ARRAY_INDEX];
    if (secondary != -1) {
        if (geometry->secondaryColors.size)
            bindVertexBuffer(renderer, renderer->bufferIds[SECONDARY_COLOR_ARRAY_INDEX+1], secondary, 4,
                             geometry->secondaryColors.size, geometry->secondaryColors.buffer, &boundArray);
        else {
            GLRenderer_disableVertexAttribute(renderer, secondary);
            glVertexAttrib4fv(secondary, renderer->state.secondaryColor);
        }
    }
    if (fog != -1) {
        if (geometry->fogCoords.size)
            bindVertexBuffer(renderer, renderer->bufferIds[FOG_COORD_ARRAY_INDEX+1], fog, 1,
                             geometry->fogCoords.size, geometry->fogCoords.buffer, &boundArray);
        else {
            GLRenderer_disableVertexAttribute(renderer, fog);
            glVertexAttrib4f(fog, renderer->state.fogCoord, 0, 0, 1);
        }
    }
    geometry->secondaryColors.size = geometry->fogCoords.size = 0;
    for (int i = 0, j = TEXCOORD_ARRAY_INDEX, k, count; i < MAX_TEXTURES; i++, j++) {
        if (attribLocations[j] != -1 && geometry->texCoords[i].size > 0) {
            GLTexture* texture = renderer->clientState.texture[i][indexOfGLTarget(GL_TEXTURE_2D)];
            if (texture && texture->normalizeCoords) normalizeTexCoords(texture, &geometry->texCoords[i]);
            bindVertexBuffer(renderer, renderer->bufferIds[j+1], attribLocations[j], 4, geometry->texCoords[i].size, geometry->texCoords[i].buffer, &boundArray);
        }
        else if (attribLocations[j] != -1) {
            // current texture coordinate for the whole batch (glTexCoord/glMultiTexCoord without an array)
            GLRenderer_disableVertexAttribute(renderer, attribLocations[j]);
            float texCoord[4];
            memcpy(texCoord, renderer->state.texCoords[i], sizeof(texCoord));
            GLTexture* texture = renderer->clientState.texture[i][indexOfGLTarget(GL_TEXTURE_2D)];
            if (texture && texture->normalizeCoords && texture->width > 0 && texture->height > 0) {
                texCoord[0] /= texture->width;
                texCoord[1] /= texture->height;
            }
            glVertexAttrib4fv(attribLocations[j], texCoord);
        }
        geometry->texCoords[i].size = 0;
    }

    geometry->indices.size = 0;
    geometry->vertices.size = 0;
    geometry->colors.size = 0;
    geometry->normals.size = 0;
    renderer->batchAttribMask = 0;
}

static GLenum parseDrawMode(GLenum drawMode, GLenum polygonMode) {
    if (polygonMode == GL_POINT) {
        drawMode = GL_POINTS;
    }
    else if (polygonMode == GL_LINE) {
        drawMode = GL_LINES;
    }
    if (drawMode == GL_QUADS ||
        drawMode == GL_QUAD_STRIP ||
        drawMode == GL_TRIANGLE_STRIP ||
        drawMode == GL_TRIANGLE_FAN ||
        drawMode == GL_POLYGON) {
        drawMode = GL_TRIANGLES;
    }
    return drawMode;
}

static void updatePointSmoothTexture(GLRenderer* renderer) {
    if (renderer->state.point.smooth && !renderer->state.point.sprite) {
        if (renderer->circleTexture == 0) {
            glGenTextures(1, &renderer->circleTexture);
            glBindTexture(GL_TEXTURE_2D, renderer->circleTexture);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

            const uint8_t white[] = {255, 255, 255, 255};
            uint8_t* pixels = drawSmoothCircle(64, 64, white);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            free(pixels);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        glBindTexture(GL_TEXTURE_2D, renderer->circleTexture);
    }
}

/* Only specialize complete, common stages. Rare/unknown formats and combine
   configurations retain the uniform interpreter. Mode changes get distinct keys. */
static uint8_t texture_variant(GLRenderer *r, unsigned unit) {
    if (!r->state.enabledTextures[unit])
        return 0;
    if(r->state.enabledTextures[unit]&getTexTargetFlag(GL_TEXTURE_CUBE_MAP))return 1;
    GLTexture *t = r->clientState.texture[unit][indexOfGLTarget(GL_TEXTURE_2D)];
    if (!t)
        return 1;
    GLenum f = t->originFormat, mode = r->state.texEnv[unit].mode;
    bool rgb = f == 3 || f == GL_RGB || f == GL_RGB8 || f == GL_SRGB8 || f == GL_RGB565 ||
               f == GL_LUMINANCE || f == GL_LUMINANCE8;
    bool rgba = f == 4 || f == GL_RGBA || f == GL_RGBA8 || f == GL_SRGB8_ALPHA8 || f == GL_RGBA4 ||
                f == GL_RGB5_A1 || f == GL_LUMINANCE_ALPHA || f == GL_LUMINANCE8_ALPHA8;
    bool alpha = f == GL_ALPHA || f == GL_ALPHA8;
    TexEnv *e = &r->state.texEnv[unit];
    if (mode == GL_COMBINE && e->combineRGBA[0] == GL_MODULATE && e->combineRGBA[1] == GL_MODULATE &&
        e->rgbaScale[0] == 1 && e->rgbaScale[1] == 1 && e->sourceRGBA[0] == GL_TEXTURE &&
        e->sourceRGBA[1] == GL_PREVIOUS && e->sourceRGBA[2] == GL_TEXTURE &&
        e->sourceRGBA[3] == GL_PREVIOUS && e->operandRGBA[0] == GL_SRC_COLOR &&
        e->operandRGBA[1] == GL_SRC_COLOR && e->operandRGBA[2] == GL_SRC_ALPHA &&
        e->operandRGBA[3] == GL_SRC_ALPHA)
        return 3;
    if (mode == GL_MODULATE)
        return rgb ? 2 : rgba ? 3 : alpha ? 9 : 1;
    if (mode == GL_REPLACE)
        return rgb ? 4 : rgba ? 5 : alpha ? 10 : 1;
    if (mode == GL_ADD)
        return rgb ? 6 : rgba ? 7 : alpha ? 9 : 1;
    if (mode == GL_DECAL)
        return rgb ? 4 : rgba ? 8 : 1;
    return 1;
}
static ShaderMaterial *setCurrentMaterial(GLRenderer *renderer, MaterialOptions *options) {
    options->cubeMask=0;
    if(!options->vertexProgram&&!options->fragmentProgram)
        for(unsigned i=0;i<options->numTextures;i++)
            if(renderer->state.enabledTextures[i]&getTexTargetFlag(GL_TEXTURE_CUBE_MAP))options->cubeMask|=1u<<i;
    for (unsigned i = 0; i < options->numTextures; i++)
        options->texEnvVariant[i] =
            (!options->vertexProgram && !options->fragmentProgram && options->transformVertex)
                ? texture_variant(renderer, i)
                : 1;
    /* ARB objects can be deleted and their addresses reused with new IDs.
       Keep their original ID-based map lookup; only fixed-function materials
       have the context lifetime required by this last-key shortcut. */
    bool fixed = !options->vertexProgram && !options->fragmentProgram;
    options->texgen=false;
    if(fixed && options->transformVertex)
        for(unsigned i=0;i<options->numTextures;i++)
            options->texgen |= renderer->state.enabledTextures[i] && renderer->state.texGen[i].enabled;
    ShaderMaterial *material = fixed ? renderer->lastMaterial : NULL;
    if (!material || !ShaderMaterial_matches(material, options)) {
        uint32_t hash = generateMaterialHash(options);
        material = SparseArray_get(&renderer->materialMap, hash);
        while (material && !ShaderMaterial_matches(material, options))
            material = SparseArray_get(&renderer->materialMap, ++hash);
        if (!material) {
            material = ShaderMaterial_create(options);
            if (!material) {
                if (!renderer->apiError)
                    renderer->apiError = GL_INVALID_OPERATION;
                return NULL;
            }
            SparseArray_put(&renderer->materialMap, hash, material);
        }
        if (fixed) renderer->lastMaterial = material;
    }

    GLRenderer_bindProgram(renderer, material->program);
    ShaderMaterial_updateUniforms(material, renderer, options);
    return material;
}

bool GLRenderer_useARBProgram(GLRenderer* renderer, bool fullUpdate) {
    if (!ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB) && !ARBProgram_isActive(GL_FRAGMENT_PROGRAM_ARB)) return false;
    GLClientState* clientState = &renderer->clientState;
    ARBProgram* vertexProgram = clientState->arbProgram[indexOfGLTarget(GL_VERTEX_PROGRAM_ARB)];
    ARBProgram* fragmentProgram = clientState->arbProgram[indexOfGLTarget(GL_FRAGMENT_PROGRAM_ARB)];

    uint8_t numTextures = vertexProgram && fragmentProgram ? MAX(vertexProgram->numTextures, fragmentProgram->numTextures) : MAX_TEXTURES;
    ShaderMaterial* material = vertexProgram ? vertexProgram->material : fragmentProgram->material;
    if (!material) {
        MaterialOptions options = {false, true, false, false, false, numTextures, vertexProgram, fragmentProgram};
        material = setCurrentMaterial(renderer, &options);
        if (vertexProgram) vertexProgram->material = material;
        if (fragmentProgram) fragmentProgram->material = material;
    }
    else {
        GLRenderer_bindProgram(renderer,material->program);
        if (fullUpdate) {
            MaterialOptions options = {false, true, false, false, false, numTextures, vertexProgram, fragmentProgram};
            ShaderMaterial_updateUniforms(material, renderer, &options);
        }
    }

    if(!material)return false;
    if (fullUpdate && material->location.attributes[COLOR_ARRAY_INDEX] != -1) {
        GLVertexAttrib* colorAttrib = &clientState->vao->attribs[COLOR_ARRAY_INDEX];
        if (!colorAttrib->state && !colorAttrib->boundArrayBuffer) {
            GLRenderer_disableVertexAttribute(renderer, material->location.attributes[COLOR_ARRAY_INDEX]);
            glVertexAttrib4fv(material->location.attributes[COLOR_ARRAY_INDEX], renderer->state.color);
        }
    }
    return true;
}

/* Fixed-function arrays can feed the generated GLES shader directly.
 * Keep a private VAO: the application VAO and immediate-mode state remain
 * untouched. Fall back for desktop-only modes and unsupported array formats. */
static unsigned legacy_component_size(GLenum type) {
    switch (type) {
    case GL_BYTE:
    case GL_UNSIGNED_BYTE:
        return 1;
    case GL_SHORT:
    case GL_UNSIGNED_SHORT:
        return 2;
    case GL_INT:
    case GL_UNSIGNED_INT:
    case GL_FLOAT:
        return 4;
    default:
        return 0;
    }
}
static bool reject_legacy(GLRenderer *r, unsigned reason) {
    if (r->profile.enabled)
        ++r->profile.reject[reason];
    return false;
}
static bool reject_layout(GLRenderer *r, unsigned sub) {
    if (r->profile.enabled) {
        ++r->profile.reject[GD_LAYOUT];
        ++r->profile.layoutReject[sub];
    }
    return false;
}
static void restore_legacy_bindings(GLRenderer *r) {
    glBindVertexArray(r->clientState.vao->name);
    GLBuffer *binding = GLBuffer_getBound(GL_ARRAY_BUFFER);
    glBindBuffer(GL_ARRAY_BUFFER, binding ? binding->id : 0);
    r->legacyFastBound = false;
}
/* The zero-based quad topology is immutable. Grow a private EBO only when
 * needed; never rewrite a live index range with SubData. */
static bool bind_quad_indices(GLRenderer *r, unsigned count) {
    if (count > 65536u) return false;
    if (r->quadIndexCapacity < count) {
        unsigned capacity = 64;
        while (capacity < count) capacity *= 2;
        size_t bytes = (size_t)(capacity / 4) * 6 * sizeof(uint32_t);
        uint32_t *data = malloc(bytes);
        if (!data) return false;
        for (unsigned q = 0; q < capacity / 4; ++q) {
            uint32_t v = q * 4;
            const uint32_t quad[] = {v, v + 1, v + 3, v + 1, v + 2, v + 3};
            memcpy(data + q * 6, quad, sizeof(quad));
        }
        if (!r->quadIndexBuffer) glGenBuffers(1, &r->quadIndexBuffer);
        if (!r->quadIndexBuffer) { free(data); return false; }
        GLenum prior = glGetError();
        if (prior && !r->apiError) r->apiError = prior;
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->quadIndexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, bytes, data, GL_STATIC_DRAW);
        free(data);
        if (glGetError()) return false;
        r->quadIndexCapacity = capacity;
    } else glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->quadIndexBuffer);
    return true;
}
bool GLRenderer_drawLegacyFast(GLRenderer *r, GLenum mode, GLint first, GLsizei count, GLenum type,
                               const void *indices, GLuint rangeStart, GLuint rangeEnd) {
    if (r->immediateStateDirty) GLRenderer_restoreImmediateState(r);
    GLClientState *s = &r->clientState;
    bool genericOnly=s->program && (!s->vao->attribs[POSITION_ARRAY_INDEX].state ||
                                    !s->program->hasBuiltinAttributes);
    bool arbVP = !s->program && ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB);
    if (s->program && !(genericOnly ? s->program->genericFast : s->program->conventionalFast))
        return reject_legacy(r, GD_PROGRAM);
    if (r->state.polygonMode != GL_FILL)
        return reject_legacy(r, GD_PIPELINE);
    bool quads = mode == GL_QUADS, quadStrip = mode == GL_QUAD_STRIP, polygon = mode == GL_POLYGON;
    bool flatShade = r->state.shadeModel != GL_SMOOTH;
    bool flatPolygon = polygon && flatShade;
    bool flatQuadStrip = quadStrip && flatShade;
    bool expandIndices = quads || flatPolygon || flatQuadStrip;
    if (expandIndices && count > 1048576)
        return reject_layout(r, quads ? GD_LAYOUT_INDEXED_QUADS : GD_LAYOUT_FLAT);
    if (quads) {
        count &= ~3;
        if (!count)
            return true;
    }
    if (quadStrip) {
        count &= ~1;
        if (count < 4)
            return true;
        if (!flatQuadStrip)
            mode = GL_TRIANGLE_STRIP;
    }
    if (polygon) {
        if (count < 3)
            return true;
        if (!flatPolygon)
            mode = GL_TRIANGLE_FAN;
    }
    // Point state cannot disqualify triangles, lines or world geometry.
    if (mode == GL_POINTS)
        return reject_legacy(r, GD_POINTS);
    if (!expandIndices && mode > GL_TRIANGLE_FAN)
        return reject_layout(r, GD_LAYOUT_MODE);
    GLVertexAttrib *arrays = s->vao->attribs;
    if (!genericOnly && !arrays[POSITION_ARRAY_INDEX].state)
        return reject_layout(r, GD_LAYOUT_NO_POS);
    uint8_t textures = 0;
    for (unsigned i = 0; i < MAX_TEXTURES; i++)
        if (r->state.enabledTextures[i])
            textures = i + 1;
    MaterialOptions options = {r->state.lighting,
                               r->state.alphaTest.enabled,
                               r->state.fog.enabled,
                               false,
                               true,
                               textures,
                               NULL,
                               NULL,
                               r->state.colorSum,
                               r->state.fogCoordSource == GL_FOG_COORDINATE};
    GLint locations[VERTEX_ATTRIB_COUNT];
    unsigned numArrays=GENERIC_VERTEX_ARRAY_INDEX;
    uint64_t selectStart=gd_profile_start(&r->profile);
    if(s->program){
        GLRenderer_bindProgram(r,s->program->id);
        ShaderConverter_updateBoundProgram();
        if(!genericOnly)
            memcpy(locations,s->program->location.attributes,GENERIC_VERTEX_ARRAY_INDEX*sizeof(GLint));
        else
            for(unsigned i=0;i<GENERIC_VERTEX_ARRAY_INDEX;i++)locations[i]=-1;
        uint32_t mask=genericOnly?s->program->genericInputMask:s->program->genericFastMask;
        if(mask){
            numArrays=VERTEX_ATTRIB_COUNT;
            for(unsigned i=0;i<MAX_GENERIC_VERTEX_ATTRIBS;i++)
                locations[GENERIC_VERTEX_ARRAY_INDEX+i]=(mask&(1u<<i))?(GLint)i:-1;
        }
    }else if(arbVP){
        if(!GLRenderer_useARBProgram(r,true))return reject_legacy(r,GD_PROGRAM);
        ARBProgram* vp=s->arbProgram[indexOfGLTarget(GL_VERTEX_PROGRAM_ARB)];
        if(!vp||!vp->material)return reject_legacy(r,GD_MATERIAL);
        memcpy(locations,vp->material->location.attributes,GENERIC_VERTEX_ARRAY_INDEX*sizeof(GLint));
        int colorLoc=locations[COLOR_ARRAY_INDEX];
        if(colorLoc>=0&&colorLoc<32)r->fastConstantMask&=~(1u<<colorLoc);
    }else{
        ShaderMaterial* material=setCurrentMaterial(r,&options);
        if(!material)return reject_legacy(r,GD_MATERIAL);
        memcpy(locations,material->location.attributes,GENERIC_VERTEX_ARRAY_INDEX*sizeof(GLint));
    }
    gd_profile_end(&r->profile,GD_SELECT,selectStart,0);
    bool client = false, hasVBO = false;
    const unsigned tex2dIdx = indexOfGLTarget(GL_TEXTURE_2D);
    for (unsigned i = 0; i < numArrays; i++) {
        GLVertexAttrib *a = &arrays[i];
        if (i >= TEXCOORD_ARRAY_INDEX && i < GENERIC_VERTEX_ARRAY_INDEX) {
            unsigned unit = i - TEXCOORD_ARRAY_INDEX;
            if (r->state.enabledTextures[unit] && a->state) {
                GLTexture *t = s->texture[unit][tex2dIdx];
                if (t && t->normalizeCoords)
                    return reject_layout(r, GD_LAYOUT_RECT);
            }
        }
        if (!a->state || locations[i] < 0)
            continue;
        if ((i >= GENERIC_VERTEX_ARRAY_INDEX && a->divisor) ||
            !legacy_component_size(a->type) || a->size < 1 || a->size > 4 || a->stride <= 0)
            return reject_layout(r, GD_LAYOUT_FORMAT);
        if (!a->boundArrayBuffer) {
            if (!a->pointer)
                return reject_legacy(r, GD_BOUNDS);
            client = true;
        } else
            hasVBO = true;
    }
    GLBuffer *ebo = GLBuffer_getBound(GL_ELEMENT_ARRAY_BUFFER);
    if (expandIndices && type && ebo)
        return reject_layout(r, quads ? GD_LAYOUT_INDEXED_QUADS : GD_LAYOUT_FLAT);
    uint64_t indexBytes = type ? (uint64_t)count * legacy_component_size(type) : 0;
    uint64_t begin = client ? (uint64_t)first : 0, extent = (uint64_t)first + count - begin;
    if (type) {
        if (ebo) {
            if ((uintptr_t)indices > (uint64_t)ebo->size ||
                indexBytes > (uint64_t)ebo->size - (uintptr_t)indices ||
                indexBytes > INT_MAX)
                return reject_legacy(r, GD_BOUNDS);
            extent = 0;
            if (client) {
                uint32_t low=rangeStart, high=rangeEnd;
                /* A valid DrawRangeElements range is an API guarantee, not a
                   density heuristic. Mapping an immutable GPU-only EBO here
                   can be both synchronizing and illegal without MAP_READ. */
                if (rangeEnd==UINT32_MAX || rangeStart>rangeEnd) {
                    uint64_t scanStart=gd_profile_start(&r->profile);
                                        glBindBuffer(GL_COPY_READ_BUFFER,ebo->id);
                    const unsigned char* mapped=glMapBufferRange(GL_COPY_READ_BUFFER,
                        (GLintptr)(uintptr_t)indices,(GLsizeiptr)indexBytes,GL_MAP_READ_BIT);
                    low=UINT32_MAX;high=0;
                    if(mapped) {
                        unsigned bytes=legacy_component_size(type);
                        for(int i=0;i<count;i++) {
                            uint32_t v=0;
                            memcpy(&v,mapped+(size_t)i*bytes,bytes);
                            low=MIN(low,v);high=MAX(high,v);
                        }
                    }
                    bool ok=mapped&&glUnmapBuffer(GL_COPY_READ_BUFFER);
                    glBindBuffer(GL_COPY_READ_BUFFER,0);
                    gd_profile_end(&r->profile,GD_INDEX_SCAN,scanStart,indexBytes);
                    if(!ok)return reject_legacy(r,GD_INDICES);
                }
                if(low>INT_MAX||high>INT_MAX||high<low)
                    return reject_legacy(r,GD_BOUNDS);
                begin=low;
                extent=(uint64_t)high-low+1;
            }
        } else {
            if (!indices)
                return reject_legacy(r, GD_BOUNDS);
            extent = begin = 0;
            if (client) {
                uint32_t low = UINT32_MAX, high = 0;
                unsigned bytes = legacy_component_size(type);
                for (int i = 0; i < count; i++) {
                    uint32_t v = 0;
                    memcpy(&v, (const unsigned char *)indices + (size_t)i * bytes, bytes);
                    if (v < low)
                        low = v;
                    if (v > high)
                        high = v;
                }
                begin = low;
                extent = (uint64_t)high - low + 1;
            }
        }
    }
    if (extent > INT_MAX || indexBytes > INT_MAX)
        return reject_legacy(r, GD_BOUNDS);
    GLBuffer *boundBuffers[VERTEX_ATTRIB_COUNT] = {0};
    for (unsigned i = 0; i < numArrays; i++) {
        GLVertexAttrib *a = &arrays[i];
        if (!a->state || locations[i] < 0)
            continue;
        uint64_t bytes =
            extent ? (extent - 1) * a->stride + (uint64_t)a->size * legacy_component_size(a->type) : 0;
        uint64_t offset = begin * (uint64_t)a->stride;
        if (bytes > INT_MAX || offset > UINTPTR_MAX - (uintptr_t)a->pointer)
            return reject_legacy(r, GD_BOUNDS);
        if (a->boundArrayBuffer) {
            GLBuffer *b = SparseArray_get(s->buffers, a->boundArrayBuffer);
            uint64_t start = (uintptr_t)a->pointer + offset;
            if (!b || start > (uint64_t)b->size || bytes > (uint64_t)b->size - start)
                return reject_legacy(r, GD_BOUNDS);
            boundBuffers[i] = b;
        }
    }
    // Sparse legacy indices can span a very large client allocation. Gather
    // only the consumed vertices (as Bruno's client does), retaining packed types.
    bool compact = type && !ebo && client && !hasVBO && extent > (uint64_t)count * 2;
    const void *sourceIndices = indices;
    if (type && !ebo && begin && !compact && !expandIndices) {
        if (r->indexScratchSize < indexBytes) {
            void *next = realloc(r->indexScratch, indexBytes);
            if (!next)
                return reject_legacy(r, GD_BOUNDS);
            r->indexScratch = next;
            r->indexScratchSize = indexBytes;
        }
        unsigned bytes = legacy_component_size(type);
        for (int i = 0; i < count; i++) {
            uint32_t v = 0;
            memcpy(&v, (const unsigned char *)indices + (size_t)i * bytes, bytes);
            v -= begin;
            memcpy(r->indexScratch + (size_t)i * bytes, &v, bytes);
        }
        indices = r->indexScratch;
    }
    if (!r->legacyFastVAO)
        glGenVertexArrays(1, &r->legacyFastVAO);
    if (!r->legacyFastVAO)
        return reject_legacy(r, GD_MATERIAL);
    if (!r->legacyFastBound) {
        glBindVertexArray(r->legacyFastVAO);
        r->legacyFastBound = true;
    }
    uint32_t enabled = 0;
    // Each interleaved client block is uploaded once. Pointers do not imply
    // immutable contents: every draw uploads fresh bytes, including repeat pointers.
    const void *pointers[VERTEX_ATTRIB_COUNT] = {0};
    struct {
        uintptr_t low, high;
        size_t offset, bytes;
        unsigned stride;
        uint32_t mask;
    } groups[VERTEX_ATTRIB_COUNT];
    unsigned groupCount = 0;
    size_t total = 0;
    uint32_t grouped = 0;
    if (client) {
        for (unsigned i = 0; i < numArrays; i++) {
            GLVertexAttrib *a = &arrays[i];
            if (!a->state || a->boundArrayBuffer || (grouped & (1u << i)) || locations[i] < 0)
                continue;
            uintptr_t low = (uintptr_t)a->pointer, high = low + a->size * legacy_component_size(a->type);
            uint32_t group = 1u << i;
            for (unsigned j = i + 1; j < numArrays; j++) {
                GLVertexAttrib *b = &arrays[j];
                if (!b->state || b->boundArrayBuffer || (grouped & (1u << j)) || b->stride != a->stride ||
                    locations[j] < 0)
                    continue;
                uintptr_t address = (uintptr_t)b->pointer;
                uintptr_t lowest = MIN(address, low),
                          highest = MAX(high, address + b->size * legacy_component_size(b->type));
                if (highest - lowest > (uintptr_t)a->stride)
                    continue;
                low = lowest;
                high = highest;
                group |= 1u << j;
            }
            size_t size = ((compact ? (uint64_t)count : extent) - 1) * a->stride + high - low;
            total = (total + 15u) & ~(size_t)15u;
            groups[groupCount].low = low;
            groups[groupCount].high = high;
            groups[groupCount].offset = total;
            groups[groupCount].bytes = size;
            groups[groupCount].mask = group;
            groups[groupCount].stride = a->stride;
            ++groupCount;
            grouped |= group;
            total += size;
        }
    }
    // Batch the client index payload with the vertex payload in the same store.
    // GLES buffers can serve both targets; the VAO still owns the index binding.
    // Keep the known upload strategy for larger draws and experimental streams.
    GLuint vertexBuffer = r->bufferIds[1];
    size_t combinedIndexOffset = 0;
    bool combineIndices = r->batchSmallUploads && r->streamDisabled && !expandIndices &&
        total && total <= 4096 && type && !ebo && !compact &&
        indexBytes && indexBytes <= 4096 - ((total + 15u) & ~(size_t)15u);
    if (combineIndices) combinedIndexOffset = (total + 15u) & ~(size_t)15u;
    if (total) {
        // Reserve the entire draw before uploading: wrapping between separate
        // attribute blocks must not orphan an earlier block of the same draw.
        if ((compact || (r->streamDisabled && groupCount > 1)) && total > 4u * 1024u * 1024u) {
            restore_legacy_bindings(r);
            return reject_legacy(r, GD_BOUNDS);
        }
        bool packed=compact||(r->streamDisabled&&groupCount>1)||combineIndices;
        size_t uploadBytes = combineIndices ? combinedIndexOffset + indexBytes : total;
        if(packed&&r->vertexScratchSize<uploadBytes){
            void* next=realloc(r->vertexScratch,uploadBytes);
            if(!next){restore_legacy_bindings(r);return reject_legacy(r,GD_BOUNDS);}
            r->vertexScratch=next;r->vertexScratchSize=uploadBytes;
        }
        if(packed)for(unsigned g=0;g<groupCount;g++){
            if(compact){
                unsigned bytes=legacy_component_size(type);
                for(int v=0;v<count;v++){
                    uint32_t index=0;memcpy(&index,(const unsigned char*)sourceIndices+(size_t)v*bytes,bytes);
                    memcpy(r->vertexScratch+groups[g].offset+(size_t)v*groups[g].stride,
                        (const void*)(groups[g].low+(uint64_t)index*groups[g].stride),groups[g].high-groups[g].low);
                }
            }else memcpy(r->vertexScratch+groups[g].offset,
                (const void*)(groups[g].low+begin*groups[g].stride),groups[g].bytes);
        }
        if (combineIndices) {
            memset(r->vertexScratch + total, 0, combinedIndexOffset - total);
            memcpy(r->vertexScratch + combinedIndexOffset, indices, indexBytes);
        }
        size_t base;
        if (packed || r->streamDisabled) {
            const void* data = packed ? r->vertexScratch :
                (const void*)(groups[0].low + begin * groups[0].stride);
            GDStreamUpload upload = GLRenderer_stream(r, GL_ARRAY_BUFFER, 1, uploadBytes, data);
            vertexBuffer = upload.buffer;
            base = upload.offset;
        } else {
            uint64_t start=gd_profile_start(&r->profile);
            base=reserve_stream(r,GL_ARRAY_BUFFER,1,total);
            for(unsigned g=0;g<groupCount;g++)glBufferSubData(GL_ARRAY_BUFFER,base+groups[g].offset,
                groups[g].bytes,(const void*)(groups[g].low+begin*groups[g].stride));
            gd_profile_end(&r->profile,GD_STREAM,start,total);
        }
        if (combineIndices) combinedIndexOffset += base;
        for(unsigned g=0;g<groupCount;g++)for(unsigned j=0;j<numArrays;j++)
            if(groups[g].mask&(1u<<j))pointers[j]=(const void*)(uintptr_t)(base+groups[g].offset+
                (uintptr_t)arrays[j].pointer-groups[g].low);
    }
    /* Every upload route above leaves this stream bound. Avoid rebinding it
       immediately for the first attribute; VBO groups still select their own. */
    uint64_t attribStart=gd_profile_start(&r->profile);
    GLuint arrayBinding = total ? vertexBuffer : UINT32_MAX;
    for (unsigned i = 0; i < numArrays; i++) {
        GLint loc = locations[i];
        if (loc < 0 || loc >= 32)
            continue;
        GLVertexAttrib *a = &arrays[i];
        uint32_t bit = 1u << loc;
        if (a->state) {
            GLuint buffer = a->boundArrayBuffer ? a->boundArrayBuffer : vertexBuffer;
            const void *ptr =
                a->boundArrayBuffer ? (const void *)((uintptr_t)a->pointer + begin * a->stride) : pointers[i];
            GLVertexAttrib desired = *a;
            desired.boundArrayBuffer = buffer;
            desired.pointer = (void *)ptr;
            GLBuffer *object = boundBuffers[i];
            uint64_t generation = object ? object->generation : 0;
            GLVertexAttrib *old = &r->fastAttributes[loc];
            if (r->fastGenerations[loc] != generation || old->boundArrayBuffer != buffer ||
                old->pointer != ptr || old->size != a->size || old->type != a->type ||
                old->normalized != a->normalized || old->integer != a->integer || old->stride != a->stride || old->separateBinding != a->separateBinding) {
                if (arrayBinding != buffer) {
                    glBindBuffer(GL_ARRAY_BUFFER, buffer);
                    arrayBinding = buffer;
                }
                if(a->separateBinding) {
                    glBindVertexBuffer(loc,buffer,(GLintptr)ptr,a->stride);
                    if(a->integer)glVertexAttribIFormat(loc,a->size,a->type,0);
                    else glVertexAttribFormat(loc,a->size,a->type,a->normalized && a->type!=GL_FLOAT,0);
                    glVertexAttribBinding(loc,loc);glVertexBindingDivisor(loc,a->divisor);
                    if(a->divisor)r->nonZeroDivisorMask|=bit;else r->nonZeroDivisorMask&=~bit;
                } else if(a->integer)
                    glVertexAttribIPointer(loc,a->size,a->type,a->stride,ptr);
                else
                    glVertexAttribPointer(loc, a->size, a->type, a->normalized && a->type != GL_FLOAT, a->stride,
                                          ptr);
                *old = desired;
                r->fastGenerations[loc] = generation;
            }
            enabled |= bit;
            if (!(r->legacyFastEnabled & bit))
                glEnableVertexAttribArray(loc);
        } else {
            GLfloat constant[4] = {0, 0, 0, 1};
            if (i >= GENERIC_VERTEX_ARRAY_INDEX) {
                unsigned index=i-GENERIC_VERTEX_ARRAY_INDEX;
                if(r->genericKind[index]) {
                    if(r->genericKind[index]==1)
                        glVertexAttribI4iv(loc,(const GLint*)r->genericIntegers[index]);
                    else
                        glVertexAttribI4uiv(loc,r->genericIntegers[index]);
                    r->fastConstantMask&=~bit;
                    continue;
                }
                memcpy(constant,r->genericValues[index],sizeof(constant));
            } else if (i == COLOR_ARRAY_INDEX)
                memcpy(constant, r->state.color, sizeof(constant));
            else if (i == NORMAL_ARRAY_INDEX)
                memcpy(constant, r->state.normal, 3 * sizeof(GLfloat));
            else if (i == SECONDARY_COLOR_ARRAY_INDEX)
                memcpy(constant, r->state.secondaryColor, sizeof(constant));
            else if (i == FOG_COORD_ARRAY_INDEX)
                constant[0] = r->state.fogCoord;
            else if (i >= TEXCOORD_ARRAY_INDEX)
                memcpy(constant, r->state.texCoords[i - TEXCOORD_ARRAY_INDEX], sizeof(constant));
            if (!(r->fastConstantMask & bit) || memcmp(r->fastConstants[loc], constant, sizeof(constant))) {
                glVertexAttrib4fv(loc, constant);
                memcpy(r->fastConstants[loc], constant, sizeof(constant));
                r->fastConstantMask |= bit;
            }
        }
    }
    uint32_t stale = r->legacyFastEnabled & ~enabled;
    for (unsigned i = 0; stale; i++, stale >>= 1)
        if (stale & 1)
            glDisableVertexAttribArray(i);
    r->legacyFastEnabled = enabled;
    gd_profile_end(&r->profile,GD_ATTRIB,attribStart,0);
    uint64_t drawStart=gd_profile_start(&r->profile);
    if (quads && (!type || compact) && r->batchSmallUploads && r->streamDisabled &&
        (client || first == 0) && bind_quad_indices(r, (unsigned)count)) {
        glDrawElements(GL_TRIANGLES, count / 4 * 6, GL_UNSIGNED_INT, (const void *)0);
    } else if (expandIndices) {
        size_t triIndices = quads ? (size_t)(count / 4) * 6
            : flatQuadStrip ? (size_t)((count - 2) / 2) * 6
            : (size_t)(count - 2) * 3;
        size_t bytes = triIndices * sizeof(uint32_t);
        if (r->indexScratchSize < bytes) {
            void *next = realloc(r->indexScratch, bytes);
            if (!next) {
                restore_legacy_bindings(r);
                return reject_legacy(r, GD_BOUNDS);
            }
            r->indexScratch = next;
            r->indexScratchSize = bytes;
        }
        uint32_t *output = (uint32_t *)r->indexScratch;
        unsigned elemBytes = (type && !compact) ? legacy_component_size(type) : 0;
        uint32_t base = client ? (uint32_t)begin : 0;
        uint32_t seqBase = client ? 0u : (uint32_t)first;
        if (quads) {
            for (int q = 0; q < count / 4; q++) {
                uint32_t v[4] = {0, 0, 0, 0};
                if (elemBytes) {
                    for (int k = 0; k < 4; k++) {
                        memcpy(&v[k], (const unsigned char *)sourceIndices + (size_t)(q * 4 + k) * elemBytes, elemBytes);
                        v[k] -= base;
                    }
                } else {
                    for (int k = 0; k < 4; k++) v[k] = seqBase + (uint32_t)(q * 4 + k);
                }
                const uint32_t quad[] = {v[0], v[1], v[3], v[1], v[2], v[3]};
                memcpy(output + q * 6, quad, sizeof(quad));
            }
        } else if (flatQuadStrip) {
            for (int q = 0; q < (count - 2) / 2; q++) {
                uint32_t v[4] = {0, 0, 0, 0};
                if (elemBytes) {
                    for (int k = 0; k < 4; k++) {
                        memcpy(&v[k], (const unsigned char *)sourceIndices + (size_t)(q * 2 + k) * elemBytes, elemBytes);
                        v[k] -= base;
                    }
                } else {
                    for (int k = 0; k < 4; k++) v[k] = seqBase + (uint32_t)(q * 2 + k);
                }
                const uint32_t quad[] = {v[0], v[1], v[3], v[2], v[0], v[3]};
                memcpy(output + q * 6, quad, sizeof(quad));
            }
        } else {
            uint32_t v0 = seqBase;
            if (elemBytes) {
                memcpy(&v0, (const unsigned char *)sourceIndices, elemBytes);
                v0 -= base;
            }
            for (int t = 0; t < count - 2; t++) {
                uint32_t v1 = seqBase + (uint32_t)(t + 1), v2 = seqBase + (uint32_t)(t + 2);
                if (elemBytes) {
                    v1 = 0; v2 = 0;
                    memcpy(&v1, (const unsigned char *)sourceIndices + (size_t)(t + 1) * elemBytes, elemBytes);
                    memcpy(&v2, (const unsigned char *)sourceIndices + (size_t)(t + 2) * elemBytes, elemBytes);
                    v1 -= base; v2 -= base;
                }
                const uint32_t tri[] = {v1, v2, v0};
                memcpy(output + t * 3, tri, sizeof(tri));
            }
        }
        size_t offset = GLRenderer_stream(r, GL_ELEMENT_ARRAY_BUFFER, 0, bytes, output).offset;
        glDrawElements(GL_TRIANGLES, (GLsizei)triIndices, GL_UNSIGNED_INT, (const void *)(uintptr_t)offset);
    } else if (compact)
        glDrawArrays(mode, 0, count);
    else if (type) {
        if (ebo) {
         glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo->id);
        } else if (combineIndices) {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vertexBuffer);
            indices = (const void *)(uintptr_t)combinedIndexOffset;
        } else
            indices = (const void *)(uintptr_t)GLRenderer_stream(r, GL_ELEMENT_ARRAY_BUFFER, 0, indexBytes,
                                                                 indices).offset;
        if(ebo && client && begin)
            glDrawElementsInstancedBaseVertex(mode,count,type,indices,1,-(GLint)begin);
        else
            glDrawElements(mode, count, type, indices);
    } else
        glDrawArrays(mode, client ? 0 : first, count);
    gd_profile_end(&r->profile,GD_DRAW,drawStart,0);
    return true;
}

void GLRenderer_drawImmediate(GLRenderer* renderer) {
    if (!renderer || ArrayDeque_isEmpty(&renderer->meshes)) return;
    uint64_t immediateStart = gd_profile_start(&renderer->profile);
    if (renderer->legacyFastBound) restore_legacy_bindings(renderer);
    renderer->fastConstantMask=0;
    GLClientState* clientState = &renderer->clientState;
    uint32_t divisors = renderer->nonZeroDivisorMask;
    for (int i = 0; divisors; i++, divisors >>= 1)
        if (divisors & 1u) glVertexAttribDivisor(i, 0);
    renderer->nonZeroDivisorMask = 0;

    ShaderMaterial* material = NULL;
    if (!clientState->program && !ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB)) {
        uint8_t numTextures = 0;
        for (int i = 0; i < MAX_TEXTURES; i++) if (renderer->state.enabledTextures[i]) numTextures = i+1;

        bool pointSprite = renderer->state.point.sprite || renderer->state.point.smooth;
        MaterialOptions options = {renderer->state.lighting, renderer->state.alphaTest.enabled, renderer->state.fog.enabled, pointSprite, true, numTextures, NULL, NULL,
            renderer->state.colorSum, renderer->state.fogCoordSource == GL_FOG_COORDINATE};
        material = setCurrentMaterial(renderer, &options);
        if(!material){
            while(!ArrayDeque_isEmpty(&renderer->meshes)){Mesh* failed=ArrayDeque_removeFirst(&renderer->meshes);MEMFREE(failed);}
            renderer->geometry.indices.position=0;renderer->geometry.vertices.position=0;renderer->batchPreTransformed=false;return;
        }
        updateVertexBuffers(renderer, material->location.attributes);
    }
    else {
        ShaderConverter_updateBoundProgram();
        if (clientState->program) {
            updateVertexBuffers(renderer, clientState->program->location.attributes);
        }
        else {
            ARBProgram* vp=clientState->arbProgram[0];
            if(!vp||!vp->material){
                while(!ArrayDeque_isEmpty(&renderer->meshes)){Mesh* failed=ArrayDeque_removeFirst(&renderer->meshes);MEMFREE(failed);}
                renderer->geometry.indices.position=0;renderer->geometry.vertices.position=0;renderer->batchPreTransformed=false;return;
            }
            updateVertexBuffers(renderer,vp->material->location.attributes);
        }
    }

    while (!ArrayDeque_isEmpty(&renderer->meshes)) {
        Mesh* mesh = ArrayDeque_removeFirst(&renderer->meshes);
        GLenum drawMode = parseDrawMode(mesh->mode, renderer->state.polygonMode);

        if (material) {
            if (drawMode == GL_POINTS) {
                ShaderMaterial_updatePointUniforms(material, renderer);
                updatePointSmoothTexture(renderer);
            }
            else if (!material->pointZero) {
                glUniform1f(material->location.point[0], 0.0f);
                material->pointZero = true;
            }
        }

        int count = mesh->end - mesh->start;
        if (GLRenderer_shouldDraw(renderer)) glDrawElements(drawMode, count, GL_UNSIGNED_SHORT,
            (void*)(uintptr_t)(renderer->immediateIndexOffset+(size_t)mesh->start*sizeof(short)));
        MEMFREE(mesh);

        if (drawMode == GL_POINTS && renderer->state.point.smooth && !renderer->state.point.sprite) {
            GLTexture* texture = GLTexture_getBound(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texture ? texture->id : 0);
        }
    }

    renderer->geometry.indices.position = 0;
    renderer->geometry.vertices.position = 0;
    renderer->batchPreTransformed = false;

    if (!clientState->program && !ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB) &&
        renderer->immediateBoundBuffer != 0) {
        renderer->immediateStateDirty = true;
        gd_profile_end(&renderer->profile, GD_IMMEDIATE, immediateStart, 0);
        return;
    }

            uint32_t keepEnabled = 0;
    if (clientState->program) {
        GLuint lastBound = 0;
        for (int i = 0; i < VERTEX_ATTRIB_COUNT; i++) {
            if (clientState->vao->attribs[i].state && clientState->vao->attribs[i].boundArrayBuffer > 0 &&
                clientState->program->location.attributes[i] >= 0) {
                GLVertexAttrib* vertexAttrib = &clientState->vao->attribs[i];
                if (lastBound != vertexAttrib->boundArrayBuffer) {
                    glBindBuffer(GL_ARRAY_BUFFER, vertexAttrib->boundArrayBuffer);
                    lastBound = vertexAttrib->boundArrayBuffer;
                }
                int location = clientState->program->location.attributes[i];
                GLRenderer_enableVertexAttribute(renderer, location);
                glVertexAttribPointer(location, vertexAttrib->size, vertexAttrib->type, vertexAttrib->normalized, vertexAttrib->stride, vertexAttrib->pointer);
                if (location < 32) keepEnabled |= (1u << location);
            }
        }
    }
    for (int i = 0; i < ARRAY_SIZE(renderer->enabledVertexAttribs); i++) {
        if (renderer->enabledVertexAttribs[i] && !(keepEnabled & (1u << i))) {
            glDisableVertexAttribArray(i);
            renderer->enabledVertexAttribs[i] = false;
        }
    }

    GLBuffer* arrayBuffer = clientState->vao->buffer[indexOfGLTarget(GL_ARRAY_BUFFER)];
    GLBuffer* elementArrayBuffer = clientState->vao->buffer[indexOfGLTarget(GL_ELEMENT_ARRAY_BUFFER)];
    glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer ? arrayBuffer->id : 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementArrayBuffer ? elementArrayBuffer->id : 0);
    renderer->immediateStateDirty = false;
    renderer->immediateBoundBuffer = 0;
    gd_profile_end(&renderer->profile, GD_IMMEDIATE, immediateStart, 0);
}

void GLRenderer_restoreImmediateState(GLRenderer* renderer) {
    if (!renderer) return;
    if (renderer->legacyFastBound) {
        restore_legacy_bindings(renderer);
        if (!renderer->immediateStateDirty) return;
    }
    if (!renderer->immediateStateDirty) return;
    GLRenderer_disableUnusedVertexAttributes(renderer);
    GLClientState* clientState = &renderer->clientState;
    GLBuffer* arrayBuffer = clientState->vao->buffer[indexOfGLTarget(GL_ARRAY_BUFFER)];
    GLBuffer* elementArrayBuffer = clientState->vao->buffer[indexOfGLTarget(GL_ELEMENT_ARRAY_BUFFER)];
    glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer ? arrayBuffer->id : 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementArrayBuffer ? elementArrayBuffer->id : 0);
    renderer->immediateStateDirty = false;
    renderer->immediateBoundBuffer = 0;
}

static bool can_pretransform_modelview(GLRenderer* r) {
    if (r->clientState.program || ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB) ||
        ARBProgram_isActive(GL_FRAGMENT_PROGRAM_ARB))
        return false;
    for (int i = 0; i < MAX_TEXTURES; i++)
        if (r->state.enabledTextures[i] && r->state.texGen[i].enabled)
            return false;
    return true;
}

void GLRenderer_beginImmediate(GLRenderer* renderer, GLenum mode) {
    if (renderer->activeMesh) return;
    if (renderer->geometry.vertices.position >= 16384 && !ArrayDeque_isEmpty(&renderer->meshes))
        GLRenderer_drawImmediate(renderer);
    if (ArrayDeque_isEmpty(&renderer->meshes))
        renderer->batchPreTransformed = can_pretransform_modelview(renderer);
    Mesh* prevMesh = ArrayDeque_getLast(&renderer->meshes);
    if (prevMesh && parseDrawMode(prevMesh->mode, renderer->state.polygonMode) == GL_TRIANGLES &&
        parseDrawMode(mode, renderer->state.polygonMode) == GL_TRIANGLES) {
        prevMesh->mode = mode;
        prevMesh->indexCount = 0;
        prevMesh->end = renderer->geometry.indices.position;
        renderer->activeMesh = prevMesh;
        return;
    }

    Mesh* mesh = calloc(1, sizeof(Mesh));
    mesh->mode = mode;
    mesh->start = mesh->end = renderer->geometry.indices.position;
    renderer->activeMesh = mesh;
    ArrayDeque_addLast(&renderer->meshes, mesh);
}

void GLRenderer_endImmediate(GLRenderer* renderer) {
    if (renderer->activeMesh) {
        renderer->activeMesh->end = renderer->geometry.indices.position;
        renderer->activeMesh = NULL;

        renderer->geometry.colors.position = 0;
        renderer->geometry.normals.position = 0;
        renderer->geometry.secondaryColors.position = renderer->geometry.fogCoords.position = 0;

        for (int i = 0; i < MAX_TEXTURES; i++) renderer->geometry.texCoords[i].position = 0;
    }
}

float* GLRenderer_getMatrixFromStack(GLRenderer* renderer, int index) {
    static float identityMatrix[] = IDENTITY_MATRIX;
    return renderer->matrixStack[index].count > 0
        ? renderer->matrixStack[index].data[renderer->matrixStack[index].count - 1]
        : identityMatrix;
}

float* GLRenderer_getCurrentMatrix(GLRenderer* renderer) {
    int index = renderer->matrixIndex;
    if (renderer->matrixStack[index].count == 0) {
        mat4_identity(renderer->matrixStack[index].data[0]);
        renderer->matrixStack[index].count = 1;
    }
    return renderer->matrixStack[index].data[renderer->matrixStack[index].count - 1];
}

void GLRenderer_pushMatrix(GLRenderer* renderer) {
    int index = renderer->matrixIndex;
    if (renderer->matrixStack[index].count < 32) {
        float* matrix = GLRenderer_getCurrentMatrix(renderer);
        int top = renderer->matrixStack[index].count;
        memcpy(renderer->matrixStack[index].data[top], matrix, MAT4_SIZE);
        renderer->matrixStack[index].count = top + 1;
    }
}

void GLRenderer_popMatrix(GLRenderer* renderer) {
    int index = renderer->matrixIndex;
    if (renderer->matrixStack[index].count > 1) {
        renderer->matrixStack[index].count--;
    }
}

/*
 * The batch attributes (color, normal and the texture coordinates of each unit) stay aligned with
 * the batch vertices. Each one is either empty, and then the current value (glColor, glNormal,
 * glTexCoord) applies to every vertex of the batch when it is drawn, or it has exactly one entry
 * per vertex. When the current value changes in the middle of a batch, or a draw call brings a
 * client array for the attribute, the vertices so far get the value that applied to them. Before,
 * two batched draw calls with different current colors both got the last one, and arrays shifted
 * against each other when only one of the draw calls had an array for them.
 */
static ArrayBuffer* getBatchAttrib(GLRenderer* renderer, int arrayIdx, int* outComps, float** outValue) {
    if (arrayIdx == COLOR_ARRAY_INDEX) {
        *outComps = 4;
        *outValue = renderer->state.color;
        return &renderer->geometry.colors;
    }
    if (arrayIdx == NORMAL_ARRAY_INDEX) {
        *outComps = 3;
        *outValue = renderer->state.normal;
        return &renderer->geometry.normals;
    }
    if (arrayIdx == SECONDARY_COLOR_ARRAY_INDEX) {
        *outComps = 4; *outValue = renderer->state.secondaryColor;
        return &renderer->geometry.secondaryColors;
    }
    if (arrayIdx == FOG_COORD_ARRAY_INDEX) {
        *outComps = 1; *outValue = &renderer->state.fogCoord;
        return &renderer->geometry.fogCoords;
    }
    int unit = arrayIdx - TEXCOORD_ARRAY_INDEX;
    *outComps = 4;
    *outValue = renderer->state.texCoords[unit];
    return &renderer->geometry.texCoords[unit];
}

#define BATCH_ATTRIB_FIRST COLOR_ARRAY_INDEX
#define BATCH_ATTRIB_END (TEXCOORD_ARRAY_INDEX + MAX_TEXTURES)

static inline int getBatchVertexCount(GLRenderer* renderer) {
    return renderer->geometry.vertices.size / (int)(4 * sizeof(float));
}

// fill the attribute with its current value up to vertexCount entries
static void padBatchAttrib(GLRenderer* renderer, int arrayIdx, int vertexCount) {
    int comps;
    float* value;
    ArrayBuffer* buffer = getBatchAttrib(renderer, arrayIdx, &comps, &value);
    int elementSize = comps * (int)sizeof(float);
    int targetSize = vertexCount * elementSize;
    if (buffer->size >= targetSize) return;
    ENSURE_ARRAY_CAPACITY(targetSize, buffer->capacity, buffer->buffer, 1);
    for (int offset = buffer->size; offset < targetSize; offset += elementSize) memcpy(buffer->buffer + offset, value, elementSize);
    buffer->size = targetSize;
    if (targetSize > 0) renderer->batchAttribMask |= (1u << arrayIdx);
}

// glColor/glNormal/glTexCoord/glMultiTexCoord
void GLRenderer_setCurrentAttrib(GLRenderer* renderer, int arrayIdx, const float* newValue) {
    int comps;
    float* value;
    ArrayBuffer* buffer = getBatchAttrib(renderer, arrayIdx, &comps, &value);
    if (arrayIdx == NORMAL_ARRAY_INDEX && renderer->batchPreTransformed && renderer->state.lighting) {
        memcpy(value, newValue, comps * sizeof(float));
        buffer->position++;
        return;
    }
    if (buffer->size == 0) {
        int vertexCount = getBatchVertexCount(renderer);
        if (vertexCount > 0 && memcmp(value, newValue, comps * sizeof(float)) != 0) padBatchAttrib(renderer, arrayIdx, vertexCount);
    }
    memcpy(value, newValue, comps * sizeof(float));
    buffer->position++;
}

/*
 * Before reading a draw call with client arrays (addedVertices new vertices): attributes with an
 * array get the current value for the vertices so far, attributes without an array that the batch
 * already keeps per vertex get it for the new vertices.
 */
void GLRenderer_prepareBatchArrays(GLRenderer* renderer, int addedVertices) {
    GLVertexAttrib* attribs = renderer->clientState.vao->attribs;
    int vertexCount = getBatchVertexCount(renderer);
    for (int arrayIdx = BATCH_ATTRIB_FIRST; arrayIdx < BATCH_ATTRIB_END; arrayIdx++) {
        if (attribs[arrayIdx].state == VERTEX_ATTRIB_LEGACY_ENABLED) {
            padBatchAttrib(renderer, arrayIdx, vertexCount);
            continue;
        }
        int comps;
        float* value;
        ArrayBuffer* buffer = getBatchAttrib(renderer, arrayIdx, &comps, &value);
        if (buffer->size > 0) padBatchAttrib(renderer, arrayIdx, vertexCount + addedVertices);
    }
}

// draw the pending batch first if addedVertices more vertices would not fit into 16-bit indices
void GLRenderer_reserveBatchVertices(GLRenderer* renderer, int addedVertices) {
    if (renderer->geometry.vertices.position + addedVertices > 65535 && !ArrayDeque_isEmpty(&renderer->meshes) && !renderer->activeMesh) {
        GLRenderer_drawImmediate(renderer);
    }
}

void GLRenderer_addVertex(GLRenderer* renderer, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
    if (!renderer->activeMesh) return;

    // attributes that the batch keeps per vertex get the current value
    int vertexCount = getBatchVertexCount(renderer);
    bool preTransform = renderer->batchPreTransformed;
    bool preTransformNormal = preTransform && renderer->state.lighting;
    uint32_t mask = renderer->batchAttribMask;
    if (preTransformNormal) mask &= ~(1u << NORMAL_ARRAY_INDEX);
    while (mask) {
        int arrayIdx = __builtin_ctz(mask);
        mask &= mask - 1;
        padBatchAttrib(renderer, arrayIdx, vertexCount + 1);
    }

    if (preTransform) {
        const float* m = GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX);
        float tx = m[0]*x + m[4]*y + m[8]*z + m[12]*w;
        float ty = m[1]*x + m[5]*y + m[9]*z + m[13]*w;
        float tz = m[2]*x + m[6]*y + m[10]*z + m[14]*w;
        float tw = m[3]*x + m[7]*y + m[11]*z + m[15]*w;
        if (preTransformNormal) {
            const float* n = renderer->state.normal;
            float tnx = m[0]*n[0] + m[4]*n[1] + m[8]*n[2];
            float tny = m[1]*n[0] + m[5]*n[1] + m[9]*n[2];
            float tnz = m[2]*n[0] + m[6]*n[1] + m[10]*n[2];
            ArrayBuffer* nb = &renderer->geometry.normals;
            if (nb->size + 12 <= nb->capacity) {
                float* dst = (float*)(nb->buffer + nb->size);
                dst[0] = tnx; dst[1] = tny; dst[2] = tnz;
                nb->size += 12;
            } else {
                ArrayBuffer_putFloat3(nb, tnx, tny, tnz);
            }
        }
        ArrayBuffer* vb = &renderer->geometry.vertices;
        if (vb->size + 16 <= vb->capacity) {
            float* dst = (float*)(vb->buffer + vb->size);
            dst[0] = tx; dst[1] = ty; dst[2] = tz; dst[3] = tw;
            vb->size += 16;
        } else {
            ArrayBuffer_putFloat4(vb, tx, ty, tz, tw);
        }
    } else {
        ArrayBuffer* vb = &renderer->geometry.vertices;
        if (vb->size + 16 <= vb->capacity) {
            float* dst = (float*)(vb->buffer + vb->size);
            dst[0] = x; dst[1] = y; dst[2] = z; dst[3] = w;
            vb->size += 16;
        } else {
            ArrayBuffer_putFloat4(vb, x, y, z, w);
        }
    }
    int index = renderer->geometry.vertices.position++;
    GLRenderer_addArrayElement(renderer, index);
}

static inline void put_short_fast(ArrayBuffer* ab, short value) {
    if (ab->size + 2 <= ab->capacity) {
        *(short*)(ab->buffer + ab->size) = value;
        ab->size += 2;
    } else {
        ArrayBuffer_putShort(ab, value);
    }
}

void GLRenderer_addArrayElement(GLRenderer* renderer, int index) {
    if (!renderer->activeMesh) return;

    ArrayBuffer* ib = &renderer->geometry.indices;
    put_short_fast(ib, (short)index);
    ib->position++;
    renderer->activeMesh->indexCount++;

    switch (renderer->activeMesh->mode) {
        case GL_QUADS:
            if ((renderer->activeMesh->indexCount & 3) == 0) {
                int last = ib->position - 1;
                short* indices = (short*)ib->buffer;
                /* Appending can realloc the index buffer. Read both first. */
                short a = indices[last-3], b = indices[last-1];
                put_short_fast(ib, a);
                put_short_fast(ib, b);
                ib->position += 2;
            }
            break;
        case GL_TRIANGLE_STRIP:
        case GL_QUAD_STRIP:
            if (renderer->activeMesh->indexCount > 3) {
                int last = renderer->geometry.indices.position - 1;
                short* indices = (short*)renderer->geometry.indices.buffer;
                int first = renderer->activeMesh->end;
                short index1 = renderer->activeMesh->indexCount > 4 ? indices[MAX(first+2, last-6)] : indices[last-2];
                short index2 = renderer->activeMesh->indexCount > 4 ? indices[MAX(first+2, last-3)] : indices[last-1];

                if (renderer->activeMesh->indexCount % 2 == 0) {
                    ArrayBuffer_putShort(&renderer->geometry.indices, index2);
                    ArrayBuffer_putShort(&renderer->geometry.indices, index1);
                }
                else {
                    ArrayBuffer_putShort(&renderer->geometry.indices, index1);
                    ArrayBuffer_putShort(&renderer->geometry.indices, index2);
                }
                renderer->geometry.indices.position += 2;
            }
            break;
        case GL_TRIANGLE_FAN:
        case GL_POLYGON:
            if (renderer->activeMesh->indexCount > 3) {
                int last = renderer->geometry.indices.position - 1;
                short* indices = (short*)renderer->geometry.indices.buffer;
                int first = renderer->activeMesh->end;
                short index2 = renderer->activeMesh->indexCount > 4 ? indices[MAX(first+2, last-3)] : indices[last-1];

                ArrayBuffer_putShort(&renderer->geometry.indices, indices[first]);
                ArrayBuffer_putShort(&renderer->geometry.indices, index2);
                renderer->geometry.indices.position += 2;
            }
            break;
    }
}

bool GLRenderer_scissorEnabled(GLRenderer* renderer) {
    if (!renderer->scissorTestKnown) {
        renderer->scissorTest = glIsEnabled(GL_SCISSOR_TEST) != 0;
        renderer->scissorTestKnown = true;
    }
    return renderer->scissorTest;
}

void GLRenderer_setCapabilityState(GLRenderer* renderer, GLenum cap, bool state, int index) {
    if(cap>=GL_TEXTURE_GEN_S && cap<=GL_TEXTURE_GEN_Q) {
        unsigned bit=1u<<(cap-GL_TEXTURE_GEN_S);
        GLTexGen* gen=&renderer->state.texGen[renderer->clientState.activeTexture];
        if(state)gen->enabled|=bit;else gen->enabled&=~bit;
        return;
    }
    /* These core GLES capabilities are changed only through this function.
       Indexed state (including blend) and temporary presentation scissoring
       deliberately stay outside this cache. An unknown cap must still reach
       normal validation and produce its error on every invocation. */
    uint32_t bit = 0;
    if (index < 0) switch (cap) {
        case GL_DEPTH_TEST: bit = 1u << 0; break;
        case GL_CULL_FACE: bit = 1u << 1; break;
        case GL_STENCIL_TEST: bit = 1u << 2; break;
        case GL_DITHER: bit = 1u << 3; break;
        case GL_POLYGON_OFFSET_FILL: bit = 1u << 4; break;
        case GL_SAMPLE_ALPHA_TO_COVERAGE: bit = 1u << 5; break;
        case GL_SAMPLE_COVERAGE: bit = 1u << 6; break;
    }
    if (bit) {
        if ((renderer->capabilitiesKnown & bit) &&
            !!(renderer->capabilitiesEnabled & bit) == state)
            return;
        if (state) glEnable(cap); else glDisable(cap);
        renderer->capabilitiesKnown |= bit;
        if (state) renderer->capabilitiesEnabled |= bit;
        else renderer->capabilitiesEnabled &= ~bit;
        return;
    }
    switch (cap) {
        case GL_BLEND:
            if (renderer->blendEnabledKnown && renderer->blendEnabled == state) break;
            if (state) glEnable(cap); else glDisable(cap);
            renderer->blendEnabledKnown = true;
            renderer->blendEnabled = state;
            break;
        case GL_SCISSOR_TEST:
            if (renderer->scissorTestKnown && renderer->scissorTest == state) break;
            if (state) glEnable(cap); else glDisable(cap);
            renderer->scissorTestKnown = true;
            renderer->scissorTest = state;
            break;
        case GL_LIGHTING:
            renderer->state.lighting = state;
            break;
        case GL_COLOR_MATERIAL:
            renderer->state.colorMaterial.enabled = state;
            break;
        case GL_ALPHA_TEST:
            renderer->state.alphaTest.enabled = state;
            break;
        case GL_TEXTURE_1D:
        case GL_TEXTURE_2D:
        case GL_TEXTURE_3D:
        case GL_TEXTURE_CUBE_MAP:
        case GL_TEXTURE_RECTANGLE: {
            uint8_t activeTexture = renderer->clientState.activeTexture;
            if (state) BITMASK_SET(renderer->state.enabledTextures[activeTexture], getTexTargetFlag(cap));
            else BITMASK_UNSET(renderer->state.enabledTextures[activeTexture], getTexTargetFlag(cap));
            break;
        }
        case GL_COLOR_SUM:
            renderer->state.colorSum = state;
            break;
        case GL_FOG:
            renderer->state.fog.enabled = state;
            break;
        case GL_POINT_SMOOTH:
            renderer->state.point.smooth = state;
            break;
        case GL_POINT_SPRITE:
            renderer->state.point.sprite = state;
            break;
        case GL_LINE_SMOOTH:
        case GL_LINE_STIPPLE:
        case GL_POLYGON_STIPPLE:
        case GL_POLYGON_OFFSET_LINE:
        case GL_VERTEX_PROGRAM_POINT_SIZE:
        case GL_NORMALIZE:
        case GL_TEXTURE_CUBE_MAP_SEAMLESS:
            break;
        case GL_DEPTH_CLAMP:
            if (renderer->host.depthClamp) {
                if (state) glEnable(cap);
                else glDisable(cap);
            } else if (!renderer->apiError) renderer->apiError = GL_INVALID_ENUM;
            break;
        case GL_VERTEX_PROGRAM_ARB:
        case GL_FRAGMENT_PROGRAM_ARB:
        case GL_VERTEX_PROGRAM_TWO_SIDE:
            renderer->state.enabledARBPrograms[indexOfGLTarget(cap)] = state;
            break;
        case GL_PRIMITIVE_RESTART:
            renderer->state.primitiveRestart = state;
            break;
        case GL_PRIMITIVE_RESTART_FIXED_INDEX:
            renderer->state.primitiveRestartFixed = state;
            break;
        default:
            if (cap >= GL_LIGHT0 && cap <= GL_LIGHT7) {
                GLRenderer_setLightParams(renderer, cap, GL_LIGHTING, &state);
                return;
            }
            if ((cap >= GL_TEXTURE_GEN_S && cap <= GL_TEXTURE_GEN_Q) || (cap >= GL_CLIP_PLANE0 && cap <= GL_CLIP_PLANE5)) {
                if (state) println("gladio:setCapabilityState: unimplemented cap %x", cap);
                return;
            }

            if (index != -1) {
                if (state) glEnablei(cap, index);
                else glDisablei(cap, index);
            }
            else if (state) glEnable(cap);
            else glDisable(cap);
            break;
    }
}

void GLRenderer_setMaterialParams(GLRenderer* renderer, GLenum face, GLenum pname, void* params) {
    initMaterials(renderer);

    for (int i = 0; i < 2; i++) {
        if ((face == GL_FRONT && i == 0) || (face == GL_BACK && i == 1) || face == GL_FRONT_AND_BACK) {
            GLMaterial* material = &renderer->materials[i];
            switch (pname) {
                case GL_AMBIENT:
                    memcpy(material->ambient, params, sizeof(material->ambient));
                    break;
                case GL_DIFFUSE:
                    memcpy(material->diffuse, params, sizeof(material->diffuse));
                    material->alpha = ((float*)params)[3];
                    break;
                case GL_SPECULAR:
                    memcpy(material->specular, params, 3 * sizeof(float));
                    material->specularAlpha = ((float*)params)[3];
                    break;
                case GL_EMISSION:
                    memcpy(material->emission, params, sizeof(material->emission));
                    break;
                case GL_SHININESS:
                    material->specular[3] = *(float*)params;
                    break;
                case GL_AMBIENT_AND_DIFFUSE:
                    memcpy(material->ambient, params, sizeof(material->ambient));
                    memcpy(material->diffuse, params, sizeof(material->diffuse));
                    material->alpha = ((float*)params)[3];
                    break;
            }
        }
    }
}

void GLRenderer_setLightParams(GLRenderer* renderer, GLenum id, GLenum pname, void* params) {
    int index = id - GL_LIGHT0;
    GLLight* light = index < MAX_LIGHTS ? &renderer->lights[index] : NULL;
    if (!light) return;

    switch (pname) {
        case GL_POSITION: {
            memcpy(light->position, params, sizeof(light->position));
            float* modelViewMatrix = GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX);
            // GL transforms positions (w != 0) and directions (w == 0) into eye space with the
            // current modelview matrix; directions use its upper 3x3 part, not the inverse
            if (light->position[3] != 0.0f) {
                vec3_apply_mat4(light->position, modelViewMatrix);
            }
            else vec3_transform_direction(light->position, modelViewMatrix);
            break;
        }
        case GL_AMBIENT:
            memcpy(light->ambient, params, sizeof(light->ambient));
            break;
        case GL_DIFFUSE:
            memcpy(light->diffuse, params, sizeof(light->diffuse));
            break;
        case GL_SPECULAR:
            memcpy(light->specular, params, sizeof(light->specular));
            break;
        case GL_LIGHTING:
            light->enabled = *(bool*)params;
            break;
        case GL_CONSTANT_ATTENUATION:
            light->attenuation[0] = *(float*)params;
            break;
        case GL_LINEAR_ATTENUATION:
            light->attenuation[1] = *(float*)params;
            break;
        case GL_QUADRATIC_ATTENUATION:
            light->attenuation[2] = *(float*)params;
            break;
        case GL_SPOT_CUTOFF:
            light->spotCutoffExponent[0] = TO_RADIANS(*(float*)params);
            break;
        case GL_SPOT_EXPONENT:
            light->spotCutoffExponent[1] = *(float*)params;
            break;
        case GL_SPOT_DIRECTION: {
            memcpy(light->spotDirection, params, sizeof(light->spotDirection));
            float* modelViewMatrix = GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX);
            vec3_transform_direction(light->spotDirection, modelViewMatrix);
            break;
        }
    }
}

void GLRenderer_setLightModelParams(GLRenderer* renderer, GLenum pname, GLfloat* params) {
    switch (pname) {
        case GL_LIGHT_MODEL_AMBIENT:
            memcpy(renderer->state.lightModelAmbient, params, sizeof(renderer->state.lightModelAmbient));
            break;
        case GL_LIGHT_MODEL_TWO_SIDE:
            renderer->state.lightModelTwoSide = params[0] != 0.0f;
            break;
        case GL_LIGHT_MODEL_LOCAL_VIEWER:
        case GL_LIGHT_MODEL_COLOR_CONTROL:
            break;
        default:
            println("gladio:setLightModelParams: unimplemented pname %x", pname);
            break;
    }
}

void GLRenderer_setTexEnvParams(GLRenderer* renderer, GLenum target, GLenum pname, float* params) {
    int activeTexture = renderer->clientState.activeTexture;
    TexEnv* texEnv = &renderer->state.texEnv[activeTexture];
    switch (pname) {
        case GL_TEXTURE_ENV_MODE: {
            GLenum param = (GLenum)params[0];
            if (param == GL_MODULATE ||
                param == GL_REPLACE ||
                param == GL_DECAL ||
                param == GL_BLEND ||
                param == GL_INTERPOLATE ||
                param == GL_ADD ||
                param == GL_COMBINE) {
                if (param == GL_BLEND) param = GL_INTERPOLATE;
                texEnv->mode = param;
            }
            break;
        }
        case GL_TEXTURE_ENV_COLOR:
            memcpy(texEnv->color, params, sizeof(texEnv->color));
            break;
        case GL_RGB_SCALE:
            texEnv->rgbaScale[0] = params[0];
            break;
        case GL_ALPHA_SCALE:
            texEnv->rgbaScale[1] = params[0];
            break;
        case GL_COMBINE_RGB:
            texEnv->combineRGBA[0] = (GLenum)params[0];
            break;
        case GL_COMBINE_ALPHA:
            texEnv->combineRGBA[1] = (GLenum)params[0];
            break;
        case GL_SOURCE0_RGB:
            texEnv->sourceRGBA[0] = (GLenum)params[0];
            break;
        case GL_SOURCE1_RGB:
            texEnv->sourceRGBA[1] = (GLenum)params[0];
            break;
        case GL_SOURCE0_ALPHA:
            texEnv->sourceRGBA[2] = (GLenum)params[0];
            break;
        case GL_SOURCE1_ALPHA:
            texEnv->sourceRGBA[3] = (GLenum)params[0];
            break;
        case GL_SOURCE2_RGB:
            texEnv->sourceRGBA2[0] = (GLenum)params[0];
            break;
        case GL_SOURCE2_ALPHA:
            texEnv->sourceRGBA2[1] = (GLenum)params[0];
            break;
        case GL_OPERAND0_RGB:
            texEnv->operandRGBA[0] = (GLenum)params[0];
            break;
        case GL_OPERAND1_RGB:
            texEnv->operandRGBA[1] = (GLenum)params[0];
            break;
        case GL_OPERAND0_ALPHA:
            texEnv->operandRGBA[2] = (GLenum)params[0];
            break;
        case GL_OPERAND1_ALPHA:
            texEnv->operandRGBA[3] = (GLenum)params[0];
            break;
        case GL_OPERAND2_RGB:
            texEnv->operandRGBA2[0] = (GLenum)params[0];
            break;
        case GL_OPERAND2_ALPHA:
            texEnv->operandRGBA2[1] = (GLenum)params[0];
            break;
        case GL_TEXTURE_LOD_BIAS:
            texEnv->lodBias = params[0];
            break;
        default:
            println("gladio:setTexEnvParams: unimplemented pname %x", pname);
            break;
    }
}

void GLRenderer_setFogParams(GLRenderer* renderer, GLenum pname, GLfloat* params) {
    switch (pname) {
        case GL_FOG_COORDINATE_SOURCE:
            if (params[0] == GL_FOG_COORDINATE || params[0] == GL_FRAGMENT_DEPTH)
                renderer->state.fogCoordSource = (GLenum)params[0];
            else if (!renderer->apiError) renderer->apiError = GL_INVALID_ENUM;
            break;
        case GL_FOG_MODE:
            renderer->state.fog.mode = (GLenum)params[0];
            break;
        case GL_FOG_DENSITY:
            renderer->state.fog.density = params[0];
            break;
        case GL_FOG_START:
            renderer->state.fog.start = params[0];
            break;
        case GL_FOG_END:
            renderer->state.fog.end = params[0];
            break;
        case GL_FOG_COLOR:
            memcpy(renderer->state.fog.color, params, sizeof(renderer->state.fog.color));
            break;
        default:
            println("gladio:setFogParams: unimplemented pname %x", pname);
            break;
    }
}

void GLRenderer_setPointParams(GLRenderer* renderer, GLenum pname, void* params) {
    switch (pname) {
        case GL_POINT_SIZE_MIN:
            renderer->state.point.sizeMin = *(float*)(params);
            break;
        case GL_POINT_SIZE_MAX:
            renderer->state.point.sizeMax = *(float*)(params);
            break;
        case GL_POINT_FADE_THRESHOLD_SIZE:
            renderer->state.point.fadeThresholdSize = *(float*)(params);
            break;
        case GL_POINT_DISTANCE_ATTENUATION:
            memcpy(renderer->state.point.distanceAttenuation, params, sizeof(renderer->state.point.distanceAttenuation));
            break;
        case GL_POINT_SPRITE_COORD_ORIGIN:
            renderer->state.point.spriteCoordOrigin = *(int*)(params);
            break;
        default:
            println("gladio:setPointParams: unimplemented pname %x", pname);
            break;
    }
}

void GLRenderer_destroy(GLRenderer* renderer) {
    if (!renderer) return;
    GLRenderer_profileError(renderer, "context-destroy");
    GLRenderer_profileReport(renderer);
    free(renderer->extensions);
    SparseArray_free(&renderer->namedQueries,true);
    free(renderer->indexScratch);
    free(renderer->vertexScratch);
    if(renderer->legacyFastVAO)glDeleteVertexArrays(1,&renderer->legacyFastVAO);
    if(renderer->quadIndexBuffer)glDeleteBuffers(1,&renderer->quadIndexBuffer);
    GLRenderer_destroyPersistentStreams(renderer);
    glDeleteBuffers(ARRAY_SIZE(renderer->bufferIds), renderer->bufferIds);
    glDeleteBuffers(MAX_GENERIC_VERTEX_ATTRIBS,renderer->streamBuffers);

    GLVertexArrayObject_delete(&renderer->clientState, 0);
    GLRenderer_resetFrameCount(renderer);

    if (renderer->circleTexture > 0) {
        glDeleteTextures(1, &renderer->circleTexture);
        renderer->circleTexture = 0;
    }

    for (int i = 0; i < renderer->materialMap.size; i++) {
        ShaderMaterial* material = renderer->materialMap.entries[i].value;
        if (material) ShaderMaterial_destroy(material);
    }
    SparseArray_free(&renderer->materialMap, false);
    MEMFREE(renderer->materials);

    ArrayBuffer_free(&renderer->geometry.indices);
    ArrayBuffer_free(&renderer->geometry.vertices);
    ArrayBuffer_free(&renderer->geometry.colors);
    ArrayBuffer_free(&renderer->geometry.normals);
    ArrayBuffer_free(&renderer->geometry.secondaryColors);
    ArrayBuffer_free(&renderer->geometry.fogCoords);

    for (int i = 0; i < MAX_TEXTURES; i++) {
        ArrayBuffer_free(&renderer->geometry.texCoords[i]);
    }

    ArrayList_free(&renderer->attribStacks, true);
    ArrayDeque_free(&renderer->meshes, true);

    if (renderer->raster) {
        glDeleteTextures(1, &renderer->raster->textureId);
        free(renderer->raster);
    }
}

static GLint gd_unclip_y(int height, GLint y, GLint extent) {
    if (!height) return y;
    return height - y - extent;
}
static void gd_put_int(void* params, GLenum type, int i, GLint v) {
    if (!params) return;
    if (type == GL_FLOAT) ((GLfloat*)params)[i] = (GLfloat)v;
    else if (type == GL_BOOL) ((GLboolean*)params)[i] = v ? GL_TRUE : GL_FALSE;
    else ((GLint*)params)[i] = v;
}
static void gd_put_float(void* params, GLenum type, int i, GLfloat v) {
    if (!params) return;
    if (type == GL_BOOL) ((GLboolean*)params)[i] = v != 0.0f ? GL_TRUE : GL_FALSE;
    else if (type == GL_INT) ((GLint*)params)[i] = (GLint)v;
    else ((GLfloat*)params)[i] = v;
}
static void gd_put_bool(void* params, GLenum type, int i, bool v) {
    gd_put_int(params, type, i, v ? 1 : 0);
}
static void gd_query_driver_param(GLenum pname, GLenum type, void* params) {
    if (!params) return;
    if (type == GL_FLOAT) glGetFloatv(pname, params);
    else if (type == GL_BOOL) glGetBooleanv(pname, params);
    else glGetIntegerv(pname, params);
}

int GLRenderer_getParamsv(GLRenderer* renderer, GLenum pname, GLenum type, void* params) {
    int paramSize = type == GL_BOOL ? sizeof(GLboolean) : sizeof(GLint);
    if(pname>=GL_TEXTURE_GEN_S&&pname<=GL_TEXTURE_GEN_Q) {
        unsigned enabled=!!(renderer->state.texGen[renderer->clientState.activeTexture].enabled&(1u<<(pname-GL_TEXTURE_GEN_S)));
        if(params){if(type==GL_BOOL)*(GLboolean*)params=enabled;else if(type==GL_FLOAT)*(GLfloat*)params=enabled;else *(GLint*)params=enabled;}
        return paramSize;
    }

    switch (pname) {
        case GL_PROJECTION_MATRIX:
            if (params) memcpy(params, GLRenderer_getMatrixFromStack(renderer, PROJECTION_MATRIX_INDEX), MAT4_SIZE);
            paramSize = MAT4_SIZE;
            break;
        case GL_MODELVIEW_MATRIX:
            if (params) memcpy(params, GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX), MAT4_SIZE);
            paramSize = MAT4_SIZE;
            break;
        case GL_TEXTURE_MATRIX:
            if (params) memcpy(params, GLRenderer_getMatrixFromStack(renderer, TEXTURE_MATRIX_INDEX), MAT4_SIZE);
            paramSize = MAT4_SIZE;
            break;
        case GL_MATRIX_MODE: {
            // not part of OpenGL ES: the driver rejects the query and the reply would be uninitialized
            GLenum mode = GL_MODELVIEW + renderer->matrixIndex;
            if (params) {
                if (type == GL_FLOAT) *(GLfloat*)params = (GLfloat)mode;
                else if (type == GL_BOOL) *(GLboolean*)params = GL_TRUE;
                else *(GLint*)params = (GLint)mode;
            }
            break;
        }
        case GL_MAX_PROJECTION_STACK_DEPTH:
        case GL_MAX_TEXTURE_STACK_DEPTH:
            if (params) *(GLint*)params = 2;
            break;
        case GL_MAX_MODELVIEW_STACK_DEPTH:
            if (params) *(GLint*)params = 32;
            break;
        case GL_MAX_LIGHTS:
            if (params) *(GLint*)params = MAX_LIGHTS;
            break;
        case GL_MAX_CLIP_PLANES:
            if (params) *(GLint*)params = 6;
            break;
        case GL_NUM_EXTENSIONS:
            if (params) getGLExtensions(params);
            break;
        case GL_STEREO:
            if (params) *(GLboolean*)params = 0;
            paramSize = sizeof(GLboolean);
            break;
        case GL_AUX_BUFFERS:
            if (params) *(GLint*)params = 0;
            break;
        case GL_MAX_TEXTURE_UNITS:
        case GL_MAX_TEXTURE_COORDS:
        case GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS:
        case GL_MAX_TEXTURE_IMAGE_UNITS:
            if (params) *(GLint*)params = MAX_TEXTURES;
            break;
        case GL_MAX_RECTANGLE_TEXTURE_SIZE:
        case GL_MAX_TEXTURE_SIZE:
            if (params) *(GLint*)params = 4096;
            break;
        case GL_FOG:
            if (params) *(GLboolean*)params = renderer->state.fog.enabled;
            paramSize = sizeof(GLboolean);
            break;
        case GL_FOG_COLOR:
            if (params) memcpy(params, renderer->state.fog.color, sizeof(renderer->state.fog.color));
            paramSize = sizeof(renderer->state.fog.color);
            break;
        case GL_FOG_DENSITY:
            if (params) *(GLfloat*)params = renderer->state.fog.density;
            break;
        case GL_FOG_START:
            if (params) *(GLfloat*)params = renderer->state.fog.start;
            break;
        case GL_FOG_END:
            if (params) *(GLfloat*)params = renderer->state.fog.end;
            break;
        case GL_FOG_MODE:
            if (params) *(GLfloat*)params = renderer->state.fog.mode;
            break;
        case GL_CONTEXT_PROFILE_MASK:
            if (params) *(GLint*)params = (GL_CONTEXT_CORE_PROFILE_BIT | GL_CONTEXT_COMPATIBILITY_PROFILE_BIT);
            break;
        case GL_SHADE_MODEL:
            if (params) *(GLint*)params = renderer->state.shadeModel;
            break;
        case GL_LIGHTING:
            if (params) *(GLboolean*)params = renderer->state.lighting;
            paramSize = sizeof(GLboolean);
            break;
        case GL_COLOR_MATERIAL:
            if (params) *(GLboolean*)params = renderer->state.colorMaterial.enabled;
            paramSize = sizeof(GLboolean);
            break;
        case GL_MAJOR_VERSION:
        case GL_MINOR_VERSION:
            if (params) {
                int version[2];
                sscanf(GL_STRING_VERSION, "%d.%d", &version[0], &version[1]);
                *(GLint*)params = version[pname - GL_MAJOR_VERSION];
            }
            break;
        case GL_LINE_SMOOTH:
        case GL_LINE_STIPPLE:
        case GL_POLYGON_STIPPLE:
        case GL_POLYGON_OFFSET_LINE:
        case GL_POINT_SPRITE:
        case GL_POINT_SMOOTH:
        case GL_VERTEX_PROGRAM_POINT_SIZE:
        case GL_NORMALIZE:
        case GL_DOUBLEBUFFER:
            if (params) *(GLboolean*)params = 0;
            paramSize = sizeof(GLboolean);
            break;
        case GL_ALPHA_TEST:
            if (params) *(GLboolean*)params = renderer->state.alphaTest.enabled;
            paramSize = sizeof(GLboolean);
            break;
        case GL_ALPHA_TEST_REF:
            if (params) *(GLfloat*)params = renderer->state.alphaTest.ref;
            break;
        case GL_ALPHA_TEST_FUNC:
            if (params) *(GLint*)params = renderer->state.alphaTest.func;
            break;
        case GL_CURRENT_COLOR:
            if (params) memcpy(params, renderer->state.color, sizeof(renderer->state.color));
            paramSize = sizeof(renderer->state.color);
            break;
        case GL_CURRENT_SECONDARY_COLOR:
            if (params) memcpy(params, renderer->state.secondaryColor, sizeof(renderer->state.secondaryColor));
            paramSize = sizeof(renderer->state.secondaryColor);
            break;
        case GL_CURRENT_FOG_COORDINATE:
            if (params) *(GLfloat*)params = renderer->state.fogCoord;
            break;
        case GL_CURRENT_NORMAL:
            if (params) memcpy(params, renderer->state.normal, sizeof(renderer->state.normal));
            paramSize = sizeof(renderer->state.normal);
            break;
        case GL_CURRENT_TEXTURE_COORDS:
            if (params) {
                uint8_t activeTexCoord = renderer->clientState.activeTexCoord;
                memcpy(params, renderer->state.texCoords[activeTexCoord], sizeof(renderer->state.texCoords[0]));
            }
            paramSize = sizeof(renderer->state.texCoords[0]);
            break;
        case GL_CLAMP_READ_COLOR:
            if (params) *(GLint*)params = renderer->state.clampReadColor;
            break;
        case GL_PROGRAM_ERROR_POSITION_ARB:
            if (params) *(GLint*)params = -1;
            break;
        case GL_TEXTURE_BINDING_1D:
        case GL_TEXTURE_BINDING_2D:
        case GL_TEXTURE_BINDING_3D:
        case GL_TEXTURE_BINDING_CUBE_MAP:
            if (params) *(GLuint*)params = GLTexture_getBindingId(getTexTargetForBinding(pname));
            break;
        case GL_TEXTURE_1D:
        case GL_TEXTURE_2D:
        case GL_TEXTURE_3D:
        case GL_TEXTURE_CUBE_MAP:
        case GL_TEXTURE_RECTANGLE: {
            uint8_t activeTexture = renderer->clientState.activeTexture;
            uint8_t flags = renderer->state.enabledTextures[activeTexture];
            if (params) *(GLboolean*)params = (flags & getTexTargetFlag(pname)) ? GL_TRUE : GL_FALSE;
            paramSize = sizeof(GLboolean);
            break;
        }
        case GL_ACTIVE_TEXTURE:
            if (params) *(GLenum*)params = GL_TEXTURE0 + renderer->clientState.activeTexture;
            break;
        case GL_BLEND:
            if (!renderer->blendEnabledKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_bool(params, type, 0, renderer->blendEnabled);
            paramSize = sizeof(GLboolean);
            break;
        case GL_DEPTH_TEST:
        case GL_CULL_FACE:
        case GL_STENCIL_TEST: {
            uint32_t bit = pname == GL_DEPTH_TEST ? 1u : pname == GL_CULL_FACE ? 2u : 4u;
            if (!(renderer->capabilitiesKnown & bit)) { gd_query_driver_param(pname, type, params); break; }
            gd_put_bool(params, type, 0, (renderer->capabilitiesEnabled & bit) != 0);
            paramSize = sizeof(GLboolean);
            break;
        }
        case GL_SCISSOR_TEST:
            if (!renderer->scissorTestKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_bool(params, type, 0, renderer->scissorTest);
            paramSize = sizeof(GLboolean);
            break;
        case GL_BLEND_SRC:
        case GL_BLEND_SRC_RGB:
            if (!renderer->blendFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->blendSrc);
            break;
        case GL_BLEND_DST:
        case GL_BLEND_DST_RGB:
            if (!renderer->blendFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->blendDst);
            break;
        case GL_DEPTH_FUNC:
            if (!renderer->depthFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->depthFuncCache);
            break;
        case GL_DEPTH_WRITEMASK:
            if (!renderer->depthMaskKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_bool(params, type, 0, renderer->depthMask);
            paramSize = sizeof(GLboolean);
            break;
        case GL_DEPTH_CLEAR_VALUE:
            if (!renderer->clearDepthKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_float(params, type, 0, renderer->clearDepthCache);
            break;
        case GL_DEPTH_RANGE:
            if (!renderer->depthRangeKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_float(params, type, 0, renderer->depthRangeCache[0]);
            gd_put_float(params, type, 1, renderer->depthRangeCache[1]);
            paramSize = 2 * sizeof(GLfloat);
            break;
        case GL_VIEWPORT:
            if (!renderer->vpKnown) {
                GLint v[4]; glGetIntegerv(pname, v); v[1] = gd_unclip_y(renderer->clipHeight, v[1], v[3]);
                for (int i = 0; i < 4; i++) gd_put_int(params, type, i, v[i]);
                paramSize = 4 * sizeof(GLint);
                break;
            }
            gd_put_int(params, type, 0, renderer->vpCache[0]);
            gd_put_int(params, type, 1, gd_unclip_y(renderer->clipHeight, renderer->vpCache[1], renderer->vpCache[3]));
            gd_put_int(params, type, 2, renderer->vpCache[2]);
            gd_put_int(params, type, 3, renderer->vpCache[3]);
            paramSize = 4 * sizeof(GLint);
            break;
        case GL_SCISSOR_BOX:
            if (!renderer->scissorKnown) {
                GLint v[4]; glGetIntegerv(pname, v); v[1] = gd_unclip_y(renderer->clipHeight, v[1], v[3]);
                for (int i = 0; i < 4; i++) gd_put_int(params, type, i, v[i]);
                paramSize = 4 * sizeof(GLint);
                break;
            }
            gd_put_int(params, type, 0, renderer->scissorCache[0]);
            gd_put_int(params, type, 1, gd_unclip_y(renderer->clipHeight, renderer->scissorCache[1], renderer->scissorCache[3]));
            gd_put_int(params, type, 2, renderer->scissorCache[2]);
            gd_put_int(params, type, 3, renderer->scissorCache[3]);
            paramSize = 4 * sizeof(GLint);
            break;
        case GL_COLOR_CLEAR_VALUE:
            if (!renderer->clearColorKnown) { gd_query_driver_param(pname, type, params); break; }
            for (int i = 0; i < 4; i++) gd_put_float(params, type, i, renderer->clearColorCache[i]);
            paramSize = 4 * sizeof(GLfloat);
            break;
        case GL_COLOR_WRITEMASK:
            if (!renderer->colorMaskKnown) { gd_query_driver_param(pname, type, params); break; }
            for (int i = 0; i < 4; i++) gd_put_bool(params, type, i, renderer->colorMaskCache[i] != 0);
            paramSize = 4 * sizeof(GLboolean);
            break;
        case GL_STENCIL_FUNC:
            if (!renderer->stencilFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->stencilFuncCache);
            break;
        case GL_STENCIL_REF:
            if (!renderer->stencilFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, renderer->stencilRefCache);
            break;
        case GL_STENCIL_VALUE_MASK:
            if (!renderer->stencilFuncKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, renderer->stencilReadMaskCache);
            break;
        case GL_STENCIL_WRITEMASK:
            if (!renderer->stencilWriteMaskKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, renderer->stencilWriteMaskCache);
            break;
        case GL_STENCIL_FAIL:
            if (!renderer->stencilOpKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->stencilFailCache);
            break;
        case GL_STENCIL_PASS_DEPTH_FAIL:
            if (!renderer->stencilOpKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->stencilZFailCache);
            break;
        case GL_STENCIL_PASS_DEPTH_PASS:
            if (!renderer->stencilOpKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, (GLint)renderer->stencilZPassCache);
            break;
        case GL_STENCIL_CLEAR_VALUE:
            if (!renderer->stencilClearKnown) { gd_query_driver_param(pname, type, params); break; }
            gd_put_int(params, type, 0, renderer->stencilClearCache);
            break;
        default:
            if (pname == GL_POINT_SIZE_RANGE) pname = GL_ALIASED_POINT_SIZE_RANGE;
            if (pname >= GL_LIGHT0 && pname <= GL_LIGHT7) {
                int index = pname - GL_LIGHT0;
                if (params) *(GLboolean*)params = index < MAX_LIGHTS ? renderer->lights[index].enabled : 0;
                paramSize = sizeof(GLboolean);
                break;
            }

            switch (pname) {
                case GL_COLOR_WRITEMASK:
                    paramSize = 4 * sizeof(GLboolean);
                    break;
                case GL_DEPTH_RANGE:
                case GL_ALIASED_POINT_SIZE_RANGE:
                case GL_ALIASED_LINE_WIDTH_RANGE:
                    paramSize = 2 * sizeof(GLfloat);
                    break;
                case GL_SCISSOR_BOX:
                case GL_VIEWPORT:
                case GL_BLEND_COLOR:
                case GL_COLOR_CLEAR_VALUE:
                    paramSize = 4 * sizeof(GLint);
                    break;
            }

            switch (type) {
                case GL_FLOAT:
                    if (params) glGetFloatv(pname, params);
                    break;
                case GL_BOOL:
                    if (params) glGetBooleanv(pname, params);
                    break;
                case GL_INT:
                    if (params) glGetIntegerv(pname, params);
                    break;
            }

            if (params && (pname == GL_FRAMEBUFFER_BINDING ||
                           pname == GL_DRAW_FRAMEBUFFER_BINDING ||
                           pname == GL_READ_FRAMEBUFFER_BINDING)) {
                int framebuffer = *(GLint*)params;
                if (framebuffer == renderer->displayBuffer) {
                    *(GLint*)params = 0;
                }
            }
            break;
    }

    return paramSize;
}

void GLRenderer_setPixelZoom(GLRenderer* renderer, GLfloat xfactor, GLfloat yfactor) {
    initRaster(renderer);

    renderer->raster->pixelZoom[0] = xfactor;
    renderer->raster->pixelZoom[1] = yfactor;
}

void GLRenderer_setRasterPos(GLRenderer* renderer, bool transform, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
    initRaster(renderer);

    float* projMatrix = GLRenderer_getMatrixFromStack(renderer, PROJECTION_MATRIX_INDEX);
    float* modelViewMatrix = GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX);
    float* rasterPos = renderer->raster->position;

    if (transform) {
        rasterPos[0] = x;
        rasterPos[1] = y;
        rasterPos[2] = z;
        rasterPos[3] = w;

        vec3_apply_mat4(rasterPos, modelViewMatrix);
        vec3_apply_mat4(rasterPos, projMatrix);

        float dist = (rasterPos[3] == 0.0F) ? 1.0f : 1.0f / rasterPos[3];
        rasterPos[0] *= dist;
        rasterPos[1] *= dist;
        rasterPos[2] *= dist;

        float halfWidth = renderer->displaySize[0] * 0.5f;
        float halfHeight = renderer->displaySize[1] * 0.5f;
        rasterPos[0] = rasterPos[0] * halfWidth + halfWidth;
        rasterPos[1] = rasterPos[1] * halfHeight + halfHeight;
    }
    else {
        rasterPos[0] = x;
        rasterPos[1] = y;
        rasterPos[2] = z;
        rasterPos[3] = w;
    }
}

void GLRenderer_drawPixels(GLRenderer* renderer, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels) {
    GLRenderer_restoreImmediateState(renderer);
    GLint internalformat = GL_NONE;
    convertTexImageFormat(GL_TEXTURE_2D, &internalformat, &format, &type, NULL, 0);

    initRaster(renderer);

    GLboolean oldEnabled;
    GLRenderer_getParamsv(renderer, GL_TEXTURE_2D, GL_BOOL, &oldEnabled);
    GLRenderer_setCapabilityState(renderer, GL_TEXTURE_2D, true, -1);

    GLenum oldActiveTexture;
    GLRenderer_getParamsv(renderer, GL_ACTIVE_TEXTURE, GL_BOOL, &oldActiveTexture);
    GLTexture_setActiveUnit(GL_TEXTURE0);

    GLRaster* raster = renderer->raster;
    glBindTexture(GL_TEXTURE_2D, raster->textureId);
    /* TBDR: reallocate the raster texture only when its shape or format changes.
       A fresh glTexImage2D every glDrawPixels throws away the tile memory. */
    if (raster->textureWidth != width || raster->textureHeight != height ||
        raster->textureFormat != internalformat) {
        glTexImage2D(GL_TEXTURE_2D, 0, internalformat, width, height, 0, format, type, pixels);
        raster->textureWidth = width;
        raster->textureHeight = height;
        raster->textureFormat = internalformat;
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, format, type, pixels);
    }

    ArrayBuffer_rewind(&raster->quad.vertices);
    ArrayBuffer_rewind(&raster->quad.texCoords);

    const float* rasterPos = renderer->raster->position;
    const float x0 = rasterPos[0] / (float)renderer->displaySize[0] * 2.0f - 1.0f;
    const float y0 = rasterPos[1] / (float)renderer->displaySize[1] * 2.0f - 1.0f;
    const float x1 = (rasterPos[0] + width * raster->pixelZoom[0]) / (float)renderer->displaySize[0] * 2.0f - 1.0f;
    const float y1 = (rasterPos[1] + height * raster->pixelZoom[1]) / (float)renderer->displaySize[1] * 2.0f - 1.0f;

    ArrayBuffer_putFloat4(&raster->quad.vertices, x0, y0, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.texCoords, 0.0f, 0.0f, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.vertices, x0, y1, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.texCoords, 0.0f, 1.0f, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.vertices, x1, y0, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.texCoords, 1.0f, 0.0f, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.vertices, x1, y1, 0.0f, 1.0f);
    ArrayBuffer_putFloat4(&raster->quad.texCoords, 1.0f, 1.0f, 0.0f, 1.0f);

    MaterialOptions options = {renderer->state.lighting, false, false, false, false, 1, NULL, NULL};
    ShaderMaterial* material = setCurrentMaterial(renderer, &options);
    if(!material)return;
    GLuint boundArray = UINT32_MAX;
    bindVertexBuffer(renderer, renderer->bufferIds[2], material->location.attributes[POSITION_ARRAY_INDEX], 4, raster->quad.vertices.size, raster->quad.vertices.buffer, &boundArray);
    bindVertexBuffer(renderer, renderer->bufferIds[4], material->location.attributes[TEXCOORD_ARRAY_INDEX], 4, raster->quad.texCoords.size, raster->quad.texCoords.buffer, &boundArray);

    glBindBuffer(GL_ARRAY_BUFFER, renderer->bufferIds[3]);
    GLRenderer_disableVertexAttribute(renderer, material->location.attributes[COLOR_ARRAY_INDEX]);
    glVertexAttrib4fv(material->location.attributes[COLOR_ARRAY_INDEX], renderer->state.color);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    GLRenderer_disableUnusedVertexAttributes(renderer);

    GLTexture* texture = GLTexture_getBound(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture ? texture->id : 0);

    GLTexture_setActiveUnit(oldActiveTexture);
    GLRenderer_setCapabilityState(renderer, GL_TEXTURE_2D, oldEnabled, -1);
}

void GLRenderer_setSamplerParameter(GLRenderer* renderer, GLuint sampler, GLenum pname, GLfloat* params) {
    switch (pname) {
        case GL_TEXTURE_WRAP_S:
        case GL_TEXTURE_WRAP_T:
        case GL_TEXTURE_WRAP_R: {
            GLint param = (GLint)*params;
            if (param == GL_CLAMP) param = GL_CLAMP_TO_EDGE;
            glSamplerParameteri(sampler, pname, param);
            break;
        }
        case GL_TEXTURE_COMPARE_FUNC:
        case GL_TEXTURE_COMPARE_MODE:
        case GL_TEXTURE_MIN_FILTER:
        case GL_TEXTURE_MAG_FILTER:
            glSamplerParameteri(sampler, pname, (GLint)*params);
            break;
        case GL_TEXTURE_MAX_ANISOTROPY:
            glSamplerParameterf(sampler, pname, MAX(*params, 1.0f));
            break;
        case GL_TEXTURE_MIN_LOD:
        case GL_TEXTURE_MAX_LOD:
            glSamplerParameterf(sampler, pname, *params);
            break;
        case GL_TEXTURE_BORDER_COLOR:
            glSamplerParameterfv(sampler, pname, params);
            break;
    }
}

void GLRenderer_getSamplerParameter(GLRenderer* renderer, GLuint sampler, GLenum pname, GLfloat* params) {
    switch (pname) {
        case GL_TEXTURE_WRAP_S:
        case GL_TEXTURE_WRAP_T:
        case GL_TEXTURE_WRAP_R:
        case GL_TEXTURE_COMPARE_FUNC:
        case GL_TEXTURE_COMPARE_MODE:
        case GL_TEXTURE_MIN_FILTER:
        case GL_TEXTURE_MAG_FILTER: {
            GLint paramsi;
            glGetSamplerParameteriv(sampler, pname, &paramsi);
            *params = paramsi;
            break;
        }
        case GL_TEXTURE_MAX_ANISOTROPY:
        case GL_TEXTURE_MIN_LOD:
        case GL_TEXTURE_MAX_LOD:
        case GL_TEXTURE_BORDER_COLOR:
            glGetSamplerParameterfv(sampler, pname, params);
            break;
        default:
            println("gladio:getSamplerParameter: unimplemented pname %x", pname);
            break;
    }
}

static bool texparam_seen(GLTexture* t, unsigned bit, GLint value) {
    if (!t) return false;
    if ((t->paramKnown & (1u << bit)) && t->paramValue[bit] == value) return true;
    t->paramKnown |= 1u << bit;
    t->paramValue[bit] = value;
    return false;
}

void GLRenderer_setTexParameter(GLRenderer* renderer, GLenum target, GLenum pname, GLfloat* params) {
    target = parseTexTarget(target);
    GLTexture* boundTexture = GLTexture_getBound(target);
    switch (pname) {
        case GL_GENERATE_MIPMAP: {
            GLint param = (GLint)*params;
            GLTexture* texture = boundTexture;
            if (texture) texture->generateMipmap = param ? true : false;
            break;
        }
        case GL_TEXTURE_WRAP_S:
        case GL_TEXTURE_WRAP_T:
        case GL_TEXTURE_WRAP_R: {
            GLint param = (GLint)*params;
            if (param == GL_CLAMP) param = GL_CLAMP_TO_EDGE;
            unsigned bit = pname == GL_TEXTURE_WRAP_S ? 0u : pname == GL_TEXTURE_WRAP_T ? 1u : 2u;
            if (texparam_seen(boundTexture, bit, param)) break;
            glTexParameteri(target, pname, param);
            break;
        }
        case GL_TEXTURE_SWIZZLE_RGBA:
            // OpenGL ES has no GL_TEXTURE_SWIZZLE_RGBA, set the four components one by one
            for (int i = 0; i < 4; i++) glTexParameteri(target, GL_TEXTURE_SWIZZLE_R + i, (GLint)params[i]);
            break;
        case GL_TEXTURE_MIN_FILTER:
        case GL_TEXTURE_MAG_FILTER:
        case GL_TEXTURE_BASE_LEVEL:
        case GL_TEXTURE_MAX_LEVEL: {
            GLint param = (GLint)*params;
            unsigned bit = pname == GL_TEXTURE_MIN_FILTER ? 3u : pname == GL_TEXTURE_MAG_FILTER ? 4u :
                           pname == GL_TEXTURE_BASE_LEVEL ? 6u : 7u;
            if (texparam_seen(boundTexture, bit, param)) break;
            glTexParameteri(target, pname, param);
            break;
        }
        case GL_TEXTURE_MAX_ANISOTROPY: {
            GLfloat value = MAX(*params, 1.0f);
            if (boundTexture) {
                if ((boundTexture->paramKnown & (1u << 5)) && boundTexture->anisoCache == value) break;
                boundTexture->paramKnown |= 1u << 5;
                boundTexture->anisoCache = value;
            }
            glTexParameterf(target, pname, value);
            break;
        }
        case GL_DEPTH_STENCIL_TEXTURE_MODE:
        case GL_TEXTURE_COMPARE_FUNC:
        case GL_TEXTURE_COMPARE_MODE:
        case GL_TEXTURE_SWIZZLE_R:
        case GL_TEXTURE_SWIZZLE_G:
        case GL_TEXTURE_SWIZZLE_B:
        case GL_TEXTURE_SWIZZLE_A:
            glTexParameteri(target, pname, (GLint)*params);
            break;
        case GL_TEXTURE_MIN_LOD:
        case GL_TEXTURE_MAX_LOD:
            glTexParameterf(target, pname, *params);
            break;
        case GL_TEXTURE_BORDER_COLOR:
            glTexParameterfv(target, pname, params);
            break;
        case GL_DEPTH_TEXTURE_MODE: {
            GLint mode = (GLint)*params;
            switch (mode) {
                case GL_LUMINANCE:
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, GL_RED);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, GL_GREEN);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, GL_BLUE);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, GL_ONE);
                    break;
                case GL_INTENSITY:
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, GL_RED);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, GL_GREEN);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, GL_BLUE);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, GL_ALPHA);
                    break;
                case GL_ALPHA:
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, GL_ZERO);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, GL_ZERO);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, GL_ZERO);
                    glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, GL_ALPHA);
                    break;
            }
            break;
        }
    }
}

void GLRenderer_getTexParameter(GLRenderer* renderer, GLenum target, GLint level, GLenum pname, GLfloat* params) {
    GLTexture* texture = GLTexture_getBound(target);
    *params = 0;
    if (!texture) return;

    switch (pname) {
        case GL_TEXTURE_WIDTH:
            *params = TEXLEVEL(texture->width, level);
            break;
        case GL_TEXTURE_HEIGHT:
            *params = TEXLEVEL(texture->height, level);
            break;
        case GL_TEXTURE_DEPTH:
            *params = 0;
            break;
        case GL_TEXTURE_RED_TYPE:
        case GL_TEXTURE_GREEN_TYPE:
        case GL_TEXTURE_BLUE_TYPE:
        case GL_TEXTURE_ALPHA_TYPE:
        case GL_TEXTURE_DEPTH_TYPE:
            *params = GL_FLOAT;
            break;
        case GL_TEXTURE_RED_SIZE:
        case GL_TEXTURE_GREEN_SIZE:
        case GL_TEXTURE_BLUE_SIZE:
        case GL_TEXTURE_ALPHA_SIZE:
            *params = 8;
            break;
        case GL_TEXTURE_DEPTH_SIZE:
            *params = 0;
            break;
        case GL_TEXTURE_COMPRESSED:
            *params = isCompressedFormat(texture->originFormat);
            break;
        case GL_TEXTURE_COMPRESSED_IMAGE_SIZE:
            if (isCompressedFormat(texture->originFormat)) {
                *params = getCompressedImageSize(texture->originFormat, texture->width, texture->height, level);
            }
            else *params = texture->width * texture->height * 4;
            break;
        case GL_TEXTURE_INTERNAL_FORMAT:
            *params = texture->originFormat;
            break;
        case GL_TEXTURE_RESIDENT:
            *params = GL_TRUE;
            break;
        case GL_DEPTH_STENCIL_TEXTURE_MODE:
        case GL_IMAGE_FORMAT_COMPATIBILITY_TYPE:
        case GL_TEXTURE_BASE_LEVEL:
        case GL_TEXTURE_COMPARE_FUNC:
        case GL_TEXTURE_COMPARE_MODE:
        case GL_TEXTURE_IMMUTABLE_FORMAT:
        case GL_TEXTURE_IMMUTABLE_LEVELS:
        case GL_TEXTURE_MAG_FILTER:
        case GL_TEXTURE_MAX_LEVEL:
        case GL_TEXTURE_MIN_FILTER:
        case GL_TEXTURE_SWIZZLE_R:
        case GL_TEXTURE_SWIZZLE_G:
        case GL_TEXTURE_SWIZZLE_B:
        case GL_TEXTURE_SWIZZLE_A: {
            GLint paramsi;
            glGetTexParameteriv(target, pname, &paramsi);
            *params = paramsi;
            break;
        }
        case GL_TEXTURE_MAX_ANISOTROPY:
        case GL_TEXTURE_MIN_LOD:
        case GL_TEXTURE_MAX_LOD:
        case GL_TEXTURE_WRAP_S:
        case GL_TEXTURE_WRAP_T:
        case GL_TEXTURE_WRAP_R:
        case GL_TEXTURE_BORDER_COLOR:
            glGetTexParameterfv(target, pname, params);
            break;
        default:
            println("gladio:getTexParameter: unimplemented pname %x", pname);
            break;
    }
}

void* GLRenderer_getTexImage(GLRenderer* renderer, GLenum target, GLint level, GLenum format, GLenum type, int* imageSize) {
    target = parseTexTarget(target);
    GLTexture* texture = GLTexture_getBound(target);
    *imageSize=0;if(!texture||level<0||level>30)return NULL;
    int width=MAX(1,texture->width>>level),height=MAX(1,texture->height>>level);
    *imageSize=computeTexImageDataSize(format,type,width,height,1);
    if(*imageSize<=0)return NULL;
    GLint base=0,maximum=0;
    GLenum bindingTarget=(target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)?GL_TEXTURE_CUBE_MAP:target;
    glGetTexParameteriv(bindingTarget,GL_TEXTURE_BASE_LEVEL,&base);
    glGetTexParameteriv(bindingTarget,GL_TEXTURE_MAX_LEVEL,&maximum);
    glTexParameteri(bindingTarget,GL_TEXTURE_BASE_LEVEL,level);
    glTexParameteri(bindingTarget,GL_TEXTURE_MAX_LEVEL,level);
    GLuint framebuffer;GLint old;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&old);
    glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_READ_FRAMEBUFFER,framebuffer);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,target,texture->id,level);
    void* pixels=NULL;
    if(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE){
        GLint pbo,align,row,rows,cols;glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);
        glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_PACK_ROW_LENGTH,&row);
        glGetIntegerv(GL_PACK_SKIP_ROWS,&rows);glGetIntegerv(GL_PACK_SKIP_PIXELS,&cols);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_PACK_ROW_LENGTH,0);
        glPixelStorei(GL_PACK_SKIP_ROWS,0);glPixelStorei(GL_PACK_SKIP_PIXELS,0);
        pixels=malloc(*imageSize);if(pixels)glReadPixels(0,0,width,height,format,type,pixels);
        glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);glPixelStorei(GL_PACK_ALIGNMENT,align);glPixelStorei(GL_PACK_ROW_LENGTH,row);
        glPixelStorei(GL_PACK_SKIP_ROWS,rows);glPixelStorei(GL_PACK_SKIP_PIXELS,cols);
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,old);glDeleteFramebuffers(1,&framebuffer);
    glTexParameteri(bindingTarget,GL_TEXTURE_BASE_LEVEL,base);
    glTexParameteri(bindingTarget,GL_TEXTURE_MAX_LEVEL,maximum);
    return pixels;
}

void* GLRenderer_getCompressedTexImage(GLRenderer* renderer, GLenum target, GLint level, int* compressedSize) {
    target = parseTexTarget(target);
    GLTexture* texture = GLTexture_getBound(target);
    *compressedSize=0;
    if(!texture||level<0||level>30||texture->width<=0||texture->height<=0)return NULL;
    *compressedSize=getCompressedImageSize(texture->originFormat,texture->width,texture->height,level);
    if (*compressedSize == 0) return NULL;

    int imageSize;
    void* imageData = GLRenderer_getTexImage(renderer, target, level, GL_RGBA, GL_UNSIGNED_BYTE, &imageSize);

    if(!imageData){*compressedSize=0;return NULL;}
    void* compressedData = malloc(*compressedSize);
    if(!compressedData){free(imageData);*compressedSize=0;return NULL;}
    compressTexImage2D(texture->originFormat, MAX(1,texture->width>>level), MAX(1,texture->height>>level), imageData, compressedData);
    free(imageData);
    return compressedData;
}

void GLRenderer_setDrawBuffer(GLRenderer* renderer, GLenum drawBuffer) {
    if (drawBuffer == GL_NONE || (drawBuffer >= GL_COLOR_ATTACHMENT0 && drawBuffer <= GL_COLOR_ATTACHMENT31)) {
        GLFramebuffer_setDrawBuffers(1, &drawBuffer);
    }
    else if (renderer->displayBuffer != renderer->clientState.framebuffer[indexOfGLTarget(GL_FRAMEBUFFER)]) {
        GLFramebuffer_bind(GL_FRAMEBUFFER, renderer->displayBuffer);
    }
}

void GLRenderer_enableVertexAttribute(GLRenderer* renderer, int location) {
    if (location >= 0 && !renderer->enabledVertexAttribs[location]) {
        glEnableVertexAttribArray(location);
        renderer->enabledVertexAttribs[location] = true;
    }
}

void GLRenderer_disableVertexAttribute(GLRenderer* renderer, int location) {
    if (location >= 0 && renderer->enabledVertexAttribs[location]) {
        glDisableVertexAttribArray(location);
        renderer->enabledVertexAttribs[location] = false;
    }
}

void GLRenderer_disableUnusedVertexAttributes(GLRenderer* renderer) {
    for (int i = 0; i < ARRAY_SIZE(renderer->enabledVertexAttribs); i++) {
        if (renderer->enabledVertexAttribs[i]) {
            glDisableVertexAttribArray(i);
            renderer->enabledVertexAttribs[i] = false;
        }
    }
}

static void freePixelReadCache(GLRenderer* renderer) {
    if (renderer->pixelReadCache) {
        if (renderer->pixelReadCache->data) free(renderer->pixelReadCache->data);
        MEMFREE(renderer->pixelReadCache);
    }
}

void GLRenderer_resetFrameCount(GLRenderer* renderer) {
    freePixelReadCache(renderer);
    renderer->frameCount = 0;
}

void GLRenderer_readPixels(GLRenderer* renderer, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels) {
    int srcDataSize = width * height * 4;
    GLuint framebuffer = renderer->clientState.framebuffer[indexOfGLTarget(GL_READ_FRAMEBUFFER)];
    // with a pixel pack buffer bound, pixels is an offset into that buffer and not a pointer,
    // so the read cache can neither be filled from it nor copied into it
    GLBuffer* pixelPackBuffer = GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
    bool convert = format != GL_RGBA && format != GL_BGRA;
    if (pixelPackBuffer && convert) glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

    char* srcData = convert ? malloc(srcDataSize) : pixels;
    glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, srcData);



    if (pixelPackBuffer) {
        if (!convert) {
            srcData = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, pixelPackBuffer->size, GL_MAP_READ_BIT);
            memcpy(pixelPackBuffer->mappedData, srcData, pixelPackBuffer->size);
            glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        }
        else glBindBuffer(GL_PIXEL_PACK_BUFFER, pixelPackBuffer->id);
    }

    if (type == GL_BYTE ||
        type == GL_UNSIGNED_BYTE ||
        type == GL_UNSIGNED_INT_8_8_8_8 ||
        type == GL_UNSIGNED_INT_8_8_8_8_REV ||
        type == GL_UNSIGNED_SHORT_5_6_5) {
        char* dstData = pixelPackBuffer ? pixelPackBuffer->mappedData : pixels;

        switch (format) {
            case GL_RED:
            case GL_GREEN:
            case GL_BLUE:
            case GL_LUMINANCE:
                for (int i = 0, j = format - GL_RED, k = 0; i < srcDataSize; i += 4, k++) dstData[k] = srcData[i+j];
                break;
            case GL_RGB:
                if (type == GL_UNSIGNED_SHORT_5_6_5) {
                    for (int i = 0, j = 0; i < srcDataSize; i += 4, j += 2) {
                        uint8_t r = srcData[i+0];
                        uint8_t g = srcData[i+1];
                        uint8_t b = srcData[i+2];

                        dstData[j+0] = ((g & 0x1c) << 3) | (b >> 3);
                        dstData[j+1] = (r & 0xf8) | (g >> 5);
                    }
                }
                else {
                    for (int i = 0, j = 0; i < srcDataSize; i += 4, j += 3) {
                        dstData[j+0] = srcData[i+0];
                        dstData[j+1] = srcData[i+1];
                        dstData[j+2] = srcData[i+2];
                    }
                }
                break;
            case GL_BGR:
                for (int i = 0, j = 0; i < srcDataSize; i += 4, j += 3) {
                    dstData[j+0] = srcData[i+2];
                    dstData[j+1] = srcData[i+1];
                    dstData[j+2] = srcData[i+0];
                }
                break;
            case GL_BGRA:
                // dstData and srcData are the same buffer here, so keep red before overwriting it
                for (int i = 0; i < srcDataSize; i += 4) {
                    char red = srcData[i+0];
                    dstData[i+0] = srcData[i+2];
                    dstData[i+1] = srcData[i+1];
                    dstData[i+2] = red;
                    dstData[i+3] = srcData[i+3];
                }
                break;
            case GL_RGBA:
                break;
            default:
                println("gladio:readPixels: unimplemented format %x", format);
                break;
        }
    }
    else println("gladio:readPixels: unimplemented type %x", type);

    if (convert) free(srcData);
}

/* Keep GLES dispatch entry points generated for compatibility */
__attribute__((used))
static void gd_keep_matrix_entrypoints(void) {
    if (0) {
        glUniformMatrix2fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix2x3fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix2x4fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix3x2fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix3x4fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix4x2fv(0, 0, GL_FALSE, NULL);
        glUniformMatrix4x3fv(0, 0, GL_FALSE, NULL);
    }
}
