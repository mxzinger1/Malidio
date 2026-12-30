#ifndef GLADIO_GL_RENDERER_H
#define GLADIO_GL_RENDERER_H

#include <EGL/egl.h>

#include "shader_material.h"
#include "shader_converter.h"
#include "gl_texture.h"
#include "mat4.h"
#include "vec3.h"
#include "compressed_texture.h"
#include "gl_buffer.h"
#include "gl_client_state.h"
#include "gl_query.h"
#include "render_profile.h"

#define MODEL_VIEW_MATRIX_INDEX 0
#define PROJECTION_MATRIX_INDEX 1
#define TEXTURE_MATRIX_INDEX 2

typedef struct GLLight {
    bool enabled;
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float position[4];
    float attenuation[3];
    float spotCutoffExponent[2];
    float spotDirection[3];
} GLLight;

typedef struct GLMaterial {
    float ambient[4];
    float diffuse[4];
    float specular[4];
    float emission[4];
    float specularAlpha;
    float alpha; // alpha of the diffuse color, becomes the alpha of the lit color
} GLMaterial;

typedef struct Mesh {
    GLenum mode;
    int start;
    int end;
    int indexCount;
} Mesh;

typedef struct Geometry {
    ArrayBuffer vertices;
    ArrayBuffer colors;
    ArrayBuffer normals;
    ArrayBuffer secondaryColors, fogCoords;
    ArrayBuffer texCoords[MAX_TEXTURES];
    ArrayBuffer indices;
} Geometry;

typedef struct GLRaster {
    float position[4];
    float pixelZoom[2];
    GLuint textureId;
    GLint textureWidth, textureHeight, textureFormat;

    struct {
        ArrayBuffer vertices;
        ArrayBuffer texCoords;
    } quad;
} GLRaster;

typedef struct TexEnv {
    GLenum mode;
    GLfloat color[4];
    GLint combineRGBA[2];
    GLfloat rgbaScale[2];
    GLint sourceRGBA[4];
    GLint operandRGBA[4];
    GLint sourceRGBA2[2];
    GLint operandRGBA2[2];
    GLfloat lodBias;
} TexEnv;

typedef struct PixelReadCache {
    GLuint framebuffer;
    GLenum format;
    GLenum type;
    int dataSize;
    void* data;
    GLuint frameIndex;
} PixelReadCache;

typedef struct GLTexGen {
    GLint mode[4];
    GLfloat objectPlane[16], eyePlane[16];
    unsigned enabled;
} GLTexGen;

typedef struct GLState {
    bool lighting;
    GLenum polygonMode;

    struct {
        bool enabled;
        GLenum face;
        GLenum mode;
    } colorMaterial;

    struct {
        bool enabled;
        GLenum func;
        float ref;
    } alphaTest;

    struct {
        float color[4];
        float density;
        float start;
        float end;
        GLenum mode;
        bool enabled;
    } fog;

    struct {
        float size;
        float sizeMin;
        float sizeMax;
        float fadeThresholdSize;
        float distanceAttenuation[3];
        GLenum spriteCoordOrigin;
        bool sprite;
        bool smooth;
    } point;

    float color[4];
    float normal[3];
    float secondaryColor[4], fogCoord;
    GLenum fogCoordSource;
    bool colorSum;
    float lightModelAmbient[4];
    bool lightModelTwoSide;
    float texCoords[MAX_TEXTURES][4];
    TexEnv texEnv[MAX_TEXTURE_BINDINGS];
    GLTexGen texGen[MAX_TEXTURE_BINDINGS];
    uint8_t enabledTextures[MAX_TEXTURE_BINDINGS];
    bool enabledARBPrograms[2];

    GLenum shadeModel;
    bool primitiveRestart, primitiveRestartFixed;
    GLuint restartIndex;
    GLenum clampReadColor;
} GLState;

typedef struct GDHostExtensions {
    PFNGLBUFFERSTORAGEEXTPROC bufferStorage;
    PFNGLCOPYIMAGESUBDATAPROC copyImage;
    void (*clipControl)(GLenum,GLenum);
    PFNGLBEGINQUERYEXTPROC beginQuery;
    PFNGLENDQUERYEXTPROC endQuery;
    PFNGLGETQUERYIVEXTPROC getQuery;
    PFNGLGETQUERYOBJECTIVEXTPROC getQueryObject;
    PFNGLGETQUERYOBJECTUIVEXTPROC getQueryObjectUnsigned;
    PFNGLGETQUERYOBJECTI64VEXTPROC getQueryObject64;
    PFNGLGETQUERYOBJECTUI64VEXTPROC getQueryObjectUnsigned64;
    PFNGLGETINTEGER64VPROC getTimestamp;
    PFNGLQUERYCOUNTEREXTPROC queryCounter;
    void (*provokingVertex)(GLenum);
    bool timerQuery;
    bool depthClamp;
    bool textureBorderClamp;
} GDHostExtensions;

/* Per-slot immutable upload store, with disjoint fenced pages. */
enum {
    GD_STREAM_PAGES = 4,
    GD_STREAM_PAGE_BYTES = 1024 * 1024,
    GD_STREAM_KICK_BYTES = 256 * 1024,
    GD_STREAM_MAX_FRAME_KICKS = 2
};
typedef struct GDPersistentStream {
    GLuint name;
    unsigned char* map;
    size_t offset;
    size_t kickOffset;
    unsigned page;
    unsigned frameKicks;
    bool sealed, disabled;
    GLsync fences[GD_STREAM_PAGES];
} GDPersistentStream;

typedef struct {
    GLuint buffer;
    size_t offset;
} GDStreamUpload;

struct GDListStore;
#ifndef GL_QUERY_TARGET
#define GL_QUERY_TARGET 0x82ea
#endif
#ifndef GL_QUERY_RESULT_NO_WAIT
#define GL_QUERY_RESULT_NO_WAIT 0x9194
#endif
bool gd_query_readable(GLuint id, GLenum pname);
typedef struct GDNamedQuery {
    GLenum target;
    bool issued;
} GDNamedQuery;

typedef struct GLRenderer {
    SparseArray namedQueries;
    struct GDListStore* listStore;
    void* compilingList;
    unsigned listReplayDepth;
    GLuint listBase;
    bool listExecute, listPrimitive;
    bool provokingFirst, remappingProvoking;
    int contextId;
    GLenum apiError;
    unsigned dsaDepth,dsaPending;
    GLuint dsaBufferNative,dsaBufferRestoreNative,dsaFramebufferNative[2];
    uint64_t dsaBufferGeneration;
    GLenum dsaTextureTarget[MAX_TEXTURE_TARGETS];
    int apiMajor,apiMinor,apiProfile,apiFlags;
    char versionString[64],glslString[16];
    GLfloat genericValues[MAX_GENERIC_VERTEX_ATTRIBS][4];
    GLuint genericIntegers[MAX_GENERIC_VERTEX_ATTRIBS][4];
    uint8_t genericKind[MAX_GENERIC_VERTEX_ATTRIBS];
    GLuint streamBuffers[MAX_GENERIC_VERTEX_ATTRIBS];
    uint8_t hostS3TC;
    GLuint bcUploadScratch;
    bool hostAnisotropy,hostColorFloat,hostColorHalfFloat,hostBGRA,hostRenderSnorm,snormFallbackReported;
    bool nativeBGRAUpload;
    GDHostExtensions host;
    char* extensions;
    bool defaultBlitPending;
    bool drawFront,doubleBuffered;
    int clipHeight; /* zero for ordinary lower-left draw targets */
    short displaySize[2];
    GLuint displayBuffer;
    GLuint legacyFastVAO;
    uint32_t legacyFastEnabled;
    uint32_t nonZeroDivisorMask;
    uint32_t batchAttribMask;
    bool blendFuncKnown, depthMaskKnown, depthMask, immediateStateDirty, batchPreTransformed, legacyFastBound;
    GLenum blendSrc, blendDst;
    bool vpKnown, scissorKnown, colorMaskKnown, clearColorKnown, clearDepthKnown, depthRangeKnown, lineWidthKnown;
    bool depthFuncKnown, blendEqKnown, cullFaceKnown, frontFaceKnown;
    bool blendEnabledKnown, blendEnabled, scissorTestKnown, scissorTest;
    bool stencilFuncKnown, stencilOpKnown, stencilWriteMaskKnown, stencilClearKnown;
    GLenum stencilFuncCache, stencilFailCache, stencilZFailCache, stencilZPassCache;
    GLint stencilRefCache, stencilReadMaskCache, stencilWriteMaskCache, stencilClearCache;
    GLint vpCache[4], scissorCache[4];
    GLboolean colorMaskCache[4];
    GLfloat clearColorCache[4], clearDepthCache, depthRangeCache[2], lineWidthCache;
    GLenum depthFuncCache, blendEqCache, cullFaceCache, frontFaceCache;
    GLuint immediateBoundBuffer;
    struct { GLsizei width, height; GLint internalFormat; } proxyTex2D[31];
    GLuint bufferIds[VERTEX_ATTRIB_COUNT+1];
    bool conditionalActive, conditionalPass;
    GLuint conditionalQuery;

    bool unpackSwapBytes;
    GLint packImageHeight,packSkipImages;
    GDRenderProfile profile;
    GLint textureUnitCount, fragmentTextureUnits;
    bool startupPresented;
    unsigned incompleteDiagnostics;
    unsigned driverErrorMessages, apiErrorMessages, errorOriginMessages,shaderFailureDumps,linkFailureDumps,atlasBufferDumps,atlasProgramDumps,atlasImageDumps;
    uint32_t driverErrorHashes[16];
    size_t streamCapacity[VERTEX_ATTRIB_COUNT+1], streamOffset[VERTEX_ATTRIB_COUNT+1];
    bool streamDisabled, batchSmallUploads, programApplied;
    bool persistentStreams;
    int streamKickFrames;
    GDPersistentStream persistent[VERTEX_ATTRIB_COUNT + 1];
    GLuint quadIndexBuffer;
    unsigned quadIndexCapacity;
    GLuint appliedProgram;
    GLVertexAttrib fastAttributes[32];
    uint64_t fastGenerations[32];
    GLfloat fastConstants[32][4];
    uint32_t fastConstantMask;
    unsigned char* indexScratch;
    size_t indexScratchSize;
    unsigned char* vertexScratch;
    size_t vertexScratchSize;
    size_t immediateIndexOffset;
    GLState state;
    GLClientState clientState;

    Geometry geometry;
    GLMaterial* materials;

    GLLight lights[MAX_LIGHTS];
    SparseArray materialMap;
    ShaderMaterial* lastMaterial;
    uint32_t capabilitiesKnown, capabilitiesEnabled;
    ArrayDeque meshes;
    Mesh* activeMesh;

    struct { float data[32][16]; int count; } matrixStack[3];
    GLuint matrixIndex;

    GLRaster* raster;
    ArrayList attribStacks;
    bool enabledVertexAttribs[VERTEX_ATTRIB_COUNT];
    GLuint circleTexture;

    GLQuery* activeQuery;
    uint64_t queriesStartTime;
    uint32_t frameCount;

    PixelReadCache* pixelReadCache;
} GLRenderer;

static inline bool GLRenderer_shouldDraw(const GLRenderer* r) {
    return !r->conditionalActive || r->conditionalPass;
}

extern void GLRenderer_bindProgram(GLRenderer*, GLuint);
extern GDStreamUpload GLRenderer_stream(GLRenderer*, GLenum, unsigned, size_t, const void*);
extern void GLRenderer_destroyPersistentStreams(GLRenderer*);
extern void GLRenderer_resetStreamKicks(GLRenderer*);
extern void GLRenderer_profileReport(GLRenderer*);
extern void GLRenderer_profileError(GLRenderer*, const char*);
extern void GLRenderer_initOnEGLContext(GLRenderer* renderer);
extern bool GLRenderer_useARBProgram(GLRenderer* renderer, bool fullUpdate);
extern bool GLRenderer_drawLegacyFast(GLRenderer*,GLenum,GLint,GLsizei,GLenum,const void*,GLuint,GLuint);
extern void GLRenderer_drawImmediate(GLRenderer* renderer);
extern void GLRenderer_beginImmediate(GLRenderer* renderer, GLenum mode);
extern void GLRenderer_endImmediate(GLRenderer* renderer);
extern float* GLRenderer_getMatrixFromStack(GLRenderer* renderer, int index);
extern float* GLRenderer_getCurrentMatrix(GLRenderer* renderer);
extern void GLRenderer_pushMatrix(GLRenderer* renderer);
extern void GLRenderer_popMatrix(GLRenderer* renderer);
extern void GLRenderer_addVertex(GLRenderer* renderer, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
extern void GLRenderer_setCurrentAttrib(GLRenderer* renderer, int arrayIdx, const float* newValue);
extern void GLRenderer_prepareBatchArrays(GLRenderer* renderer, int addedVertices);
extern void GLRenderer_reserveBatchVertices(GLRenderer* renderer, int addedVertices);
extern void GLRenderer_addArrayElement(GLRenderer* renderer, int index);
extern bool GLRenderer_scissorEnabled(GLRenderer*);
extern void GLRenderer_setCapabilityState(GLRenderer* renderer, GLenum cap, bool state, int index);
extern void GLRenderer_setMaterialParams(GLRenderer* renderer, GLenum face, GLenum pname, void* params);
extern void GLRenderer_setLightParams(GLRenderer* renderer, GLenum id, GLenum pname, void* params);
extern void GLRenderer_setLightModelParams(GLRenderer* renderer, GLenum pname, GLfloat* params);
extern void GLRenderer_setTexEnvParams(GLRenderer* renderer, GLenum target, GLenum pname, float* params);
extern void GLRenderer_setFogParams(GLRenderer* renderer, GLenum pname, GLfloat* params);
extern void GLRenderer_setPointParams(GLRenderer* renderer, GLenum pname, void* params);
extern void GLRenderer_destroy(GLRenderer* renderer);
extern int GLRenderer_getParamsv(GLRenderer* renderer, GLenum pname, GLenum type, void* params);
extern void GLRenderer_setPixelZoom(GLRenderer* renderer, GLfloat xfactor, GLfloat yfactor);
extern void GLRenderer_setRasterPos(GLRenderer* renderer, bool transform, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
extern void GLRenderer_drawPixels(GLRenderer* renderer, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels);
extern void GLRenderer_setSamplerParameter(GLRenderer* renderer, GLuint sampler, GLenum pname, GLfloat* params);
extern void GLRenderer_getSamplerParameter(GLRenderer* renderer, GLuint sampler, GLenum pname, GLfloat* params);
extern void GLRenderer_setTexParameter(GLRenderer* renderer, GLenum target, GLenum pname, GLfloat* params);
extern void GLRenderer_getTexParameter(GLRenderer* renderer, GLenum target, GLint level, GLenum pname, GLfloat* params);
extern void* GLRenderer_getTexImage(GLRenderer* renderer, GLenum target, GLint level, GLenum format, GLenum type, int* imageSize);
extern void* GLRenderer_getCompressedTexImage(GLRenderer* renderer, GLenum target, GLint level, int* compressedSize);
extern void GLRenderer_setDrawBuffer(GLRenderer* renderer, GLenum drawBuffer);
extern void GLRenderer_enableVertexAttribute(GLRenderer* renderer, int location);
extern void GLRenderer_disableVertexAttribute(GLRenderer* renderer, int location);
extern void GLRenderer_disableUnusedVertexAttributes(GLRenderer* renderer);
extern void GLRenderer_restoreImmediateState(GLRenderer* renderer);
extern void GLRenderer_resetFrameCount(GLRenderer* renderer);
extern void GLRenderer_readPixels(GLRenderer* renderer, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void* pixels);

extern _Thread_local GLRenderer* currentRenderer;

#endif
