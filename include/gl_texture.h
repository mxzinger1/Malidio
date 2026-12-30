#ifndef GLADIO_GL_TEXTURE_H
#define GLADIO_GL_TEXTURE_H

#include "gladio.h"

/* Native compressed textures are not framebuffer-attachable. Preserve the
 * compressed blocks for desktop readback, never a decompressed RGBA mirror.
 * Client uploads keep a small CPU shadow; PBO uploads keep a GPU shadow. */
typedef struct GDBCLevel {
    GLenum target,format;
    GLint level,width,height,depth;
    bool native,decoded,copyUpload;
    unsigned char* blocks;
    GLuint buffer;
    struct GDBCLevel* next;
} GDBCLevel;
typedef struct GDSnormLevel {
    GLenum target; GLint level; struct GDSnormLevel* next;
} GDSnormLevel;
typedef struct GLTexture {
    GLuint id,name;
    bool bound;
    GLenum type;
    GLenum logicalTarget;
    GLint originFormat;
    int width;
    int height;
    bool generateMipmap;
    bool normalizeCoords;
    GDBCLevel* bcLevels;
    GDSnormLevel* snormLevels;
    uint32_t paramKnown;
    uint8_t immutable; /* 0 unknown, 1 mutable, 2 immutable storage */
    GLint paramValue[8];
    GLfloat anisoCache;
} GLTexture;

bool gd_snorm_level(GLTexture*, GLenum target, GLint level);
void gd_snorm_define(GLTexture*, GLenum target, GLint level, bool promoted);
GLenum gd_snorm_storage(GLenum format);

GDBCLevel* gd_bc_level(GLTexture*, GLenum target, GLint level);
GDBCLevel* gd_bc_define(GLTexture*, GLenum target, GLint level, GLenum format, GLint width, GLint height, bool native);
void gd_bc_forget(GLTexture*, GLenum target, GLint level);
void gd_bc_clear(GLTexture*);
bool gd_bc_update_layers(GDBCLevel*, GLint x, GLint y, GLint z, GLsizei w, GLsizei h, GLsizei d, const void* data, bool pbo);
bool gd_bc_update(GDBCLevel*, GLint x, GLint y, GLsizei w, GLsizei h, const void* data, bool pbo);
void* gd_bc_read(GDBCLevel*);
bool gd_bc_read_pbo(GDBCLevel*, GLuint buffer, GLintptr offset);
extern GLuint GLTexture_create();
extern GLTexture* GLTexture_getBound(GLenum target);
extern void GLTexture_bind(GLenum target, GLuint id);
extern void GLTexture_setActiveUnit(GLenum unit);
extern GLTexture* GLTexture_get(GLuint id);
extern GLuint GLTexture_getBindingId(GLenum target);
extern void GLTexture_delete(GLuint id);

#endif