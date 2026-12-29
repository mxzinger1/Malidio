#include "direct_api.h"
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

static GLfloat *transpose_matrix(GLsizei count, unsigned columns, unsigned rows,
                                 const GLfloat *input, GLfloat *stackBuf,
                                 size_t stackCap, bool *usedHeap) {
    size_t components = (size_t)columns * rows;
    if ((size_t)count > SIZE_MAX / components / sizeof(GLfloat)) {
        gd_api_error(GL_OUT_OF_MEMORY);
        return NULL;
    }
    size_t total = (size_t)count * components;
    GLfloat *output;
    if (total <= stackCap) {
        output = stackBuf;
        *usedHeap = false;
    } else {
        output = malloc(total * sizeof(GLfloat));
        if (!output) {
            gd_api_error(GL_OUT_OF_MEMORY);
            return NULL;
        }
        *usedHeap = true;
    }
    for (GLsizei m = 0; m < count; m++)
        for (unsigned c = 0; c < columns; c++)
            for (unsigned r = 0; r < rows; r++)
                output[(size_t)m * components + c * rows + r] =
                    input[(size_t)m * components + r * columns + c];
    return output;
}

#define DEFINE_UNIFORM_MATRIX_FV(NAME, REAL_NAME, COLS, ROWS) \
API(void, NAME, (GLint location, GLsizei count, GLboolean transpose, const GLfloat *values)) { \
    if (!gd_api_state_change()) \
        return; \
    if (transpose && values) fprintf(stderr, "AFTER %s v3=%.1f\n", #NAME, values[3]); \
    if (count < 0) { \
        gd_api_error(GL_INVALID_VALUE); \
        return; \
    } \
    if (!transpose || !count || location < 0) { \
        REAL_NAME(location, count, GL_FALSE, values); \
        return; \
    } \
    GLfloat stackBuf[64]; \
    bool usedHeap = false; \
    GLfloat *data = transpose_matrix(count, COLS, ROWS, values, stackBuf, 64, &usedHeap); \
    if (data) { \
        REAL_NAME(location, count, GL_FALSE, data); \
        if (usedHeap) \
            free(data); \
    } \
}

#undef glUniformMatrix2fv
#undef glUniformMatrix3fv
#undef glUniformMatrix4fv
#undef glUniformMatrix2x3fv
#undef glUniformMatrix3x2fv
#undef glUniformMatrix2x4fv
#undef glUniformMatrix4x2fv
#undef glUniformMatrix3x4fv
#undef glUniformMatrix4x3fv

DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix2fv,   gd_glUniformMatrix2fv,   2, 2)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix3fv,   gd_glUniformMatrix3fv,   3, 3)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix4fv,   gd_glUniformMatrix4fv,   4, 4)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix2x3fv, gd_glUniformMatrix2x3fv, 2, 3)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix3x2fv, gd_glUniformMatrix3x2fv, 3, 2)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix2x4fv, gd_glUniformMatrix2x4fv, 2, 4)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix4x2fv, gd_glUniformMatrix4x2fv, 4, 2)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix3x4fv, gd_glUniformMatrix3x4fv, 3, 4)
DEFINE_UNIFORM_MATRIX_FV(glUniformMatrix4x3fv, gd_glUniformMatrix4x3fv, 4, 3)

#undef DEFINE_UNIFORM_MATRIX_FV
