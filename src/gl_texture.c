#include "gl_texture.h"
#include "gl_context.h"

static GLuint maxTextureId = 1;
static GLTexture nullTexture = {0};

static GLTexture* createNamedTexture(GLuint id) {
    GLTexture* texture = calloc(1, sizeof(GLTexture));
    texture->type = GL_TEXTURE_2D;
    texture->name = id;
    glGenTextures(1, &texture->id);
    SparseArray_put(currentRenderer->clientState.textures, id, texture);
    return texture;
}

GLuint GLTexture_create() {
    GLX_CONTEXT_LOCK();
    GLuint id = maxTextureId++;
    createNamedTexture(id);
    GLX_CONTEXT_UNLOCK();
    return id;
}

GLTexture* GLTexture_getBound(GLenum target) {
    uint8_t idx = indexOfGLTarget(target);
    if (idx >= MAX_TEXTURE_TARGETS) return NULL;
    uint8_t activeTexture = currentRenderer->clientState.activeTexture;
    return currentRenderer->clientState.texture[activeTexture][idx];
}

void GLTexture_bind(GLenum target, GLuint id) {
    GLenum logicalTarget = target;
    bool isTextureRect = target == GL_TEXTURE_RECTANGLE;
    target = parseTexTarget(target);
    uint8_t idx = indexOfGLTarget(target);
    if (idx >= MAX_TEXTURE_TARGETS) return;
    uint8_t activeTexture = currentRenderer->clientState.activeTexture;
    GLTexture* prev = currentRenderer->clientState.texture[activeTexture][idx];
    if (id == 0) {
        if (!prev) return; /* already nothing bound on this unit and target */
        GLX_CONTEXT_LOCK();
        currentRenderer->clientState.texture[activeTexture][idx] = NULL;
        GLX_CONTEXT_UNLOCK();
        glBindTexture(target, 0);
        return;
    }
    /* TBDR: binding the texture that is already bound is pure driver overhead. */
    if (prev && prev->name == id && prev->type == target &&
        prev->logicalTarget == logicalTarget && prev->normalizeCoords == isTextureRect) {
        return;
    }
    GLX_CONTEXT_LOCK();
    GLTexture* texture = SparseArray_get(currentRenderer->clientState.textures, id);
    if (!texture) texture = createNamedTexture(id);
    texture->type = target;
    texture->logicalTarget = logicalTarget;
    texture->normalizeCoords = isTextureRect;
    texture->bound = true;
    currentRenderer->clientState.texture[activeTexture][idx] = texture;
    GLuint nativeId = texture->id;
    GLX_CONTEXT_UNLOCK();
    glBindTexture(target, nativeId);
}

void GLTexture_setActiveUnit(GLenum unit) {
    uint8_t idx = (uint8_t)(unit - GL_TEXTURE0);
    if (currentRenderer->clientState.activeTexture == idx) return;
    currentRenderer->clientState.activeTexture = idx;
    glActiveTexture(unit);
}

GLTexture* GLTexture_get(GLuint id) {
    GLX_CONTEXT_LOCK();
    GLTexture* texture = SparseArray_get(currentRenderer->clientState.textures, id);
    GLX_CONTEXT_UNLOCK();
    return texture ? texture : &nullTexture;
}

void GLTexture_delete(GLuint id) {
    GLX_CONTEXT_LOCK();
    GLClientState* clientState = &currentRenderer->clientState;
    GLTexture* texture = SparseArray_get(clientState->textures, id);
    if (texture) {
        for (int i = 0, j; i < MAX_TEXTURE_BINDINGS; i++) {
            for (j = 0; j < MAX_TEXTURE_TARGETS; j++) {
                if (texture == clientState->texture[i][j]) clientState->texture[i][j] = NULL;
            }
        }

        glDeleteTextures(1, &texture->id);
        SparseArray_remove(clientState->textures, id);
        gd_bc_clear(texture);
        free(texture);
    }
    GLX_CONTEXT_UNLOCK();
}

GLuint GLTexture_getBindingId(GLenum target) {
    GLX_CONTEXT_LOCK();
    GLuint bindingId = 0;
    uint8_t idx = indexOfGLTarget(target);
    if (idx < MAX_TEXTURE_TARGETS) {
        GLClientState* clientState = &currentRenderer->clientState;
        GLTexture* texture = clientState->texture[clientState->activeTexture][idx];
        if (texture) {
            bindingId = texture->name;
        }
    }
    GLX_CONTEXT_UNLOCK();
    return bindingId;
}

GDBCLevel* gd_bc_level(GLTexture* t, GLenum target, GLint level) {
    if (t)
        for (GDBCLevel* p = t->bcLevels; p; p = p->next)
            if (p->target == target && p->level == level)
                return p;
    return NULL;
}

static void bc_free(GDBCLevel* p) {
    if (p->buffer)
        glDeleteBuffers(1, &p->buffer);
    free(p->blocks);
    free(p);
}

void gd_bc_forget(GLTexture* t, GLenum target, GLint level) {
    if (!t)
        return;
    gd_snorm_define(t, target, level, false);
    GDBCLevel** p = &t->bcLevels;
    while (*p) {
        GDBCLevel* q = *p;
        if (q->target == target && q->level == level) {
            *p = q->next;
            bc_free(q);
            return;
        }
        p = &q->next;
    }
}

void gd_bc_clear(GLTexture* t) {
    if (!t)
        return;
    while (t->snormLevels) {
        GDSnormLevel* p = t->snormLevels;
        t->snormLevels = p->next;
        free(p);
    }
    while (t->bcLevels) {
        GDBCLevel* p = t->bcLevels;
        t->bcLevels = p->next;
        bc_free(p);
    }
}

GDBCLevel* gd_bc_define(GLTexture* t, GLenum target, GLint level, GLenum format, GLint w, GLint h,
                        bool native) {
    if (!t)
        return NULL;
    gd_bc_forget(t, target, level);
    GDBCLevel* p = calloc(1, sizeof(*p));
    if (!p)
        return NULL;
    p->target = target;
    p->level = level;
    p->format = format;
    p->width = w;
    p->height = h;
    p->depth = 1;
    p->native = native;
    p->next = t->bcLevels;
    t->bcLevels = p;
    return p;
}

static size_t bc_block_size(GDBCLevel* p) {
    return p->format == 0x83f0 || p->format == 0x83f1 ? 8 : 16;
}

static size_t bc_bytes(GDBCLevel* p) {
    return ((size_t)p->width + 3) / 4 * (((size_t)p->height + 3) / 4) * bc_block_size(p) * (size_t)MAX(1, p->depth);
}

/* Preserve block alignment and edge-sized subimages. PBOs stay on GPU. */
bool gd_bc_update_layers(GDBCLevel* p, GLint x, GLint y, GLint z, GLsizei w, GLsizei h, GLsizei d, const void* data, bool pbo) {
    if (!p || !p->native || x < 0 || y < 0 || z < 0 || w <= 0 || h <= 0 || d <= 0 ||
        x > p->width || y > p->height || z > p->depth || w > p->width - x || h > p->height - y || d > p->depth - z ||
        x % 4 || y % 4 || (w % 4 && x + w != p->width) || (h % 4 && y + h != p->height))
        return false;
    size_t block = bc_block_size(p), pitch = ((size_t)p->width + 3) / 4 * block;
    size_t rows = ((size_t)h + 3) / 4, row = ((size_t)w + 3) / 4 * block;
    size_t layerPitch = pitch * (((size_t)p->height + 3) / 4), inputLayer = row * rows;
    size_t start = (size_t)z * layerPitch + (size_t)(y / 4) * pitch + (size_t)(x / 4) * block, total = bc_bytes(p);
    bool full_contiguous = (row == pitch && d == 1 && start == 0 && inputLayer == total);

    if (!pbo && !p->buffer) {
        if (!data) return false;
        /* Upload directly to GPU buffer instead of retaining a duplicate CPU copy (p->blocks). */
        GLint oldWrite;
        glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &oldWrite);
        glGenBuffers(1, &p->buffer);
        if (!p->buffer) return false;
        glBindBuffer(GL_COPY_WRITE_BUFFER, p->buffer);
        if (full_contiguous) {
            glBufferData(GL_COPY_WRITE_BUFFER, total, data, GL_STATIC_COPY);
        } else {
            glBufferData(GL_COPY_WRITE_BUFFER, total, NULL, GL_STATIC_COPY);
            for (GLsizei layer = 0; layer < d; layer++)
                for (size_t i = 0; i < rows; i++)
                    glBufferSubData(GL_COPY_WRITE_BUFFER,
                                    start + (size_t)layer * layerPitch + i * pitch,
                                    row,
                                    (const char*)data + (size_t)layer * inputLayer + i * row);
        }
        glBindBuffer(GL_COPY_WRITE_BUFFER, oldWrite);
        return true;
    }

    GLint oldRead = 0, oldWrite, unpack = 0;
    glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &oldWrite);
    if (pbo) {
        glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &oldRead);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
    }
    if (!p->buffer) {
        glGenBuffers(1, &p->buffer);
        if (!p->buffer) return false;
        glBindBuffer(GL_COPY_WRITE_BUFFER, p->buffer);
        glBufferData(GL_COPY_WRITE_BUFFER, total, p->blocks, GL_STATIC_COPY);
        free(p->blocks);
        p->blocks = NULL;
    } else {
        glBindBuffer(GL_COPY_WRITE_BUFFER, p->buffer);
    }
    if (pbo) {
        glBindBuffer(GL_COPY_READ_BUFFER, unpack);
        if (full_contiguous) {
            glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, (GLintptr)(uintptr_t)data, 0, total);
        } else {
            for (GLsizei layer = 0; layer < d; layer++)
                for (size_t i = 0; i < rows; i++)
                    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER,
                                        (GLintptr)(uintptr_t)data + (size_t)layer * inputLayer + i * row,
                                        start + (size_t)layer * layerPitch + i * pitch,
                                        row);
        }
        glBindBuffer(GL_COPY_READ_BUFFER, oldRead);
    } else {
        if (full_contiguous) {
            glBufferSubData(GL_COPY_WRITE_BUFFER, 0, total, data);
        } else {
            for (GLsizei layer = 0; layer < d; layer++)
                for (size_t i = 0; i < rows; i++)
                    glBufferSubData(GL_COPY_WRITE_BUFFER,
                                    start + (size_t)layer * layerPitch + i * pitch,
                                    row,
                                    (const char*)data + (size_t)layer * inputLayer + i * row);
        }
    }
    glBindBuffer(GL_COPY_WRITE_BUFFER, oldWrite);
    return true;
}

bool gd_bc_update(GDBCLevel* p, GLint x, GLint y, GLsizei w, GLsizei h, const void* data, bool pbo) {
    return gd_bc_update_layers(p, x, y, 0, w, h, 1, data, pbo);
}

void* gd_bc_read(GDBCLevel* p) {
    if (!p || !p->native)
        return NULL;
    size_t size = bc_bytes(p);
    void* copy = malloc(size);
    if (!copy)
        return NULL;
    if (p->blocks) {
        memcpy(copy, p->blocks, size);
        return copy;
    }
    if (!p->buffer) {
        free(copy);
        return NULL;
    }
    GLint old;
    glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &old);
    glBindBuffer(GL_COPY_READ_BUFFER, p->buffer);
    void* src = glMapBufferRange(GL_COPY_READ_BUFFER, 0, size, GL_MAP_READ_BIT);
    if (src) {
        memcpy(copy, src, size);
        glUnmapBuffer(GL_COPY_READ_BUFFER);
    } else {
        free(copy);
        copy = NULL;
    }
    glBindBuffer(GL_COPY_READ_BUFFER, old);
    return copy;
}

bool gd_bc_read_pbo(GDBCLevel* p, GLuint buffer, GLintptr offset) {
    if (!p || !p->native)
        return false;
    size_t size = bc_bytes(p);
    if (p->blocks) {
        glBufferSubData(GL_PIXEL_PACK_BUFFER, offset, size, p->blocks);
        return true;
    }
    if (!p->buffer)
        return false;
    GLint oldRead, oldWrite;
    glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &oldRead);
    glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &oldWrite);
    glBindBuffer(GL_COPY_READ_BUFFER, p->buffer);
    glBindBuffer(GL_COPY_WRITE_BUFFER, buffer);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, offset, size);
    glBindBuffer(GL_COPY_READ_BUFFER, oldRead);
    glBindBuffer(GL_COPY_WRITE_BUFFER, oldWrite);
    return true;
}

bool gd_snorm_level(GLTexture* t, GLenum target, GLint level) {
    if (t)
        for (GDSnormLevel* p = t->snormLevels; p; p = p->next)
            if (p->target == target && p->level == level) return true;
    return false;
}

void gd_snorm_define(GLTexture* t, GLenum target, GLint level, bool promoted) {
    if (!t) return;
    GDSnormLevel** slot = &t->snormLevels;
    while (*slot && !((*slot)->target == target && (*slot)->level == level)) slot = &(*slot)->next;
    if (!promoted) {
        if (*slot) {
            GDSnormLevel* p = *slot;
            *slot = p->next;
            free(p);
        }
        return;
    }
    if (*slot) return;
    GDSnormLevel* p = calloc(1, sizeof(*p));
    if (!p) return;
    p->target = target;
    p->level = level;
    *slot = p;
}
