#include "gl_context.h"

pthread_mutex_t glx_context_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Desktop names for implemented behavior. Format-dependent features are added
   only when GLES reports the required renderability. */
static const char* extensions[] = {"GL_ARB_multitexture",
                                   "GL_ARB_vertex_program",
                                   "GL_ARB_fragment_program",
                                   "GL_EXT_gpu_program_parameters",
                                   "GL_ARB_vertex_buffer_object",
                                   "GL_ARB_vertex_array_object",
                                   "GL_ARB_direct_state_access",
                                   "GL_ARB_shader_objects",
                                   "GL_ARB_vertex_shader",
                                   "GL_ARB_fragment_shader",
                                   "GL_ARB_shading_language_100",
                                   "GL_ARB_separate_shader_objects",
                                   "GL_ARB_texture_non_power_of_two",
                                   "GL_ARB_texture_rg",
                                   "GL_EXT_texture_rg",
                                   "GL_ARB_texture_float",
                                   "GL_ARB_texture_rectangle",
                                   "GL_ARB_texture_cube_map",
                                   "GL_EXT_texture_cube_map",
                                   "GL_ARB_texture_mirrored_repeat",
                                   "GL_EXT_texture_edge_clamp",
                                   "GL_SGIS_texture_edge_clamp",
                                   "GL_ARB_texture_env_add",
                                   "GL_EXT_texture_env_add",
                                   "GL_ARB_texture_env_combine",
                                   "GL_EXT_texture_env_combine",
                                   "GL_ARB_texture_env_dot3",
                                   "GL_EXT_texture_env_dot3",
                                   "GL_ARB_texture_swizzle",
                                   "GL_EXT_texture_swizzle",
                                   "GL_ARB_depth_texture",
                                   "GL_ARB_shadow",
                                   "GL_EXT_packed_depth_stencil",
                                   "GL_ARB_depth_buffer_float",
                                   "GL_ARB_framebuffer_object",
                                   "GL_EXT_framebuffer_object",
                                   "GL_EXT_framebuffer_blit",
                                   "GL_EXT_framebuffer_multisample",
                                   "GL_ARB_draw_buffers",
                                   "GL_ARB_draw_instanced",
                                   "GL_ARB_instanced_arrays",
                                   "GL_ARB_draw_elements_base_vertex",
                                   "GL_EXT_draw_range_elements",
                                   "GL_EXT_multi_draw_arrays",
                                   "GL_ARB_map_buffer_range",
                                   "GL_ARB_copy_buffer",
                                   "GL_ARB_uniform_buffer_object",
                                   "GL_ARB_sampler_objects",
                                   "GL_ARB_sync",
                                   "GL_ARB_texture_compression",
                                   "GL_EXT_texture_compression_s3tc",
                                   "GL_EXT_texture_compression_dxt1",
                                   "GL_EXT_bgra",
                                   "GL_EXT_secondary_color",
                                   "GL_EXT_fog_coord",
                                   "GL_EXT_point_parameters",
                                   "GL_EXT_texture_lod_bias",
                                   "GL_ARB_transpose_matrix",
                                   "GL_EXT_blend_color",
                                   "GL_EXT_blend_minmax",
                                   "GL_EXT_blend_subtract",
                                   "GL_EXT_blend_func_separate",
                                   "GL_EXT_blend_equation_separate",
                                   "GL_ARB_window_pos",
                                   "GL_EXT_compiled_vertex_array",
                                   "GL_EXT_draw_instanced",
                                   "GL_EXT_instanced_arrays",
                                   "GL_ARB_internalformat_query",
                                   "GL_ARB_draw_buffers_blend",
                                   "GL_ARB_sample_shading",
                                   "GL_KHR_debug",
                                   "GL_ARB_occlusion_query",
                                   "GL_ARB_occlusion_query2",
                                   "GL_ARB_ES2_compatibility",
                                   /* --- Mali-G52 safe GL 3.x / 4.x extensions --- */
                                   "GL_ARB_ES3_compatibility",
                                   "GL_ARB_explicit_attrib_location",
                                   "GL_ARB_explicit_uniform_location",
                                   "GL_ARB_get_program_binary",
                                   "GL_ARB_half_float_pixel",
                                   "GL_ARB_half_float_vertex",
                                   "GL_ARB_invalidate_subdata",
                                   "GL_ARB_pixel_buffer_object",
                                   "GL_ARB_provoking_vertex",
                                   "GL_ARB_shading_language_420pack",
                                   "GL_ARB_shading_language_packing",
                                   "GL_ARB_texture_storage",
                                   "GL_ARB_texture_storage_multisample",
                                   "GL_ARB_vertex_type_2_10_10_10_rev",
                                   "GL_EXT_texture_integer",
                                   "GL_EXT_texture_sRGB",
                                   "GL_EXT_texture_sRGB_decode",
                                   "GL_EXT_texture_snorm",
                                   "GL_EXT_texture_storage",
                                   "GL_EXT_unpack_subimage"};
typedef struct {
    const char* name;
    unsigned bit;
} OptionalExtension;
enum {
    ANISOTROPY = 1u << 0,
    COLOR_FLOAT = 1u << 1,
    COLOR_HALF_FLOAT = 1u << 2,
    BUFFER_STORAGE = 1u << 3,
    DEPTH_CLAMP = 1u << 4,
    TIMER_QUERY = 1u << 5,
    BORDER_CLAMP = 1u << 6,
};
static const OptionalExtension optional[] = {
    {"GL_EXT_texture_filter_anisotropic", ANISOTROPY},
    {"GL_EXT_color_buffer_float", COLOR_FLOAT},
    {"GL_EXT_color_buffer_half_float", COLOR_HALF_FLOAT},
    {"GL_ARB_buffer_storage", BUFFER_STORAGE},
    {"GL_EXT_buffer_storage", BUFFER_STORAGE},
    {"GL_ARB_depth_clamp", DEPTH_CLAMP},
    {"GL_ARB_timer_query", TIMER_QUERY},
    {"GL_EXT_timer_query", TIMER_QUERY},
    {"GL_ARB_texture_border_clamp", BORDER_CLAMP},
};
static unsigned optional_mask(const GLRenderer* renderer) {
    if (!renderer)
        return 0;
    unsigned mask = 0;
    if (renderer->hostAnisotropy) mask |= ANISOTROPY;
    if (renderer->hostColorFloat) mask |= COLOR_FLOAT;
    if (renderer->hostColorHalfFloat) mask |= COLOR_HALF_FLOAT;
    if (renderer->host.bufferStorage) mask |= BUFFER_STORAGE;
    if (renderer->host.depthClamp) mask |= DEPTH_CLAMP;
    if (renderer->host.timerQuery) mask |= TIMER_QUERY;
    if (renderer->host.textureBorderClamp) mask |= BORDER_CLAMP;
    return mask;
}
static const char* extension_at(unsigned number, unsigned mask) {
    if (number < ARRAY_SIZE(extensions))
        return extensions[number];
    number -= ARRAY_SIZE(extensions);
    for (unsigned i = 0; i < ARRAY_SIZE(optional); i++) {
        if ((mask & optional[i].bit) && number-- == 0)
            return optional[i].name;
    }
    return NULL;
}
static unsigned extension_count(unsigned mask) {
    unsigned count = ARRAY_SIZE(extensions);
    for (unsigned i = 0; i < ARRAY_SIZE(optional); i++) {
        if (mask & optional[i].bit)
            count++;
    }
    return count;
}
static void write_extensions(char* out, unsigned count, unsigned mask) {
    for (unsigned i = 0; i < count; i++) {
        if (i)
            *out++ = ' ';
        const char* name = extension_at(i, mask);
        size_t length = strlen(name);
        memcpy(out, name, length);
        out += length;
    }
    *out = '\0';
}
static char base_string[8192];
static pthread_once_t base_once = PTHREAD_ONCE_INIT;
static void make_base_string(void) { write_extensions(base_string, ARRAY_SIZE(extensions), 0); }

const char* getGLExtensions(int* count) {
    GLRenderer* renderer = currentRenderer;
    unsigned mask = optional_mask(renderer);
    unsigned total = extension_count(mask);
    if (count)
        *count = total;
    if (!mask) {
        pthread_once(&base_once, make_base_string);
        return base_string;
    }
    if (!renderer->extensions) {
        size_t size = 0;
        for (unsigned i = 0; i < total; i++)
            size += strlen(extension_at(i, mask)) + 1;
        renderer->extensions = malloc(size);
        if (!renderer->extensions) {
            if (!renderer->apiError)
                renderer->apiError = GL_OUT_OF_MEMORY;
            return NULL;
        }
        write_extensions(renderer->extensions, total, mask);
    }
    return renderer->extensions;
}
const char* gd_extension_at(unsigned i) {
    return extension_at(i, optional_mask(currentRenderer));
}
