#include "gl_buffer.h"
#include "gl_context.h"


GLBuffer* GLBuffer_getBound(GLenum target) {
    GLClientState* clientState = &currentRenderer->clientState;
    return clientState->vao->buffer[indexOfGLTarget(target)];
}

void GLBuffer_bind(GLenum target, GLuint id) {
    GLClientState* clientState = &currentRenderer->clientState;
    uint8_t idx = indexOfGLTarget(target);
    GLBuffer* prev = clientState->vao->buffer[idx];
    if (id == 0) {
        if (!prev) return;
        GLX_CONTEXT_LOCK();
        clientState->vao->buffer[idx] = NULL;
        GLX_CONTEXT_UNLOCK();
        glBindBuffer(target, 0);
        return;
    }
    if (prev && prev->id == id) return;
    GLX_CONTEXT_LOCK();
    GLBuffer* buffer = SparseArray_get(clientState->buffers, id);
    if (!buffer) {
        buffer = calloc(1, sizeof(GLBuffer));
        static uint64_t nextGeneration;
        buffer->generation=++nextGeneration;
        buffer->id = id;
        SparseArray_put(clientState->buffers, id, buffer);
    }
    clientState->vao->buffer[idx] = buffer;
    GLX_CONTEXT_UNLOCK();
    glBindBuffer(target, id);
}

static void unmapBuffer(GLBuffer* buffer) {
    free(buffer->mappedData);
    buffer->mappedData = NULL;
    buffer->size = 0;
}

bool GLBuffer_allocateMemory(GLBuffer* buffer, int size) {
    if (size <= 0) return false;
    void* data = malloc((size_t)size);
    if (!data) return false;
    unmapBuffer(buffer);
    buffer->mappedData = data;
    buffer->size = size;
    return true;
}

void GLBuffer_delete(GLuint id) {
    GLClientState* clientState = &currentRenderer->clientState;
    GLX_CONTEXT_LOCK();
    GLBuffer* buffer = SparseArray_get(clientState->buffers, id);
    if (buffer) {
        for (int i = 0; i < clientState->vertexArrays.size; i++) {
            GLVertexArrayObject* vbo = clientState->vertexArrays.entries[i].value;
            for (int j = 0; j < MAX_BUFFER_TARGETS; j++) if (vbo->buffer[j] == buffer) vbo->buffer[j] = NULL;
        }
        for (int i = 0; i < MAX_BUFFER_TARGETS; i++) {
            if (clientState->defaultVAO.buffer[i] == buffer) clientState->defaultVAO.buffer[i] = NULL;
        }

        unmapBuffer(buffer);
        MEMFREE(buffer);
        SparseArray_remove(clientState->buffers, id);
    }
    glDeleteBuffers(1, &id);
    GLX_CONTEXT_UNLOCK();
}

void GLBuffer_onDestroy(GLClientState* clientState) {
    for (int i = clientState->buffers->size-1; i >= 0; i--) {
        GLBuffer* buffer = clientState->buffers->entries[i].value;
        unmapBuffer(buffer);
        MEMFREE(buffer);
        SparseArray_removeAt(clientState->buffers, i);
    }
}
