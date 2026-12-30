#include "shader_converter.h"
#include "string_utils.h"
#include "shader_material.h"
#include "gl_context.h"
#include "shader_preprocess.h"
#include "gl_renderer.h"
extern unsigned gd_diagUseProgram, gd_diagUniforms, gd_diagUniformResets;

#if DEBUG_MODE
#include "debug_utils.h"
#endif

#define GL_VOID 0XFF01
#define GL_INTERFACE_BLOCK 0XFF02
#define GL_NUMERIC_STRUCT 0XFF03

#define TYPE_QUALIFIER_BUFFER 7
#define TYPE_QUALIFIER_NONE 0
#define TYPE_QUALIFIER_CONST 1
#define TYPE_QUALIFIER_IN 2
#define TYPE_QUALIFIER_OUT 3
#define TYPE_QUALIFIER_UNIFORM 4
#define TYPE_QUALIFIER_ATTRIBUTE 5
#define TYPE_QUALIFIER_VARYING 6

#define FLAG_BUILTIN_COLOR (1<<0)
#define FLAG_BUILTIN_SECONDARY_COLOR (1<<1)
#define FLAG_BUILTIN_VERTEX (1<<2)
#define FLAG_BUILTIN_NORMAL (1<<3)
#define FLAG_BUILTIN_MULTITEXCOORD (1<<4)
#define FLAG_BUILTIN_FOGCOORD (1<<5)
#define FLAG_BUILTIN_MODEL_VIEW_MATRIX (1<<6)
#define FLAG_BUILTIN_PROJECTION_MATRIX (1<<7)
#define FLAG_BUILTIN_MODEL_VIEW_PROJECTION_MATRIX (1<<8)
#define FLAG_BUILTIN_TEXTURE_MATRIX (1<<9)
#define FLAG_BUILTIN_FRONT_COLOR (1<<10)
#define FLAG_BUILTIN_BACK_COLOR (1<<11)
#define FLAG_BUILTIN_FRONT_SECONDARY_COLOR (1<<12)
#define FLAG_BUILTIN_BACK_SECONDARY_COLOR (1<<13)
#define FLAG_BUILTIN_TEXCOORD (1<<14)
#define FLAG_BUILTIN_FOG_FRAGCOORD (1<<15)
#define FLAG_BUILTIN_FRAG_COLOR (1<<16)
#define FLAG_HAS_OPERATORS (1<<17)
#define FLAG_BUILTIN_FOG (1<<18)
#define FLAG_SHADER_EXTENSIONS (1<<19)
#define FLAG_FTRANSFORM (1<<20)
#define FLAG_LIGHT_SOURCE (1<<21)
#define FLAG_MATERIAL (1<<22)
#define FLAG_NORMAL_MATRIX (1<<23)
#define FLAG_DESKTOP_COMPATIBILITY (1u<<24)

#define IS_GL_FLOAT_TYPE(type) (type == GL_FLOAT || type == GL_FLOAT_VEC2 || type == GL_FLOAT_VEC3 || type == GL_FLOAT_VEC4)
#define IS_GL_INT_TYPE(type) (type == GL_INT || type == GL_INT_VEC2 || type == GL_INT_VEC3 || type == GL_INT_VEC4)
#define IS_OPERATOR(chr) (chr == '=' || chr == '+' || chr == '-' || chr == '/' || chr == '*' || chr == '>' || chr == '<' || chr == '?' || chr == ':')

struct ReservedBuiltinWord {
    char* name;
    char* replace;
    uint32_t flags;
    GLenum shaderType;
};

struct ReservedWord {
    char* name;
    char* replace;
    GLenum shaderType;
};

typedef struct Subword {
    char* word;
    int start;
    int end;
    void* tag;
} Subword;

static struct ReservedBuiltinWord reservedBuiltinWords[] = {
    {"gl_Color", NULL, FLAG_BUILTIN_COLOR, GL_VERTEX_SHADER},
    {"gl_SecondaryColor", NULL, FLAG_BUILTIN_SECONDARY_COLOR, GL_VERTEX_SHADER},
    {"gl_Vertex", NULL, FLAG_BUILTIN_VERTEX, GL_VERTEX_SHADER},
    {"gl_Normal", NULL, FLAG_BUILTIN_NORMAL, GL_VERTEX_SHADER},
    {"gl_MultiTexCoord", NULL, FLAG_BUILTIN_MULTITEXCOORD, GL_VERTEX_SHADER},
    {"gl_FogCoord", NULL, FLAG_BUILTIN_FOGCOORD, GL_VERTEX_SHADER},
    {"gl_ModelViewMatrix", NULL, FLAG_BUILTIN_MODEL_VIEW_MATRIX, GL_VERTEX_SHADER},
    {"gl_ProjectionMatrix", NULL, FLAG_BUILTIN_PROJECTION_MATRIX, GL_VERTEX_SHADER},
    {"gl_ModelViewProjectionMatrix", NULL, FLAG_BUILTIN_MODEL_VIEW_PROJECTION_MATRIX, GL_VERTEX_SHADER},
    {"gl_TextureMatrix", NULL, FLAG_BUILTIN_TEXTURE_MATRIX, GL_VERTEX_SHADER},
    {"gl_FrontColor", NULL, FLAG_BUILTIN_FRONT_COLOR, GL_VERTEX_SHADER},
    {"gl_BackColor", NULL, FLAG_BUILTIN_BACK_COLOR, GL_VERTEX_SHADER},
    {"gl_FrontSecondaryColor", NULL, FLAG_BUILTIN_FRONT_SECONDARY_COLOR, GL_VERTEX_SHADER},
    {"gl_BackSecondaryColor", NULL, FLAG_BUILTIN_BACK_SECONDARY_COLOR, GL_VERTEX_SHADER},
    {"gl_TexCoord", NULL, FLAG_BUILTIN_TEXCOORD, GL_NONE},
    {"gl_Color", "(gl_FrontFacing ? gd_FrontColor : gd_BackColor)", (FLAG_BUILTIN_FRONT_COLOR | FLAG_BUILTIN_BACK_COLOR), GL_FRAGMENT_SHADER},
    {"gl_SecondaryColor", "(gl_FrontFacing ? gd_FrontSecondaryColor : gd_BackSecondaryColor)", (FLAG_BUILTIN_FRONT_SECONDARY_COLOR | FLAG_BUILTIN_BACK_SECONDARY_COLOR), GL_FRAGMENT_SHADER},
    {"gl_FragColor", NULL, FLAG_BUILTIN_FRAG_COLOR, GL_FRAGMENT_SHADER},
    {"gl_FragData[0]", "gd_FragColor", FLAG_BUILTIN_FRAG_COLOR, GL_FRAGMENT_SHADER},
    {"gl_FogFragCoord", NULL, FLAG_BUILTIN_FOG_FRAGCOORD, GL_NONE},
    {"gl_Fog", NULL, FLAG_BUILTIN_FOG, GL_NONE},
    {"gl_LightSource", NULL, FLAG_LIGHT_SOURCE, GL_NONE},
    {"gl_FrontMaterial", NULL, FLAG_MATERIAL, GL_NONE},
    {"gl_BackMaterial", NULL, FLAG_MATERIAL, GL_NONE},
    {"gl_NormalMatrix", NULL, FLAG_NORMAL_MATRIX, GL_VERTEX_SHADER}
};

static struct ReservedWord reservedWords[] = {
    {"attribute", "in", GL_VERTEX_SHADER},
    {"varying", "out", GL_VERTEX_SHADER},
    {"varying", "in", GL_FRAGMENT_SHADER},
    {"sampler1D", "sampler2D", GL_FRAGMENT_SHADER},
    {"texture2D", "texture", GL_FRAGMENT_SHADER},
    {"texture2DLod", "textureLod", GL_FRAGMENT_SHADER},
    {"texture2DProj", "textureProj", GL_FRAGMENT_SHADER},
    {"texture2DGradARB", "textureGrad", GL_FRAGMENT_SHADER},
    {"texture2DLodOffset", "textureLodOffset", GL_FRAGMENT_SHADER},
    {"texture3D", "texture", GL_FRAGMENT_SHADER},
    {"textureCube", "texture", GL_FRAGMENT_SHADER},
    {"filter", "gd_Filter", GL_FRAGMENT_SHADER},
    {"sample", "gd_Sample", GL_FRAGMENT_SHADER},
    {"texture", "gd_Texture", GL_FRAGMENT_SHADER}
};

static char* allowedExtensions[] = {"GL_ARB_shader_texture_lod", "GL_ARB_sample_shading"};
static const char sampleShadingExtension[] = "GL_ARB_sample_shading";

static bool startsWithPreprocessor(char* name, char* line) {
    return line[0] == '#' && cstartswith(name, ltrim(line+1));
}

static bool isFunctionName(char* line, int start, int end) {
    char oldChar = line[end];
    line[end] = '\0';
    bool invalid = strchr(line+start, '.') || strchr(line+start, '[');
    line[end] = oldChar;
    return !invalid && *ltrim(line+end) == '(';
}

static uint8_t getGLTypeComponentCount(GLenum type) {
    switch (type) {
        case GL_FLOAT_VEC2:
        case GL_INT_VEC2:
        case GL_UNSIGNED_INT_VEC2:
            return 2;
        case GL_FLOAT_VEC3:
        case GL_INT_VEC3:
        case GL_UNSIGNED_INT_VEC3:
            return 3;
        case GL_FLOAT_VEC4:
        case GL_INT_VEC4:
        case GL_UNSIGNED_INT_VEC4:
            return 4;
        default:
            return 1;
    }
}

static int getTypeQualifierAsEnum(char* name) {
    if (strcmp(name, "const") == 0) return TYPE_QUALIFIER_CONST;
    else if (strcmp(name, "in") == 0) return TYPE_QUALIFIER_IN;
    else if (strcmp(name, "out") == 0) return TYPE_QUALIFIER_OUT;
    else if (strcmp(name, "uniform") == 0) return TYPE_QUALIFIER_UNIFORM;
    else if (strcmp(name, "attribute") == 0) return TYPE_QUALIFIER_ATTRIBUTE;
    else if (strcmp(name, "varying") == 0) return TYPE_QUALIFIER_VARYING;
    else if (strcmp(name, "buffer") == 0) return TYPE_QUALIFIER_BUFFER;
    return 0;
}

static const char* getTypeQualifierAsString(uint8_t qualifier) {
    switch (qualifier) {
        case TYPE_QUALIFIER_CONST: return "const";
        case TYPE_QUALIFIER_IN: return "in";
        case TYPE_QUALIFIER_OUT: return "out";
        case TYPE_QUALIFIER_UNIFORM: return "uniform";
        case TYPE_QUALIFIER_ATTRIBUTE: return "attribute";
        case TYPE_QUALIFIER_VARYING: return "varying";
        case TYPE_QUALIFIER_BUFFER: return "buffer";
        default:
            return "";
    }
}

static GLenum getGLTypeAsEnum(char* name) {
    if (strcmp(name, "int") == 0) return GL_INT;
    else if (strcmp(name, "uint") == 0) return GL_UNSIGNED_INT;
    else if (strcmp(name, "uvec2") == 0) return GL_UNSIGNED_INT_VEC2;
    else if (strcmp(name, "uvec3") == 0) return GL_UNSIGNED_INT_VEC3;
    else if (strcmp(name, "uvec4") == 0) return GL_UNSIGNED_INT_VEC4;
    else if (strcmp(name, "bool") == 0) return GL_BOOL;
    else if (strcmp(name, "float") == 0) return GL_FLOAT;
    else if (strcmp(name, "vec2") == 0) return GL_FLOAT_VEC2;
    else if (strcmp(name, "vec3") == 0) return GL_FLOAT_VEC3;
    else if (strcmp(name, "vec4") == 0) return GL_FLOAT_VEC4;
    else if (strcmp(name, "ivec2") == 0) return GL_INT_VEC2;
    else if (strcmp(name, "ivec3") == 0) return GL_INT_VEC3;
    else if (strcmp(name, "ivec4") == 0) return GL_INT_VEC4;
    else if (strcmp(name, "bvec2") == 0) return GL_BOOL_VEC2;
    else if (strcmp(name, "bvec3") == 0) return GL_BOOL_VEC3;
    else if (strcmp(name, "bvec4") == 0) return GL_BOOL_VEC4;
    else if (strcmp(name, "mat2") == 0) return GL_FLOAT_MAT2;
    else if (strcmp(name, "mat3") == 0) return GL_FLOAT_MAT3;
    else if (strcmp(name, "mat4") == 0) return GL_FLOAT_MAT4;
    else if (strcmp(name,"sampler1D")==0) return GL_SAMPLER_1D;
    else if (strcmp(name, "sampler2D") == 0) return GL_SAMPLER_2D;
    else if (strcmp(name, "sampler3D") == 0) return GL_SAMPLER_3D;
    else if (strcmp(name, "sampler2DArray") == 0) return GL_SAMPLER_2D_ARRAY;
    else if (strcmp(name, "sampler2DArrayShadow") == 0) return GL_SAMPLER_2D_ARRAY_SHADOW;
    else if (strcmp(name, "isampler2D") == 0) return GL_INT_SAMPLER_2D;
    else if (strcmp(name, "isampler3D") == 0) return GL_INT_SAMPLER_3D;
    else if (strcmp(name, "isampler2DArray") == 0) return GL_INT_SAMPLER_2D_ARRAY;
    else if (strcmp(name, "isamplerCube") == 0) return GL_INT_SAMPLER_CUBE;
    else if (strcmp(name, "usampler2D") == 0) return GL_UNSIGNED_INT_SAMPLER_2D;
    else if (strcmp(name, "usampler3D") == 0) return GL_UNSIGNED_INT_SAMPLER_3D;
    else if (strcmp(name, "usampler2DArray") == 0) return GL_UNSIGNED_INT_SAMPLER_2D_ARRAY;
    else if (strcmp(name, "usamplerCube") == 0) return GL_UNSIGNED_INT_SAMPLER_CUBE;
    else if (strcmp(name, "sampler2DShadow") == 0) return GL_SAMPLER_2D_SHADOW;
    else if (strcmp(name, "samplerCube") == 0) return GL_SAMPLER_CUBE;
    else if (strcmp(name, "samplerCubeShadow") == 0) return GL_SAMPLER_CUBE_SHADOW;
    else if (strcmp(name, "void") == 0) return GL_VOID;
    return GL_NONE;
}

static const char* getGLTypeAsString(GLenum type) {
    switch (type) {
        case GL_UNSIGNED_INT: return "uint";
        case GL_UNSIGNED_INT_VEC2: return "uvec2";
        case GL_UNSIGNED_INT_VEC3: return "uvec3";
        case GL_UNSIGNED_INT_VEC4: return "uvec4";
        case GL_INT: return "int";
        case GL_BOOL: return "bool";
        case GL_FLOAT: return "float";
        case GL_FLOAT_VEC2: return "vec2";
        case GL_FLOAT_VEC3: return "vec3";
        case GL_FLOAT_VEC4: return "vec4";
        case GL_INT_VEC2: return "ivec2";
        case GL_INT_VEC3: return "ivec3";
        case GL_INT_VEC4: return "ivec4";
        case GL_BOOL_VEC2: return "bvec2";
        case GL_BOOL_VEC3: return "bvec3";
        case GL_BOOL_VEC4: return "bvec4";
        case GL_FLOAT_MAT2: return "mat2";
        case GL_FLOAT_MAT3: return "mat3";
        case GL_FLOAT_MAT4: return "mat4";
        case GL_SAMPLER_1D:
        case GL_SAMPLER_2D: return "sampler2D";
        case GL_SAMPLER_2D_ARRAY: return "sampler2DArray";
        case GL_SAMPLER_2D_ARRAY_SHADOW: return "sampler2DArrayShadow";
        case GL_INT_SAMPLER_2D: return "isampler2D";
        case GL_INT_SAMPLER_3D: return "isampler3D";
        case GL_INT_SAMPLER_2D_ARRAY: return "isampler2DArray";
        case GL_INT_SAMPLER_CUBE: return "isamplerCube";
        case GL_UNSIGNED_INT_SAMPLER_2D: return "usampler2D";
        case GL_UNSIGNED_INT_SAMPLER_3D: return "usampler3D";
        case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY: return "usampler2DArray";
        case GL_UNSIGNED_INT_SAMPLER_CUBE: return "usamplerCube";
        case GL_SAMPLER_3D: return "sampler3D";
        case GL_SAMPLER_2D_SHADOW: return "sampler2DShadow";
        case GL_SAMPLER_CUBE: return "samplerCube";
        case GL_SAMPLER_CUBE_SHADOW: return "samplerCubeShadow";
        case GL_VOID: return "void";
        default: return NULL;
    }
}

static char* stringifyShaderVariable(ShaderVariable* variable) {
    char result[1024] = {0};
    if (variable->type == GL_INTERFACE_BLOCK) {
        strcat(result, getTypeQualifierAsString(variable->typeQualifier));
        strcat(result, " ");
        strcat(result, variable->blockName);
        strcat(result, " {");

        ShaderVariable* member = variable->members;
        while (member) {
            strcat(result, " ");
            char* string = stringifyShaderVariable(member);
            strcat(result, string);
            free(string);
            member = member->members;
        }

        strcat(result, " }");
    }
    else {
        if (variable->typeQualifier != TYPE_QUALIFIER_NONE) {
            strcat(result, getTypeQualifierAsString(variable->typeQualifier));
            strcat(result, " ");
        }

        strcat(result, getGLTypeAsString(variable->type));
    }

    strcat(result, " ");
    strcat(result, variable->name);
    if (variable->arraySize > 0) {
        char value[8];
        sprintf(value, "%d", variable->arraySize);
        strcat(result, "[");
        strcat(result, value);
        strcat(result, "]");
    }
    strcat(result, ";");
    return strdup(result);
}

static void removeDefinedMacro(ShaderCode* shaderCode, char* line) {
    char* macroName = strwrd(line + 6, NULL, NULL);
    if (macroName) {
        int index = ArrayMap_indexOfKey(&shaderCode->definedMacros, macroName);
        if (index >= 0) {
            MEMFREE(shaderCode->definedMacros.entries[index].key);
            MEMFREE(shaderCode->definedMacros.entries[index].value);
            ArrayMap_removeAt(&shaderCode->definedMacros, index);
        }
    }
}

static void extractDefinedMacro(ShaderCode* shaderCode, char* line) {
    if (!startsWithPreprocessor("define", line)) return;

    char* chr = line + 7;
    int nameStart = -1;
    char* macroName = NULL;
    char* macroValue = NULL;

    while (1) {
        if (isalnum(*chr) || *chr == '_') {
            if (nameStart == -1) nameStart = chr - line;
        }
        else if (nameStart != -1) {
            int len = chr - line - nameStart;
            if (*chr == ' ') {
                macroName = substr(line, nameStart, len);
                while (isspace(*++chr));
                if (*chr) macroValue = strdup(chr);
                break;
            }
            break;
        }

        if (!*chr) break;
        chr++;
    }

    if (macroName && macroValue) {
        for (int i = 0; i < shaderCode->definedMacros.size; i++) {
            ArrayMap_Entry* definedMacro = &shaderCode->definedMacros.entries[i];
            macroValue = strwrd_replace(definedMacro->key, definedMacro->value, macroValue);
            definedMacro->value = strwrd_replace(macroName, macroValue, definedMacro->value);
        }

        ArrayMap_put(&shaderCode->definedMacros, macroName, macroValue);
    }
    else {
        MEMFREE(macroName);
        MEMFREE(macroValue);
    }
}

static void extractLayoutQualifiers(char* line, ArrayMap* result) {
    char* chr = line;
    bool started = false;
    int nameStart = -1;
    int nameEnd = -1;
    char* qualifierName = NULL;
    char* qualifierValue = NULL;

    while (*chr) {
        if (*chr == '(') {
            started = true;
        }
        else if (started) {
            if (isalnum(*chr) || *chr == '_') {
                if (nameStart == -1) nameStart = chr - line;
            }
            else if (nameStart != -1 && nameEnd == -1) {
                nameEnd = chr - line;
            }
        }

        if ((*chr == ',' || *chr == '=' || *chr == ')') && nameStart != -1 && nameEnd != -1) {
            if (*chr == '=') {
                qualifierName = substr(line, nameStart, nameEnd-nameStart);
            }
            else if (*chr == ',' || *chr == ')') {
                qualifierValue = substr(line, nameStart, nameEnd-nameStart);
            }

            if (qualifierName && qualifierValue) {
                ArrayMap_put(result, qualifierName, qualifierValue);
                qualifierName = NULL;
                qualifierValue = NULL;
            }
            else if (qualifierValue) {
                ArrayMap_put(result, qualifierValue, NULL);
                qualifierValue = NULL;
            }

            nameStart = -1;
            nameEnd = -1;
        }

        if (started && *chr == ')') break;
        chr++;
    }

    MEMFREE(qualifierName);
    MEMFREE(qualifierValue);
}

static int extractShaderFunctionParams(char* line, IntArray* declaredTypes, IntArray* ranges) {
    char* chr = line;
    int groupCount = 0;
    bool started = false;
    int nameStart = -1;
    int paramsCount = 0;

    while (*chr) {
        if (*chr == '(') {
            started = true;
            groupCount++;
            if (groupCount > 1 && nameStart == -1) nameStart = chr - line;
        }
        else if (*chr == ')') {
            groupCount--;
        }
        else if (groupCount == 1 && nameStart == -1 && !isspace(*chr)) {
            nameStart = chr - line;
        }

        if (((*chr == ',' && groupCount == 1) || (*chr == ')' && groupCount == 0)) && nameStart != -1) {
            if (declaredTypes) {
                GLenum paramType = GL_NONE;
                char* start = line + nameStart;
                do {
                    char* end;
                    start = strwrd(start, NULL, &end);
                    if (!start) break;
                    char old = end[0];
                    end[0] = '\0';
                    paramType = getGLTypeAsEnum(start);
                    end[0] = old;
                    start = end;
                }
                while (paramType == GL_NONE);
                IntArray_add(declaredTypes, paramType);
            }
            if (ranges) {
                int nameEnd = chr - line;
                while (isspace(line[nameEnd-1])) nameEnd--;
                IntArray_add(ranges, nameStart);
                IntArray_add(ranges, nameEnd);
            }

            paramsCount++;
            nameStart = -1;
        }

        if (started && *chr == ')' && groupCount == 0) break;
        chr++;
    }

    return paramsCount;
}

static void extractShaderDataTypes(ShaderCode* shaderCode, char* line) {
    char* chr = line;
    int nameStart = -1;
    GLenum componentType = GL_NONE;
    uint8_t typeQualifier = TYPE_QUALIFIER_NONE;
    int location = -1;
    bool commaStarted = false;

    while (1) {
        if (*chr == '{') {
            if (shaderCode->lastInterfaceBlock) {
                shaderCode->lastInterfaceBlock->outOfScope = false;
                typeQualifier = TYPE_QUALIFIER_NONE;
                location = -1;
            }

            shaderCode->scopeCount++;
            if (shaderCode->lastFunction && !shaderCode->lastFunction->hasBody && shaderCode->scopeCount == 1) {
                shaderCode->lastFunction->hasBody = true;
            }
        }
        else if (*chr == '}' && shaderCode->scopeCount > 0) {
            if (shaderCode->lastInterfaceBlock && !shaderCode->lastInterfaceBlock->outOfScope) {
                shaderCode->lastVariable = shaderCode->lastInterfaceBlock;
                shaderCode->lastInterfaceBlock = NULL;
            }
            else {
                for (int i = 0; i < shaderCode->variables.size; i++) {
                    ShaderVariable* variable = shaderCode->variables.entries[i].value;
                    if (variable->scopeId == shaderCode->scopeCount) variable->outOfScope = true;
                }
            }
            shaderCode->scopeCount--;

            if (shaderCode->lastFunction && shaderCode->scopeCount == 0 && shaderCode->lastFunction->hasBody) {
                shaderCode->lastFunction->lineEnd = shaderCode->lines.size;
                ArrayList_add(&shaderCode->functions, shaderCode->lastFunction);
                shaderCode->lastFunction = NULL;
            }
        }

        if (shaderCode->lastFunction) {
            if (*chr == '(') {
                shaderCode->groupCount++;
            }
            else if (*chr == ')' && shaderCode->groupCount > 0) {
                shaderCode->groupCount--;
            }
            else if (*chr == ';' && shaderCode->groupCount == 0 && !shaderCode->lastFunction->hasBody) {
                shaderCode->lastFunction->lineEnd = shaderCode->lines.size;
                ArrayList_add(&shaderCode->functions, shaderCode->lastFunction);
                shaderCode->lastFunction = NULL;
            }
        }

        if (shaderCode->lastVariable) {
            bool addVariable = false;

            if (*chr == ';') {
                if (shaderCode->lastVariable->type == GL_INTERFACE_BLOCK) {
                    if (!shaderCode->lastVariable->name && nameStart != -1) {
                        int nameEnd = chr - line;
                        shaderCode->lastVariable->name = substr(line, nameStart, nameEnd-nameStart);
                    }

                    if (!shaderCode->lastVariable->name) {
                        shaderCode->lastVariable->anonymousBlock = true;
                        shaderCode->lastVariable->name = strdup(shaderCode->lastVariable->blockName);
                    }
                    ArrayMap_put(&shaderCode->variables, shaderCode->lastVariable->name, shaderCode->lastVariable);
                    shaderCode->lastVariable = NULL;
                }
                else {
                    if (commaStarted) {
                        addVariable = true;
                        commaStarted = false;
                    }
                    else shaderCode->lastVariable = NULL;
                }
            }
            else if (*chr == '=') {
                shaderCode->lastVariable = NULL;
                commaStarted = false;
            }
            else if (*chr == ',') {
                if (commaStarted) addVariable = true;
                else shaderCode->lastVariable = NULL;
            }
            else if (shaderCode->lastVariable->type == GL_INTERFACE_BLOCK && *chr == '[') {
                if (!shaderCode->lastVariable->name && nameStart != -1) {
                    int nameEnd = chr - line;
                    shaderCode->lastVariable->name = substr(line, nameStart, nameEnd-nameStart);
                }

                int arraySize = extractVariableArrayIndex(chr);
                if (arraySize > 0) shaderCode->lastVariable->arraySize = arraySize;
            }

            if (addVariable && nameStart != -1) {
                int nameEnd = chr - line;
                ShaderVariable* variable = memdup(shaderCode->lastVariable, sizeof(ShaderVariable));
                variable->name = substr(line, nameStart, nameEnd-nameStart);
                variable->next = NULL;
                shaderCode->lastVariable->next = variable;
                shaderCode->lastVariable = variable;
                ArrayMap_put(&shaderCode->variables, variable->name, variable);
                nameStart = -1;
            }

            if (*chr == ';') shaderCode->lastVariable = NULL;
        }

        if (isalnum(*chr) || *chr == '_' || *chr == '#') {
            if (nameStart == -1) nameStart = chr - line;
        }
        else if (nameStart != -1) {
            int nameEnd = chr - line;
            char* name = line + nameStart;

            if (startsWithPreprocessor("define", name)) break;

            if (shaderCode->lastInterfaceBlock && shaderCode->lastInterfaceBlock->outOfScope) {
                MEMFREE(shaderCode->lastInterfaceBlock->blockName);
                MEMFREE(shaderCode->lastInterfaceBlock);
            }

            if (componentType != GL_NONE) {
                if (!isdigit(name[0])) {
                    if (*ltrim(chr) == '(') {
                        if (!shaderCode->lastFunction) {
                            ShaderFunction* function = calloc(1, sizeof(ShaderFunction));
                            function->name = substr(line, nameStart, nameEnd-nameStart);
                            function->returnType = componentType;
                            function->lineStart = shaderCode->lines.size;
                            shaderCode->lastFunction = function;
                            shaderCode->groupCount++;
                            extractShaderFunctionParams(name, &function->paramTypes, NULL);
                        }
                    }
                    else if (!shaderCode->lastVariable) {
                        int scopeId = shaderCode->scopeCount == 0 && shaderCode->lastFunction ? 1 : shaderCode->scopeCount;
                        ShaderVariable* variable = calloc(1, sizeof(ShaderVariable));
                        variable->name = substr(line, nameStart, nameEnd-nameStart);
                        variable->type = componentType;
                        variable->scopeId = scopeId;
                        variable->groupId = shaderCode->groupCount;
                        variable->typeQualifier = typeQualifier;
                        variable->location = location;
                        variable->lineStart = shaderCode->lines.size;

                        if (shaderCode->lastInterfaceBlock && !shaderCode->lastInterfaceBlock->outOfScope) {
                            ShaderVariable* last = shaderCode->lastInterfaceBlock;
                            while (last->members) last = last->members;
                            last->members = variable;
                            variable->isMember = true;
                        }

                        if (*chr == '[') {
                            int arraySize = extractVariableArrayIndex(chr);
                            if (arraySize > 0) variable->arraySize = arraySize;
                        }
                        else if (shaderCode->groupCount == 0 && *ltrim(chr) == ',') {
                            shaderCode->lastVariable = variable;
                            commaStarted = true;
                        }

                        if (!variable->isMember) ArrayMap_put(&shaderCode->variables, variable->name, variable);
                    }
                }

                componentType = GL_NONE;
                typeQualifier = TYPE_QUALIFIER_NONE;
                location = -1;
            }
            else {
                if (cstartswith("layout", name) && *ltrim(chr) == '(') {
                    ArrayMap layoutQualifiers = {0};
                    extractLayoutQualifiers(chr, &layoutQualifiers);
                    char* value = ArrayMap_get(&layoutQualifiers, "location");
                    if (value && is_int(value)) location = strtol(value, NULL, 10);
                    ArrayMap_free(&layoutQualifiers, true, true);
                }
                else if (*chr == ' ') {
                    bool constructorCall = *ltrim(chr) == '(';
                    char oldChar = line[nameEnd];
                    line[nameEnd] = '\0';

                    int enumValue = 0;
                    if ((enumValue = getGLTypeAsEnum(name)) != GL_NONE) {
                        /* A spaced constructor, e.g. int (joint + 1), is not
                           a declaration of joint. Keep its original type. */
                        if (!constructorCall) componentType = enumValue;
                    }
                    else if (componentType == GL_NONE && (
                             typeQualifier == TYPE_QUALIFIER_IN ||
                             typeQualifier == TYPE_QUALIFIER_OUT ||
                             typeQualifier == TYPE_QUALIFIER_UNIFORM ||
                             typeQualifier == TYPE_QUALIFIER_BUFFER)) {
                        ShaderVariable* variable = calloc(1, sizeof(ShaderVariable));
                        variable->blockName = strdup(name);
                        variable->type = GL_INTERFACE_BLOCK;
                        variable->typeQualifier = typeQualifier;
                        variable->location = location;
                        variable->lineStart = shaderCode->lines.size;
                        variable->outOfScope = true;
                        shaderCode->lastInterfaceBlock = variable;
                    }
                    else if ((enumValue = getTypeQualifierAsEnum(name)) != TYPE_QUALIFIER_NONE) {
                        typeQualifier = enumValue;
                    }

                    line[nameEnd] = oldChar;
                }
            }

            nameStart = -1;
        }

        if (*chr == '\0') break;
        chr++;
    }
}

static char* implicitConvertIntToFloat(ShaderCode* shaderCode, char* line) {
    int i;
    int wordStart = -1;
    int wordEnd = -1;
    bool operatorFound = 0;
    bool groupStarted = false;
    int bracketCount = 0;

    ArrayList subwords = {0};
    bool hasOperator = false;

    i = 0;
    while (1) {
        char chr = line[i];

        if (chr == '[') {
            if (bracketCount == 0) {
                wordStart = i + 1;
                hasOperator = false;
            }
            bracketCount++;
        }
        else if (chr == ']') {
            bracketCount--;
            if (bracketCount == 0 && hasOperator) {
                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = substr(line, wordStart, i - wordStart);
                subword->start = wordStart;
                subword->end = i;
                ArrayList_add(&subwords, subword);
                wordStart = -1;
            }
        }
        else if (bracketCount > 0 && IS_OPERATOR(chr)) {
            hasOperator = true;
        }

        if (chr == '\0') break;
        i++;
    }

    if (subwords.size > 0) {
        for (i = subwords.size-1; i >= 0; i--) {
            Subword* subword = subwords.elements[i];
            subword->word = implicitConvertIntToFloat(shaderCode, subword->word);
            char* oldLine = line;
            line = substr_replace(subword->word, subword->start, subword->end, line);
            free(oldLine);
            free(subword->word);
        }
        ArrayList_free(&subwords, true);
    }

    wordStart = -1;
    bracketCount = 0;

    i = 0;
    while (1) {
        char chr = line[i];

        if (chr == '[') bracketCount++;
        else if (chr == '(') groupStarted = true;
        else if (chr == ')') groupStarted = false;

        if (bracketCount > 0 && chr != ']') goto next;
        bool isSciNotation = wordStart != -1 && (chr == '-' || chr == '+') && (line[i-1] == 'e' || line[i-1] == 'E') && isdigit(line[wordStart]);

        if (isalnum(chr) || chr == '_' || chr == '.' || bracketCount > 0 || isSciNotation) {
            if (wordStart == -1) wordStart = i;
        }
        else if (wordStart != -1 && wordEnd == -1) {
            wordEnd = i;
            bool isFunction = isFunctionName(line, wordStart, wordEnd);

            if ((operatorFound || groupStarted) && !isFunction && (isalnum(line[wordStart]) || line[wordStart] == '_')) {
                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = substr(line, wordStart, wordEnd - wordStart);
                subword->start = wordStart;
                subword->end = wordEnd;
                ArrayList_add(&subwords, subword);

                if (groupStarted) {
                    wordStart = -1;
                    wordEnd = -1;
                }
            }

            char* name = wordStart>=0?line+wordStart:line+i;
            if (cstartswith("float", name) ||
                cstartswith("vec2", name) ||
                cstartswith("vec3", name) ||
                cstartswith("vec4", name) || operatorFound) {
                wordStart = -1;
                wordEnd = -1;
                operatorFound = false;
            }

            groupStarted = false;
        }

        if (chr == ']') bracketCount--;

        bool hasWord = wordStart != -1 && wordEnd != -1;
        if ((hasWord && (chr == '(' || chr == ')' || chr == ',' || chr == ';' ||
                         strncmp(line + wordStart, "return", wordEnd - wordStart) == 0))) {
            wordStart = -1;
            wordEnd = -1;
            operatorFound = false;
            hasWord = false;
        }

        if (IS_OPERATOR(chr)) {
            bool skip = (!hasWord && groupStarted) || isSciNotation;
            if ((chr == '+' || chr == '-') && wordStart != -1) {
                char* prev = &line[i];
                if(prev>line)--prev;
                while(prev>line&&isspace((unsigned char)*prev))--prev;
                char* next=&line[i+1];
                while(*next&&isspace((unsigned char)*next))++next;
                if (*prev == '+' || *prev == '-' ||
                    *next == '+' || *next == '-') skip = true;
            }

            if (!skip) {
                if (hasWord) {
                    Subword* subword = calloc(1, sizeof(Subword));
                    subword->word = substr(line, wordStart, wordEnd - wordStart);
                    subword->start = wordStart;
                    subword->end = wordEnd;
                    ArrayList_add(&subwords, subword);
                }

                operatorFound = i != wordStart;
                wordStart = -1;
                wordEnd = -1;
            }
        }

        next:
        if (chr == '\0') break;
        i++;
    }

    bool convert = false;
    for (i = subwords.size-1; i >= 0; i--) {
        Subword* subword = subwords.elements[i];
        char* name = subword->word;
        MARK_VARIABLE_NAME(name);

        char* operatorAdd = strchr(name, '+');
        if (operatorAdd) operatorAdd[0] = '\0';
        char* operatorSub = strchr(name, '-');
        if (operatorSub) operatorSub[0] = '\0';

        ShaderVariable* variable = ArrayMap_get(&shaderCode->variables, name);
        if (variable && IS_GL_FLOAT_TYPE(variable->type)) convert = true;
        subword->tag = variable;
        UNMARK_VARIABLE_NAME(name);
        if (operatorAdd) operatorAdd[0] = '+';
        if (operatorSub) operatorSub[0] = '-';
    }

    char* oldLine;
    for (i = subwords.size-1; i >= 0; i--) {
        Subword* subword = subwords.elements[i];

        if (convert) {
            char* macroValue = ArrayMap_get(&shaderCode->definedMacros, subword->word);
            char* value = macroValue ? macroValue : subword->word;

            if (is_int(value)) {
                char replace[8];
                sprintf(replace, "%s.0", value);
                line = substr_replace(replace, subword->start, subword->end, oldLine = line);
                free(oldLine);
            }
            else {
                ShaderVariable* variable = subword->tag;
                if (variable && IS_GL_INT_TYPE(variable->type)) {
                    char componentCount = getGLTypeComponentCount(variable->type);

                    char* bracket = strrchr(subword->word, ']');
                    char* dot = strchr(subword->word + (bracket ? bracket-subword->word : 0), '.');
                    if (dot) componentCount = strlen(dot + 1);

                    char replace[64];
                    if (componentCount > 1) {
                        sprintf(replace, "vec%d(%s)", componentCount, subword->word);
                    }
                    else sprintf(replace, "float(%s)", subword->word);
                    line = substr_replace(replace, subword->start, subword->end, oldLine = line);
                    free(oldLine);
                }
            }
        }

        free(subword->word);
    }

    ArrayList_free(&subwords, true);
    return line;
}

static GLenum textureCoordinateType(ShaderCode* code, char* expression);

static void checkBuiltinTextureFunctionParams(ShaderCode* shaderCode, char* line, int* index, uint8_t minComponentCount, IntArray* ranges, ArrayList* subwords) {
    int offset = *index;
    int paramCount = ranges->size / 2;

    if (paramCount >= 2) {
        int start = ranges->values[1*2+0] + offset;
        int end = ranges->values[1*2+1] + offset;
        char* name = line + start;

        char oldChar = line[end];
        line[end] = '\0';

        /* Parse the complete expression: a decimal point is not a swizzle,
         * and fields/calls/operators can change the coordinate shape. */
        GLenum type = textureCoordinateType(shaderCode, name);
        uint8_t componentCount = type == GL_NONE ? 0 : getGLTypeComponentCount(type);
        if (componentCount != 0 && componentCount < minComponentCount) {
            char* text = NULL;
            const char* padding = minComponentCount - componentCount == 2 ? ", 0.0, 0.0" : ", 0.0";
            if (asprintf(&text, "vec%d(%s%s)", minComponentCount, name, padding) >= 0) {
                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = text;
                subword->start = start;
                subword->end = end;
                ArrayList_add(subwords, subword);
                *index = end;
            }
        }
        line[end] = oldChar;
    }

    if (paramCount >= 3) {
        int start = ranges->values[2*2+0] + offset;
        int end = ranges->values[2*2+1] + offset;
        char* name = line + start;

        char oldChar = line[end];
        line[end] = '\0';

        char text[256];
        sprintf(text, "float(%s)", name);
        line[end] = oldChar;

        Subword* subword = calloc(1, sizeof(Subword));
        subword->word = strdup(text);
        subword->start = start;
        subword->end = end;
        ArrayList_add(subwords, subword);
        *index = end;
    }
}

static void checkBuiltinMathFunctionIntParams(ShaderCode* shaderCode, char* line, int* index, ArrayList* subwords) {
    int offset = *index;
    IntArray ranges = {0};
    extractShaderFunctionParams(line + offset, NULL, &ranges);
    int paramCount = ranges.size / 2;
    bool convert = false;

    for (int i = 0; i < paramCount && !convert; i++) {
        int start = ranges.values[i*2+0] + offset;
        int end = ranges.values[i*2+1] + offset;
        char* name = line + start;
        char oldChar = line[end];
        line[end] = '\0';
        convert = !is_int(name) && !cstartswith("int(", name);
        line[end] = oldChar;
    }

    if (convert) {
        for (int i = 0; i < paramCount; i++) {
            int start = ranges.values[i*2+0] + offset;
            int end = ranges.values[i*2+1] + offset;
            char* name = line + start;
            char oldChar = line[end];
            line[end] = '\0';

            if (is_int(name)) {
                char text[32];
                sprintf(text, "%s.0", name);

                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = strdup(text);
                subword->start = start;
                subword->end = end;
                ArrayList_add(subwords, subword);
                *index = MAX(*index, end);
            }

            line[end] = oldChar;
        }
    }

    IntArray_clear(&ranges);
}

static void checkDeclaredFunctionIntParams(ShaderCode* shaderCode,  char* functionName, char* line, int* index, ArrayList* subwords) {
    int offset = *index;
    int lineIndex = shaderCode->lines.size;
    for (int i = 0; i < shaderCode->functions.size; i++) {
        ShaderFunction* function = shaderCode->functions.elements[i];
        if (lineIndex <= function->lineStart || lineIndex <= function->lineEnd) continue;

        char oldChar = line[offset];
        line[offset] = '\0';
        bool found = strcmp(function->name, functionName) == 0;
        line[offset] = oldChar;
        if (!found) continue;

        IntArray ranges = {0};
        extractShaderFunctionParams(line + offset, NULL, &ranges);

        int paramCount = ranges.size / 2;
        if (paramCount == function->paramTypes.size) {
            for (int j = 0; j < paramCount; j++) {
                int start = ranges.values[j*2+0] + offset;
                int end = ranges.values[j*2+1] + offset;
                char* name = line + start;
                oldChar = line[end];

                line[end] = '\0';
                if (function->paramTypes.values[j] == GL_FLOAT && is_int(name)) {
                    char text[32];
                    sprintf(text, "%s.0", name);

                    Subword* subword = calloc(1, sizeof(Subword));
                    subword->word = strdup(text);
                    subword->start = start;
                    subword->end = end;
                    ArrayList_add(subwords, subword);
                    *index = MAX(*index, end);
                }
                line[end] = oldChar;
            }
        }

        IntArray_clear(&ranges);
    }
}

static char* implicitConvertFunctionParams(ShaderCode* shaderCode, char* line) {
    ArrayList subwords = {0};
    int i = 0;
    int nameStart = -1;
    int groupStart = -1;
    int groupCount = 0;

    i = 0;
    while (1) {
        char chr = line[i];

        if (chr == '(') {
            groupCount++;
        }
        else if (chr == ')') {
            groupCount--;
            if (groupCount == 0 && groupStart != -1) {
                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = substr(line, groupStart, i - groupStart);
                subword->start = groupStart;
                subword->end = i;
                ArrayList_add(&subwords, subword);
                groupStart = -1;
            }
        }

        if (isalnum(chr) || chr == '_') {
            if (nameStart == -1) nameStart = i;
        }
        else if (nameStart != -1) {
            if (isFunctionName(line, nameStart, i) && groupStart == -1) groupStart = i + 1;
            nameStart = -1;
        }

        if (chr == '\0') break;
        i++;
    }

    if (subwords.size > 0) {
        for (i = subwords.size-1; i >= 0; i--) {
            Subword* subword = subwords.elements[i];
            subword->word = implicitConvertFunctionParams(shaderCode, subword->word);
            char* oldLine = line;
            line = substr_replace(subword->word, subword->start, subword->end, line);
            free(oldLine);
            free(subword->word);
        }
        ArrayList_free(&subwords, true);
    }

    i = 0;
    nameStart = -1;
    while (1) {
        char chr = line[i];

        if (isalnum(chr) || chr == '_') {
            if (nameStart == -1) nameStart = i;
        }
        else if (nameStart != -1) {
            if (isFunctionName(line, nameStart, i)) {
                char oldChar = line[i];
                line[i] = '\0';
                char* name = line + nameStart;
                bool isBuiltinMathFunction = strcmp(name, "min") == 0 ||
                                             strcmp(name, "max") == 0 ||
                                             strcmp(name, "pow") == 0 ||
                                             strcmp(name, "mod") == 0 ||
                                             strcmp(name, "clamp") == 0 ||
                                             strcmp(name, "smoothstep") == 0;
                bool isBuiltinTextureFunction = !isBuiltinMathFunction && (strcmp(name, "texture") == 0 ||
                                                                           strcmp(name, "textureLod") == 0 ||
                                                                           strcmp(name, "textureProj") == 0);
                line[i] = oldChar;

                if (isBuiltinMathFunction) {
                    checkBuiltinMathFunctionIntParams(shaderCode, line, &i, &subwords);
                }
                else if (isBuiltinTextureFunction) {
                    if (cstartswith("textureProj", name)) {
                        IntArray ranges = {0};
                        extractShaderFunctionParams(line + i, NULL, &ranges);
                        checkBuiltinTextureFunctionParams(shaderCode, line, &i, 3, &ranges, &subwords);
                        IntArray_clear(&ranges);
                    }
                    else if (cstartswith("texture", name) || cstartswith("textureLod", name)) {
                        IntArray ranges = {0};
                        extractShaderFunctionParams(line + i, NULL, &ranges);
                        checkBuiltinTextureFunctionParams(shaderCode, line, &i, 2, &ranges, &subwords);
                        IntArray_clear(&ranges);
                    }
                }
                else checkDeclaredFunctionIntParams(shaderCode, name, line, &i, &subwords);
            }

            nameStart = -1;
        }

        if (chr == '\0') break;
        i++;
    }

    char* oldLine;
    for (i = subwords.size-1; i >= 0; i--) {
        Subword* subword = subwords.elements[i];
        line = substr_replace(subword->word, subword->start, subword->end, oldLine = line);
        free(oldLine);
        free(subword->word);
    }

    ArrayList_free(&subwords, true);
    return line;
}

/* Legacy builtin rewrites must match complete identifiers. GLES has native
   gl_VertexID, gl_InstanceID and gl_Fog-related user tokens. */
static bool matchesBuiltin(const char* builtin, const char* token, int length) {
    size_t n = strlen(builtin);
    if (length == (int)n && memcmp(builtin, token, n) == 0)
        return true;
    if (strcmp(builtin, "gl_MultiTexCoord") == 0)
        return length == (int)n + 1 && memcmp(builtin, token, n) == 0 && token[n] >= '0' &&
               token[n] < '0' + MAX_TEXTURES;
    return strcmp(builtin, "gl_FragData[0]") == 0 && length == 11 && strncmp(token, builtin, n) == 0;
}
static char* replaceReservedWords(ShaderObject* shader, char* line) {
    ArrayList subwords = {0};
    int i = 0;
    int j = 0;
    int nameStart = -1;
    BITMASK_UNSET(shader->code.flags, FLAG_HAS_OPERATORS);

    while (1) {
        char chr = line[i];
        if (IS_OPERATOR(chr)) BITMASK_SET(shader->code.flags, FLAG_HAS_OPERATORS);

        if (isalnum(chr) || chr == '_') {
            if (nameStart == -1) nameStart = i;
        }
        else if (nameStart != -1) {
            char* name = line + nameStart;
            int len = i - nameStart;
            char* replace = NULL;

            char token[128]={0};
            bool explicitColor = false;
            if (len < (int)sizeof(token)) {
                memcpy(token,name,len);token[len]=0;
                ShaderVariable* declared=ArrayMap_get(&shader->code.variables,token);
                explicitColor=declared && (declared->typeQualifier==TYPE_QUALIFIER_IN ||
                    declared->typeQualifier==TYPE_QUALIFIER_OUT || declared->typeQualifier==TYPE_QUALIFIER_VARYING) &&
                    (!strcmp(token,"gl_Color") || !strcmp(token,"gl_FrontColor") || !strcmp(token,"gl_BackColor") ||
                     (shader->type==GL_FRAGMENT_SHADER && !strcmp(token,"gl_FragColor")));
            }
            bool oneDCall=false;
            char samplerName[128];int used=0;
            if ((!strcmp(token,"texture") || !strcmp(token,"textureProj") || !strcmp(token,"textureLod")) &&
                sscanf(line+i," ( %127[A-Za-z0-9_] %n",samplerName,&used)==1) {
                ShaderVariable* sampler=ArrayMap_get(&shader->code.variables,samplerName);
                oneDCall=sampler && sampler->type==GL_SAMPLER_1D;
            }
            if(oneDCall) {
                replace=strjoin('_',2,"gd_1D",token);
            }
            else if(explicitColor) {
                if(!strcmp(token,"gl_FragColor")) replace=strdup("gd_Explicit_FragColor");
                else replace=strdup(!strcmp(token,"gl_BackColor") ? "gd_Explicit_BackColor" : "gd_Explicit_Color");
            }
            else if (len > 3 && name[0] == 'g' && name[1] == 'l' && name[2] == '_') {
                for (j = 0; j < ARRAY_SIZE(reservedBuiltinWords); j++) {
                    if ((reservedBuiltinWords[j].shaderType == GL_NONE || reservedBuiltinWords[j].shaderType == shader->type) && matchesBuiltin(reservedBuiltinWords[j].name,name,len)) {
                        if (len < strlen(reservedBuiltinWords[j].name)) i = nameStart + strlen(reservedBuiltinWords[j].name);
                        if (reservedBuiltinWords[j].replace) {
                            replace = strdup(reservedBuiltinWords[j].replace);
                        }
                        else name[1] = 'd';
                        if (reservedBuiltinWords[j].flags != 0) BITMASK_SET(shader->code.flags, reservedBuiltinWords[j].flags);
                        break;
                    }
                }
            }
            else if (shader->type==GL_VERTEX_SHADER && len==10 && !strncmp(name,"ftransform",10)) {
                replace=strdup("gd_ftransform");
                BITMASK_SET(shader->code.flags, FLAG_BUILTIN_MODEL_VIEW_PROJECTION_MATRIX | FLAG_BUILTIN_VERTEX | FLAG_FTRANSFORM);
            }
            else {
                char oldChar = line[i];
                line[i] = '\0';
                for (j = 0; j < ARRAY_SIZE(reservedWords); j++) {
                    if ((reservedWords[j].shaderType == GL_NONE || reservedWords[j].shaderType == shader->type) && strcmp(reservedWords[j].name, name) == 0) {
                        if (strcmp(name, "texture") == 0 && !ArrayMap_get(&shader->code.variables, name)) break;
                        replace = strdup(reservedWords[j].replace);
                        break;
                    }
                }
                line[i] = oldChar;
            }

            if (replace) {
                Subword* subword = calloc(1, sizeof(Subword));
                subword->word = replace;
                subword->start = nameStart;
                subword->end = i;
                ArrayList_add(&subwords, subword);
            }

            nameStart = -1;
        }

        if (chr == '\0') break;
        i++;
    }

    char* oldLine;
    for (i = subwords.size-1; i >= 0; i--) {
        Subword* subword = subwords.elements[i];
        line = substr_replace(subword->word, subword->start, subword->end, oldLine = line);
        free(oldLine);
        free(subword->word);
    }

    ArrayList_free(&subwords, true);
    return line;
}

static void removeVariablesOutOfScope(ShaderCode* shaderCode) {
    for (int i = shaderCode->variables.size-1; i >= 0; i--) {
        ShaderVariable* variable = shaderCode->variables.entries[i].value;
        if (variable->outOfScope) {
            ArrayMap_removeAt(&shaderCode->variables, i);
            if (!variable->isMember) {
                MEMFREE(variable->name);
                free(variable);
            }
        }
    }
}

static void checkPreprocessorExtension(ShaderCode* shaderCode, char* line) {
    for (int i = 0; i < ARRAY_SIZE(allowedExtensions); i++) {
        if (strcmp(allowedExtensions[i], sampleShadingExtension) != 0 && strstr(line, allowedExtensions[i])) {
            char string[64];
            sprintf(string, "#define GD_%s 1", allowedExtensions[i] + 3);
            ArrayList_add(&shaderCode->lines, strdup(string));
            shaderCode->flags |= FLAG_SHADER_EXTENSIONS;
        }
    }
}

static char* replaceShaderExtensions(char* line) {
    for (int i = 0; i < ARRAY_SIZE(allowedExtensions); i++) {
        if (strstr(line, allowedExtensions[i])) {
            char replace[64];
            sprintf(replace, "GD_%s", allowedExtensions[i] + 3);
            char* oldLine = line;
            line = str_replace(allowedExtensions[i], replace, oldLine = line);
            free(oldLine);
        }
    }
    return line;
}

static char* replaceDefinedMacros(ShaderCode* shaderCode, char* line) {
    if (line[0] == '#') return line;
    for (int i = 0; i < shaderCode->definedMacros.size; i++) {
        ArrayMap_Entry* definedMacro = &shaderCode->definedMacros.entries[i];
        line = strwrd_replace(definedMacro->key, definedMacro->value, line);
    }
    return line;
}

/* Desktop GLSL accepts an integer LOD where ES requires a float overload.
   Limit coercion to the LOD argument, leaving voxel indices and masks integer. */
static char* convertTextureLod(char* line) {
    size_t length = strlen(line);
    if (line[0] == '#')
        return line;
    for (int i = (int)length - 10; i >= 0; i--) {
        if (strncmp(line + i, "textureLod", 10) != 0 ||
            (i && (isalnum((unsigned char)line[i-1]) || line[i-1] == '_' || line[i-1] == '.')))
            continue;
        int arguments = i + 10;
        while (isspace((unsigned char)line[arguments])) arguments++;
        if (line[arguments] != '(') continue;
        IntArray ranges = {0};
        int count = extractShaderFunctionParams(line + arguments, NULL, &ranges);
        if (count >= 3) {
            int start = arguments + ranges.values[4];
            int end = arguments + ranges.values[5];
            char* old = line;
            line = substr_replace(")", end, end, line);
            free(old);
            old = line;
            line = substr_replace("float(", start, start, line);
            free(old);
        }
        IntArray_clear(&ranges);
    }
    return line;
}

/* Desktop GLSL permits mixed numeric expressions that ES overload resolution
   rejects. Infer operand types before inserting casts; indices, masks and shifts
   keep integer arithmetic. This pass never changes numeric literal spelling. */
/* Numeric-only declarations: leave the source/interface serializer untouched.
 * Records are owned by this model; field references borrow other record types. */
typedef struct GDNumericRecord GDNumericRecord;
typedef struct {
    char *name;
    GLenum type;
    GDNumericRecord *record;
    unsigned arrays;
} GDNumericField;
struct GDNumericRecord {
    char *name;
    int open, close, parent;
    unsigned line, last, depth;
    ArrayList fields;
};
typedef struct {
    char *name;
    GDNumericRecord *record;
    unsigned first, last, depth, arrays;
} GDNumericBinding;
typedef struct {
    ArrayList records, bindings;
} GDNumericModel;
typedef struct {
    char text[128];
    int parent, close, paren;
    unsigned line;
} GDNumericToken;
static void numeric_free_model(GDNumericModel *m) {
    if (!m)
        return;
    for (int i = 0; i < m->records.size; i++) {
        GDNumericRecord *r = m->records.elements[i];
        for (int j = 0; j < r->fields.size; j++) {
            GDNumericField *f = r->fields.elements[j];
            free(f->name);
            free(f);
        }
        ArrayList_free(&r->fields, false);
        free(r->name);
        free(r);
    }
    for (int i = 0; i < m->bindings.size; i++) {
        GDNumericBinding *b = m->bindings.elements[i];
        free(b->name);
        free(b);
    }
    ArrayList_free(&m->records, false);
    ArrayList_free(&m->bindings, false);
    free(m);
}
static unsigned numeric_scope_depth(GDNumericToken *t, int parent) {
    unsigned n = 0;
    for (; parent >= 0; parent = t[parent].parent)
        n++;
    return n;
}
static GDNumericRecord *numeric_record(GDNumericModel *m, const char *name, unsigned line,
                                       unsigned depth) {
    GDNumericRecord *best = NULL;
    if (m)
        for (int i = 0; i < m->records.size; i++) {
            GDNumericRecord *r = m->records.elements[i];
            if (r->name && !strcmp(name, r->name) && r->line <= line && line <= r->last &&
                r->depth <= depth &&
                (!best || r->depth > best->depth ||
                 (r->depth == best->depth && r->line >= best->line)))
                best = r;
        }
    return best;
}
static GDNumericBinding *numeric_binding(ShaderCode *code, const char *name) {
    GDNumericModel *m = code->numericModel;
    GDNumericBinding *best = NULL;
    if (m)
        for (int i = 0; i < m->bindings.size; i++) {
            GDNumericBinding *b = m->bindings.elements[i];
            if (b->name && !strcmp(b->name, name) && b->first <= code->numericLine &&
                code->numericLine <= b->last &&
                (!best || b->depth > best->depth ||
                 (b->depth == best->depth && b->first >= best->first)))
                best = b;
        }
    return best;
}
static bool numeric_identifier(const char *s) { return isalpha((unsigned char)*s) || *s == '_'; }
static unsigned numeric_array_dims(GDNumericToken *t, int n, int at) {
    unsigned dims = 0;
    while (at < n && !strcmp(t[at].text, "[")) {
        int nested = 1;
        at++;
        dims++;
        while (at < n && nested) {
            if (!strcmp(t[at].text, "["))
                nested++;
            if (!strcmp(t[at].text, "]"))
                nested--;
            at++;
        }
    }
    return dims;
}
typedef struct {
    int begin, end;
    GLenum type;
    bool array;
    ShaderVariable* declaration;
    GDNumericRecord* structure;
} NumericValue;
typedef struct {
    int begin, end;
    GLenum type;
} NumericCast;
typedef struct {
    ShaderCode *code;
    char *line;
    int cursor, start, end;
    char token[128];
    NumericCast *casts;
    unsigned count, capacity;
    const char* repairOp;
    unsigned repairMatches;
    NumericValue repairRhs;
} NumericParser;

static void numeric_next(NumericParser *p) {
    char *text = p->line;
    int i = p->cursor;
    for (;;) {
        while (isspace((unsigned char)text[i]))
            i++;
        if (text[i] == '/' && text[i + 1] == '/') {
            while (text[i] && text[i] != '\n') i++;
            continue;
        }
        if (text[i] != '/' || text[i + 1] != '*')
            break;
        i += 2;
        while (text[i] && !(text[i] == '*' && text[i + 1] == '/'))
            i++;
        if (text[i])
            i += 2;
    }
    p->start = i;
    if (isalpha((unsigned char)text[i]) || text[i] == '_') {
        do {
            i++;
        } while (isalnum((unsigned char)text[i]) || text[i] == '_');
    } else if (isdigit((unsigned char)text[i]) || (text[i] == '.' && isdigit((unsigned char)text[i + 1]))) {
        char *end;
        strtod(text + i, &end);
        i = end - text;
        if (text[i] == 'u' || text[i] == 'U' || text[i] == 'f' || text[i] == 'F')
            i++;
    } else if (text[i]) {
        char a = text[i++], b = text[i];
        if ((b == '=' && strchr("=!<>+-*/%&|^", a)) || (a == b && strchr("<>+&|-", a)))
            i++;
    }
    p->end = p->cursor = i;
    size_t n = MIN((size_t)(i - p->start), sizeof(p->token) - 1);
    memcpy(p->token, text + p->start, n);
    p->token[n] = 0;
}
static void numeric_add_binding(GDNumericModel *m, GDNumericToken *t, int n, int at, int scope,
                                GDNumericRecord *record) {
    if (at >= n || !numeric_identifier(t[at].text))
        return;
    GDNumericBinding *b = calloc(1, sizeof(*b));
    if (!b)
        return;
    b->name = strdup(t[at].text);
    b->record = record;
    b->first = t[at].line;
    b->last = scope < 0 ? UINT32_MAX : t[t[scope].close].line;
    b->depth = numeric_scope_depth(t, scope);
    b->arrays = numeric_array_dims(t, n, at + 1);
    ArrayList_add(&m->bindings, b);
}
static GDNumericModel *numeric_build_model(const char *source) {
    if (!strstr(source, "struct") || strlen(source) > 1024 * 1024)
        return NULL;
    GDNumericModel *m = calloc(1, sizeof(*m));
    if (!m)
        return NULL;
    GDNumericToken *t = NULL;
    int n = 0, capacity = 0, parent = -1, paren = 0;
    unsigned line = 1;
    int scanned = 0;
    NumericParser p = {.line = (char *)source};
    for (numeric_next(&p); p.token[0]; numeric_next(&p)) {
        if (!strcmp(p.token, "#")) {
            int at = p.cursor;
            while (source[at]) {
                if(source[at]=='/'&&source[at+1]=='*')goto fail;
                if (source[at] == '\n' && !(at > 0 && source[at - 1] == '\\') &&
                    !(at > 1 && source[at - 1] == '\r' && source[at - 2] == '\\')) {
                    at++;
                    break;
                }
                at++;
            }
            p.cursor = at;
            continue;
        }
        if (!strcmp(p.token, "\"") || !strcmp(p.token, "'") || p.end - p.start >= 128 || n >= 50000)
            goto fail;
        while (scanned < p.start) {
            if (source[scanned++] == '\n')
                line++;
        }
        if (n == capacity) {
            int next = capacity ? capacity * 2 : 256;
            void *grown = realloc(t, next * sizeof(*t));
            if (!grown)
                goto fail;
            t = grown;
            capacity = next;
        }
        t[n] = (GDNumericToken){.parent = parent, .close = -1, .paren = paren, .line = line};
        memcpy(t[n].text, p.token, sizeof(p.token));
        if (!strcmp(p.token, "{")) {
            if (numeric_scope_depth(t, parent) >= 128)
                goto fail;
            parent = n;
        } else if (!strcmp(p.token, "}")) {
            if (parent < 0)
                goto fail;
            t[parent].close = n;
            parent = t[parent].parent;
        } else if (!strcmp(p.token, "("))
            paren++;
        else if (!strcmp(p.token, ")")) {
            if (paren <= 0)
                goto fail;
            paren--;
        }
        n++;
    }
    if (parent >= 0 || paren)
        goto fail;
    for (int i = 0; i + 2 < n; i++)
        if (!strcmp(t[i].text, "struct") && numeric_identifier(t[i + 1].text) &&
            !strcmp(t[i + 2].text, "{") && t[i + 2].close > i + 2) {
            if(t[i].paren>0)goto fail;
            if(t[i].parent>=0){
                int previous=i-1;
                while(previous>=0&&getTypeQualifierAsEnum(t[previous].text)!=TYPE_QUALIFIER_NONE)previous--;
                if(previous>=0&&strcmp(t[previous].text,";")&&strcmp(t[previous].text,"{")&&strcmp(t[previous].text,"}"))goto fail;
            }
            GDNumericRecord *r = calloc(1, sizeof(*r));
            if (!r)
                goto fail;
            r->name = strdup(t[i + 1].text);
            r->open = i + 2;
            r->close = t[i + 2].close;
            r->parent = t[i].parent;
            r->line = t[i].line;
            r->last = r->parent < 0 ? UINT32_MAX : t[t[r->parent].close].line;
            r->depth = numeric_scope_depth(t, r->parent);
            ArrayList_add(&m->records, r);
        }
    for (int k = 0; k < m->records.size; k++) {
        GDNumericRecord *r = m->records.elements[k];
        for (int i = r->open + 1; i + 1 < r->close; i++) {
            if (t[i].parent != r->open)
                continue;
            GLenum type = getGLTypeAsEnum(t[i].text);
            GDNumericRecord *nested =
                numeric_record(m, t[i].text, t[i].line, numeric_scope_depth(t, t[i].parent));
            if (!type && !nested)
                continue;
            int at = i + 1;
            if (!numeric_identifier(t[at].text))
                continue;
            for (;;) {
                GDNumericField *f = calloc(1, sizeof(*f));
                if (!f)
                    goto fail;
                f->name = strdup(t[at].text);
                f->type = nested ? GL_NUMERIC_STRUCT : type;
                f->record = nested;
                f->arrays = numeric_array_dims(t, n, at + 1);
                ArrayList_add(&r->fields, f);
                int j = at + 1;
                while (j < r->close && strcmp(t[j].text, ";") && strcmp(t[j].text, ","))
                    j++;
                if (j + 1 >= r->close || strcmp(t[j].text, ",") ||
                    !numeric_identifier(t[j + 1].text))
                    break;
                at = j + 1;
            }
        }
    }
    for (int i = 0; i + 1 < n; i++) {
        bool member = false;
        for (int k = 0; k < m->records.size; k++) {
            GDNumericRecord *r = m->records.elements[k];
            if (i >= r->open && i <= r->close) {
                member = true;
                break;
            }
        }
        if (member)
            continue;
        GDNumericRecord *record =
            numeric_record(m, t[i].text, t[i].line, numeric_scope_depth(t, t[i].parent));
        if (!record || !numeric_identifier(t[i + 1].text) ||
            (i + 2 < n && !strcmp(t[i + 2].text, "(")))
            continue;
        int scope = t[i].parent;
        bool parameter = scope < 0 && t[i].paren > 0;
        if(scope>=0 && !parameter){
            int previous=i-1;
            while(previous>=0 && getTypeQualifierAsEnum(t[previous].text)!=TYPE_QUALIFIER_NONE)previous--;
            if(previous>=0 && strcmp(t[previous].text,";") && strcmp(t[previous].text,"{") && strcmp(t[previous].text,"}"))goto fail;
        }
        /* A declaration in a for initializer has a non-brace lifetime. Keep
           that unsupported grammar out of this conservative record model. */
        if (scope >= 0 && t[i].paren > 0)
            goto fail;
        if (parameter) {
            scope = -1;
            for (int j = i + 2; j < n; j++)
                if (!t[j].paren && t[j].parent < 0) {
                    if (!strcmp(t[j].text, ";"))
                        break;
                    if (!strcmp(t[j].text, "{")) {
                        scope = j;
                        break;
                    }
                }
            if (scope < 0)
                continue;
        }
        numeric_add_binding(m, t, n, i + 1, scope, record);
        if (!parameter)
            for (int j = i + 2; j + 1 < n; j++) {
                if (t[j].parent != t[i].parent || t[j].paren != t[i].paren)
                    continue;
                if (!strcmp(t[j].text, ";") || !strcmp(t[j].text, ")"))
                    break;
                if (!strcmp(t[j].text, ",") && numeric_identifier(t[j + 1].text))
                    numeric_add_binding(m, t, n, j + 1, scope, record);
            }
    }
    for (int k = 0; k < m->records.size; k++) {
        GDNumericRecord *r = m->records.elements[k];
        if (r->close + 1 < n && numeric_identifier(t[r->close + 1].text))
            numeric_add_binding(m, t, n, r->close + 1, r->parent, r);
    }
    free(t);
    return m;
fail:
    free(t);
    numeric_free_model(m);
    return NULL;
}
static bool numeric_float(GLenum type) { return type != GL_NONE && IS_GL_FLOAT_TYPE(type); }
static bool numeric_int(GLenum type) {
    return type != GL_NONE &&
           (IS_GL_INT_TYPE(type) || type == GL_UNSIGNED_INT || type == GL_UNSIGNED_INT_VEC2 ||
            type == GL_UNSIGNED_INT_VEC3 || type == GL_UNSIGNED_INT_VEC4);
}
static bool numeric_unsigned(GLenum type) {
    return type == GL_UNSIGNED_INT || type == GL_UNSIGNED_INT_VEC2 || type == GL_UNSIGNED_INT_VEC3 ||
           type == GL_UNSIGNED_INT_VEC4;
}
static GLenum numeric_promote(NumericValue a, NumericValue b) {
    if ((!numeric_float(a.type) && !numeric_int(a.type)) ||
        (!numeric_float(b.type) && !numeric_int(b.type)))
        return GL_NONE;
    unsigned width = MAX(getGLTypeComponentCount(a.type), getGLTypeComponentCount(b.type));
    if (numeric_float(a.type) || numeric_float(b.type))
        return width > 1 ? GL_FLOAT_VEC2 + width - 2 : GL_FLOAT;
    if (numeric_unsigned(a.type) || numeric_unsigned(b.type))
        return width > 1 ? GL_UNSIGNED_INT_VEC2 + width - 2 : GL_UNSIGNED_INT;
    return a.type;
}
static void numeric_cast(NumericParser *p, NumericValue value, GLenum target) {
    bool convert = (numeric_float(target) && numeric_int(value.type)) ||
                   (numeric_unsigned(target) && numeric_int(value.type) && !numeric_unsigned(value.type));
    if (!convert || value.end <= value.begin || p->count == p->capacity)
        return;
    unsigned width = getGLTypeComponentCount(value.type);
    GLenum type = numeric_float(target) ? (width > 1 ? GL_FLOAT_VEC2 + width - 2 : GL_FLOAT)
                                        : (width > 1 ? GL_UNSIGNED_INT_VEC2 + width - 2 : GL_UNSIGNED_INT);
    p->casts[p->count++] = (NumericCast){value.begin, value.end, type};
}
/* Float-only GLSL builtins keep their argument shape. In particular, the
 * type of sin(float) must propagate through max() into an enclosing min().
 * Unlike abs/sign/min/max, these functions have no integer overload. */
static GLenum numeric_float_shape(GLenum type) {
    if (!numeric_float(type) && !numeric_int(type)) return GL_NONE;
    unsigned width = getGLTypeComponentCount(type);
    return width > 1 ? GL_FLOAT_VEC2 + width - 2 : GL_FLOAT;
}
static bool numeric_float_builtin(const char *name, unsigned count) {
    static const char *unary[] = {
        "radians", "degrees", "sin", "cos", "tan", "asin", "acos", "atan",
        "sinh", "cosh", "tanh", "asinh", "acosh", "atanh", "exp", "exp2",
        "log", "log2", "sqrt", "inversesqrt", "floor", "ceil", "trunc",
        "round", "roundEven", "fract", "normalize", "dFdx", "dFdy", "fwidth"
    };
    if (count == 1) {
        for (unsigned i = 0; i < ARRAY_SIZE(unary); ++i)
            if (!strcmp(name, unary[i])) return true;
    }
    return count == 2 && (!strcmp(name, "pow") || !strcmp(name, "atan") ||
                          !strcmp(name, "mod"));
}
static int numeric_precedence(const char *token) {
    if (!strcmp(token, "=") || !strcmp(token, "+=") || !strcmp(token, "-=") || !strcmp(token, "*=") ||
        !strcmp(token, "/="))
        return 1;
    if (!strcmp(token, "?"))
        return 2;
    if (!strcmp(token, "||"))
        return 3;
    if (!strcmp(token, "&&"))
        return 4;
    if (!strcmp(token, "|"))
        return 5;
    if (!strcmp(token, "^"))
        return 6;
    if (!strcmp(token, "&"))
        return 7;
    if (!strcmp(token, "==") || !strcmp(token, "!="))
        return 8;
    if (!strcmp(token, "<") || !strcmp(token, ">") || !strcmp(token, "<=") || !strcmp(token, ">="))
        return 9;
    if (!strcmp(token, "<<") || !strcmp(token, ">>"))
        return 10;
    if (!strcmp(token, "+") || !strcmp(token, "-"))
        return 11;
    if (!strcmp(token, "*") || !strcmp(token, "/") || !strcmp(token, "%"))
        return 12;
    return 0;
}
/* GLSL overload preference is per argument, not a sum: a candidate must
 * never lose on another argument to dominate. Keep unresolved ties unchanged. */
static bool numeric_function_ranks(ShaderFunction* function,NumericValue* args,unsigned count,unsigned rank[16]) {
    if(count!=(unsigned)function->paramTypes.size)return false;
    for(unsigned j=0;j<count;j++) {
        GLenum from=args[j].type,to=function->paramTypes.values[j];rank[j]=0;
        if(from==to&&from!=GL_NONE)continue;
        if(getGLTypeComponentCount(from)!=getGLTypeComponentCount(to)||!numeric_int(from))return false;
        if(numeric_float(to))rank[j]=2;
        else if(numeric_unsigned(to)&&!numeric_unsigned(from))rank[j]=1;
        else return false;
    }
    return true;
}
/* Anonymous interface blocks put their members in global GLSL scope.
 * Borrow the existing member declaration; do not alias ownership in the map. */
static ShaderVariable* numeric_variable(ShaderCode* code,const char* name) {
    ShaderVariable* value=ArrayMap_get(&code->variables,name);
    if(value)return value;
    for(int i=0;i<code->variables.size;i++) {
        ShaderVariable* block=code->variables.entries[i].value;
        if(!block->anonymousBlock)continue;
        for(ShaderVariable* member=block->members;member;member=member->members)
            if(member->name&&!strcmp(member->name,name))return member;
    }
    return NULL;
}
static NumericValue numeric_expression(NumericParser *, int, unsigned);
static NumericValue numeric_operand(NumericParser *p, unsigned depth) {
    NumericValue value = {p->start, p->end, GL_NONE};
    if (depth > 64 || !p->token[0])
        return value;
    char name[128];
    memcpy(name, p->token, sizeof(name));
    if (!strcmp(name, "+") || !strcmp(name, "-") || !strcmp(name, "!") || !strcmp(name, "~") ||
        !strcmp(name, "++") || !strcmp(name, "--")) {
        int begin = value.begin;
        numeric_next(p);
        value = numeric_operand(p, depth + 1);
        value.begin = begin;
        return value;
    }
    if (!strcmp(name, "(")) {
        int begin = value.begin;
        numeric_next(p);
        value = numeric_expression(p, 1, depth + 1);
        while (!strcmp(p->token, ",")) {
            numeric_next(p);
            value = numeric_expression(p, 1, depth + 1);
        }
        value.begin = begin;
        if (!strcmp(p->token, ")")) {
            value.end = p->end;
            numeric_next(p);
        }
    } else {
        GLenum constructor = getGLTypeAsEnum(name);
        ShaderVariable *variable = numeric_variable(p->code,name);
        GDNumericBinding* binding=numeric_binding(p->code,name);
        if(binding && (!variable || variable->type==GL_INTERFACE_BLOCK || (unsigned)variable->scopeId<binding->depth)){
            value.type=binding->arrays>1?GL_NONE:GL_NUMERIC_STRUCT;
            value.structure=binding->record;value.array=binding->arrays==1;
        }
        else if (variable) {
            value.type = variable->type;
            value.array = variable->arraySize > 0;
            value.declaration = variable;
        }
        else if (isdigit((unsigned char)name[0]) || name[0] == '.') {
            size_t n = strlen(name);
            value.type =
                name[n - 1] == 'u' || name[n - 1] == 'U' ? GL_UNSIGNED_INT
                : (!(n > 1 && name[0] == '0' && (name[1] == 'x' || name[1] == 'X')) && strpbrk(name, ".eEfF"))
                    ? GL_FLOAT
                    : GL_INT;
        }
        numeric_next(p);
        if (!strcmp(p->token, "(")) {
            NumericValue arguments[16];
            unsigned count = 0;
            numeric_next(p);
            while (p->token[0] && strcmp(p->token, ")")) {
                int before = p->cursor;
                NumericValue arg = numeric_expression(p, 1, depth + 1);
                if (count < ARRAY_SIZE(arguments))
                    arguments[count++] = arg;
                if (!strcmp(p->token, ","))
                    numeric_next(p);
                else if (p->cursor == before)
                    numeric_next(p);
                else if (strcmp(p->token, ")"))
                    break;
            }
            if (constructor)
                value.type = constructor;
            else if (numeric_float_builtin(name, count)) {
                value.type = numeric_float_shape(arguments[0].type);
                for (unsigned i = 0; i < count; ++i) {
                    GLenum shape = numeric_float_shape(arguments[i].type);
                    numeric_cast(p, arguments[i], shape);
                }
            }
            else if (!strcmp(name, "dot") || !strcmp(name, "length") || !strcmp(name, "distance")) {
                value.type = GL_FLOAT;
                for(unsigned i=0;i<count;i++)
                    if(numeric_int(arguments[i].type))
                        numeric_cast(p,arguments[i],numeric_float_shape(arguments[i].type));
            }
            else if (!strcmp(name,"atomicCompSwap") && count==3 &&
                     (arguments[0].type==GL_INT || arguments[0].type==GL_UNSIGNED_INT)) {
                /* The atomic memory argument must remain an lvalue. Desktop
                   overload resolution converts only compare/data to its type. */
                value.type=arguments[0].type;
                for(unsigned i=1;i<3;i++)
                    if(numeric_int(arguments[i].type) && getGLTypeComponentCount(arguments[i].type)==1)
                        numeric_cast(p,arguments[i],value.type);
            }
            else if (count && !strcmp(name,"textureSize")) {
                switch(arguments[0].type) {
                case GL_SAMPLER_2D:case GL_SAMPLER_2D_SHADOW:case GL_SAMPLER_CUBE:case GL_SAMPLER_CUBE_SHADOW:
                case GL_INT_SAMPLER_2D:case GL_INT_SAMPLER_CUBE:
                case GL_UNSIGNED_INT_SAMPLER_2D:case GL_UNSIGNED_INT_SAMPLER_CUBE:
                    value.type=GL_INT_VEC2;break;
                case GL_SAMPLER_3D:case GL_SAMPLER_2D_ARRAY:case GL_SAMPLER_2D_ARRAY_SHADOW:
                case GL_INT_SAMPLER_3D:case GL_INT_SAMPLER_2D_ARRAY:
                case GL_UNSIGNED_INT_SAMPLER_3D:case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
                    value.type=GL_INT_VEC3;break;
                default:value.type=GL_NONE;break;
                }
            }
            else if (count && (!strcmp(name,"texture") || !strcmp(name,"textureLod") ||
                     !strcmp(name,"textureProj") || !strcmp(name,"textureGrad") ||
                     !strcmp(name,"texelFetch"))) {
                switch (arguments[0].type) {
                    case GL_SAMPLER_2D: case GL_SAMPLER_3D: case GL_SAMPLER_CUBE:
                    case GL_SAMPLER_2D_ARRAY: value.type=GL_FLOAT_VEC4; break;
                    case GL_INT_SAMPLER_2D: case GL_INT_SAMPLER_3D: case GL_INT_SAMPLER_CUBE:
                    case GL_INT_SAMPLER_2D_ARRAY: value.type=GL_INT_VEC4; break;
                    case GL_UNSIGNED_INT_SAMPLER_2D: case GL_UNSIGNED_INT_SAMPLER_3D:
                    case GL_UNSIGNED_INT_SAMPLER_CUBE: case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
                        value.type=GL_UNSIGNED_INT_VEC4; break;
                    default: value.type=GL_NONE; break;
                }
            }
            else if (!strcmp(name, "min") || !strcmp(name, "max") || !strcmp(name, "clamp") ||
                     !strcmp(name, "mix") || !strcmp(name, "smoothstep") || !strcmp(name, "step") ||
                     !strcmp(name, "pow") || !strcmp(name, "mod")) {
                value.type = count ? arguments[0].type : GL_NONE;
                for (unsigned i = 1; i < count; i++)
                    value.type = numeric_promote(value, arguments[i]);
                for (unsigned i = 0; i < count; i++)
                    numeric_cast(p, arguments[i], value.type);
            } else if (!strcmp(name, "abs") || !strcmp(name, "floor") || !strcmp(name, "ceil") ||
                       !strcmp(name, "fract") || !strcmp(name, "normalize") || !strcmp(name, "sign"))
                value.type = count ? arguments[0].type : GL_NONE;
            else {
                value.type = GL_NONE;
                ShaderFunction *match = NULL;
                bool ambiguous = false;
                for (int i=0;i<p->code->functions.size;i++) {
                    ShaderFunction* candidate=p->code->functions.elements[i];
                    unsigned rank[16];
                    if(strcmp(name,candidate->name) || !numeric_function_ranks(candidate,arguments,count,rank))continue;
                    bool dominated=false;
                    for(int k=0;k<p->code->functions.size;k++){
                        ShaderFunction* other=p->code->functions.elements[k];unsigned otherRank[16];
                        if(k==i || strcmp(name,other->name) || !numeric_function_ranks(other,arguments,count,otherRank))continue;
                        bool better=false,worse=false;
                        for(unsigned j=0;j<count;j++){better|=otherRank[j]<rank[j];worse|=otherRank[j]>rank[j];}
                        if(better&&!worse){dominated=true;break;}
                    }
                    if(dominated)continue;
                    if(!match)match=candidate;
                    else {
                        bool same=match->returnType==candidate->returnType;
                        for(unsigned j=0;j<count;j++)same&=match->paramTypes.values[j]==candidate->paramTypes.values[j];
                        if(!same)ambiguous=true; /* Equal prototypes are one signature. */
                    }
                }
                if(ambiguous)match=NULL;
                if (match) {
                    value.type = match->returnType;
                    for (unsigned j = 0; j < count; j++)
                        numeric_cast(p, arguments[j], match->paramTypes.values[j]);
                }
            }
            if (!strcmp(p->token, ")")) {
                value.end = p->end;
                numeric_next(p);
            }
        }
    }
    while (!strcmp(p->token, "[") || !strcmp(p->token, ".")) {
        bool index = !strcmp(p->token, "[");
        numeric_next(p);
        if (index) {
            if (value.array) value.array = false;
            else if (numeric_float(value.type)) value.type = GL_FLOAT;
            else if (numeric_unsigned(value.type)) value.type = GL_UNSIGNED_INT;
            else if (numeric_int(value.type)) value.type = GL_INT;
            numeric_expression(p, 1, depth + 1);
            if (!strcmp(p->token, "]")) {
                value.end = p->end;
                numeric_next(p);
            }
        } else {
            ShaderVariable* member = NULL;
            if (value.type == GL_INTERFACE_BLOCK && value.declaration) {
                for (ShaderVariable* candidate=value.declaration->members; candidate;
                     candidate=candidate->members) {
                    if (candidate->name && !strcmp(candidate->name,p->token)) {
                        member=candidate;break;
                    }
                }
            }
            GDNumericField* field=NULL;
            if(value.type==GL_NUMERIC_STRUCT && value.structure){
                for(int i=0;i<value.structure->fields.size;i++){
                    GDNumericField* f=value.structure->fields.elements[i];
                    if(f->name&&!strcmp(f->name,p->token)){field=f;break;}
                }
            }
            unsigned width = strlen(p->token);
            if(field){
                value.type=field->arrays>1?GL_NONE:field->type;
                value.structure=field->record;value.array=field->arrays==1;value.declaration=NULL;
            }
            else if(value.type==GL_NUMERIC_STRUCT){
                value.type=GL_NONE;value.structure=NULL;value.declaration=NULL;value.array=false;
            }
            else if(member) {
                value.type=member->type;
                value.array=member->arraySize>0;
                value.declaration=member;
            }
            else if (width >= 1 && width <= 4) {
                if (numeric_float(value.type))
                    value.type = width == 1 ? GL_FLOAT : GL_FLOAT_VEC2 + width - 2;
                else if (numeric_unsigned(value.type))
                    value.type = width == 1 ? GL_UNSIGNED_INT : GL_UNSIGNED_INT_VEC2 + width - 2;
                else if (numeric_int(value.type))
                    value.type = width == 1 ? GL_INT : GL_INT_VEC2 + width - 2;
            }
            value.end = p->end;
            numeric_next(p);
        }
    }
    if (!strcmp(p->token, "++") || !strcmp(p->token, "--")) {
        value.end = p->end;
        numeric_next(p);
    }
    return value;
}
static NumericValue numeric_expression(NumericParser *p, int minimum, unsigned depth) {
    NumericValue lhs = numeric_operand(p, depth + 1);
    int precedence;
    while (depth < 64 && (precedence = numeric_precedence(p->token)) >= minimum && precedence) {
        bool conditional = precedence == 2;
        bool reported=p->repairOp&&!strcmp(p->repairOp,p->token);
        numeric_next(p);
        NumericValue rhs = numeric_expression(p, precedence == 1 ? 1 : precedence + 1, depth + 1);
        if(reported && (lhs.type==GL_FLOAT || lhs.type==GL_NONE) &&
           (rhs.type==GL_INT || rhs.type==GL_NONE) && !rhs.array){
            p->repairMatches++;p->repairRhs=rhs;
        }
        if (conditional) {
            if (strcmp(p->token, ":"))
                break;
            numeric_next(p);
            NumericValue other = numeric_expression(p, 2, depth + 1);
            GLenum result = numeric_promote(rhs, other);
            numeric_cast(p, rhs, result);
            numeric_cast(p, other, result);
            lhs.type = result;
            lhs.end = other.end;
            continue;
        }
        if (precedence == 1)
            numeric_cast(p, rhs, lhs.type);
        else if ((precedence>=5 && precedence<=7) && numeric_int(lhs.type) && numeric_int(rhs.type)) {
            GLenum result=numeric_promote(lhs,rhs);
            numeric_cast(p,lhs,result);numeric_cast(p,rhs,result);lhs.type=result;
        }
        else if (precedence == 8 || precedence == 9 || precedence == 11 || precedence == 12) {
            GLenum result = numeric_promote(lhs, rhs);
            numeric_cast(p, lhs, result);
            numeric_cast(p, rhs, result);
            lhs.type = precedence == 8 || precedence == 9 ? GL_BOOL : result;
        } else if (precedence == 3 || precedence == 4)
            lhs.type = GL_BOOL;
        lhs.end = rhs.end;
    }
    return lhs;
}
static GLenum textureCoordinateType(ShaderCode* code, char* expression) {
    /* Zero cast capacity makes this a read-only type query. Unknown or partial
     * expressions stay unchanged for the native compiler to validate. */
    NumericParser parser = {.code = code, .line = expression};
    numeric_next(&parser);
    NumericValue value = numeric_expression(&parser, 1, 0);
    return parser.token[0] ? GL_NONE : value.type;
}
static char *convertNumericExpressions(ShaderCode *code, char *line) {
    if (line[0] == '#' || !line[0])
        return line;
    size_t size = strlen(line);
    NumericParser parser = {.code = code, .line = line, .capacity = size + 1};
    parser.casts = calloc(parser.capacity, sizeof(*parser.casts));
    if (!parser.casts)
        return line;
    numeric_next(&parser);
    while (parser.token[0]) {
        int before = parser.cursor;
        bool returns = !strcmp(parser.token, "return");
        if (returns)
            numeric_next(&parser);
        NumericValue value = numeric_expression(&parser, 1, 0);
        if (returns && code->lastFunction)
            numeric_cast(&parser, value, code->lastFunction->returnType);
        if (parser.cursor == before)
            numeric_next(&parser);
    }
    if (parser.count) {
        ArrayBuffer result = {0};
        for (size_t i = 0; i <= size; i++) {
            for (unsigned j = parser.count; j > 0; j--)
                if (parser.casts[j - 1].end == (int)i)
                    ArrayBuffer_put(&result, ')');
            for (unsigned j = parser.count; j > 0; j--)
                if (parser.casts[j - 1].begin == (int)i) {
                    NumericCast *cast = &parser.casts[j - 1];
                    unsigned width = getGLTypeComponentCount(cast->type);
                    char prefix[16];
                    if (width > 1)
                        snprintf(prefix, sizeof(prefix), "%s%u(", numeric_float(cast->type) ? "vec" : "uvec",
                                 width);
                    else
                        snprintf(prefix, sizeof(prefix), "%s(", numeric_float(cast->type) ? "float" : "uint");
                    ArrayBuffer_putBytes(&result, prefix, strlen(prefix));
                }
            ArrayBuffer_put(&result, line[i]);
        }
        free(line);
        line = result.buffer;
    }
    free(parser.casts);
    return line;
}

static int desktop_profile_value(ShaderCode* code, const char* name, size_t n) {
    bool core=code->version>=150 && !(code->flags&FLAG_DESKTOP_COMPATIBILITY);
    bool compat=code->version>=150 && (code->flags&FLAG_DESKTOP_COMPATIBILITY);
    if(n==15 && !strncmp(name,"GL_core_profile",n))return core;
    if(n==24 && !strncmp(name,"GL_compatibility_profile",n))return compat;
    return -1;
}
static char* desktop_profile_condition(ShaderCode* code,char* line) {
    if(line[0]!='#' || (!strstr(line,"GL_core_profile") && !strstr(line,"GL_compatibility_profile")))return line;
    char* directive=ltrim(line+1);char* end=directive;
    while(isalpha((unsigned char)*end))end++;
    size_t n=end-directive;
    bool ifdef=n==5&&!strncmp(directive,"ifdef",n);
    bool ifndef=n==6&&!strncmp(directive,"ifndef",n);
    if(ifdef||ifndef){
        char* token=ltrim(end);char* tail=token;while(isalnum((unsigned char)*tail)||*tail=='_')tail++;
        int value=desktop_profile_value(code,token,tail-token);
        if(value<0)return line;
        char* result=NULL;if(asprintf(&result,"#if %d%s",ifndef?!value:value,tail)<0)return line;
        free(line);return result;
    }
    if(!((n==2&&!strncmp(directive,"if",n))||(n==4&&!strncmp(directive,"elif",n))))return line;
    ArrayBuffer result={0};ArrayBuffer_putBytes(&result,line,end-line);
    for(char* at=end;*at;){
        if(isalpha((unsigned char)*at)||*at=='_'){
            char* next=at;while(isalnum((unsigned char)*next)||*next=='_')next++;
            if(next-at==7&&!strncmp(at,"defined",7)){
                char* token=ltrim(next);bool paren=*token=='(';if(paren)token=ltrim(token+1);
                char* tail=token;while(isalnum((unsigned char)*tail)||*tail=='_')tail++;
                int value=desktop_profile_value(code,token,tail-token);
                char* close=ltrim(tail);
                if(value>=0&&(!paren||*close==')')){ArrayBuffer_put(&result,value?'1':'0');at=paren?close+1:tail;continue;}
            }
            int value=desktop_profile_value(code,at,next-at);
            if(value>=0)ArrayBuffer_put(&result,value?'1':'0');
            else ArrayBuffer_putBytes(&result,at,next-at);
            at=next;
        }else ArrayBuffer_put(&result,*at++);
    }
    ArrayBuffer_put(&result,0);free(line);return result.buffer;
}

static void iterateShaderSource(ShaderObject* shader, char* code, int size) {
    shader->code.numericModel=numeric_build_model(code);
    shader->code.numericLine=0;
    int preprocessorIfCount = 0;
    FOREACH_LINE(code, size,
        shader->code.numericLine++;
        char* newLine = strdup(ltrim(line));

        bool skipLine = false;
        if (startsWithPreprocessor("version ", newLine)) {
            char version[4];
            shader->code.version = strnums(newLine, version) > 0 ? strtol(version, NULL, 10) : 0;
            if(strstr(newLine,"compatibility"))shader->code.flags|=FLAG_DESKTOP_COMPATIBILITY;
            skipLine = true;
        }
        else if (startsWithPreprocessor("extension ", newLine)) {
            checkPreprocessorExtension(&shader->code, newLine);
            skipLine = true;
        }
        else if (startsWithPreprocessor("if ", newLine) ||
                 startsWithPreprocessor("ifdef ", newLine) ||
                 startsWithPreprocessor("ifndef ", newLine)) {
            preprocessorIfCount++;
        }
        else if (startsWithPreprocessor("endif ", newLine)) {
            preprocessorIfCount--;
        }
        else if (startsWithPreprocessor("undef ", newLine)) {
            removeDefinedMacro(&shader->code, newLine);
        }
        else skipLine = startsWithPreprocessor("pragma ", newLine) ||
                        startsWithPreprocessor("line ", newLine) ||
                        cstartswith("//", newLine);

        if (preprocessorIfCount == 0) extractDefinedMacro(&shader->code, newLine);

        if (!skipLine) {
            newLine = desktop_profile_condition(&shader->code,newLine);
            newLine = replaceDefinedMacros(&shader->code, newLine);
            extractShaderDataTypes(&shader->code, newLine);
            newLine = replaceReservedWords(shader, newLine);
            newLine = convertTextureLod(newLine);

            if(shader->code.version<130){
                newLine=implicitConvertFunctionParams(&shader->code,newLine);

            }
            newLine=convertNumericExpressions(&shader->code,newLine);
            if ((shader->code.flags & FLAG_SHADER_EXTENSIONS) || strstr(newLine, sampleShadingExtension))
                newLine = replaceShaderExtensions(newLine);

            removeVariablesOutOfScope(&shader->code);
            ArrayList_add(&shader->code.lines, newLine);
        }
        else free(newLine);
    );
    numeric_free_model(shader->code.numericModel);shader->code.numericModel=NULL;
}

static void insertCodeLine(ShaderObject* shader, int index, char* line) {
    ArrayList_addAt(&shader->code.lines, index, line);

    for (int i = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* function = shader->code.functions.elements[i];
        if (function->lineEnd >= index) {
            function->lineStart++;
            function->lineEnd++;
        }
    }

    for (int i = 0; i < shader->code.variables.size; i++) {
        ShaderVariable* variable = shader->code.variables.entries[i].value;
        if (variable->lineStart >= index) variable->lineStart++;
    }
}

static void removeCodeLine(ShaderObject* shader, int index) {
    void* line = ArrayList_removeAt(&shader->code.lines, index);
    MEMFREE(line);

    for (int i = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* function = shader->code.functions.elements[i];
        if (function->lineStart >= index) {
            function->lineStart--;
            function->lineEnd--;
        }
    }

    for (int i = 0; i < shader->code.variables.size; i++) {
        ShaderVariable* variable = shader->code.variables.entries[i].value;
        if (variable->lineStart >= index) variable->lineStart--;
    }
}

static int countMainFunctions(ShaderObject* shader) {
    int count = 0;
    for (int i = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* function = shader->code.functions.elements[i];
        if (strcmp(function->name, "main") == 0) count++;
    }
    return count;
}

static int fragment_binding(const ShaderProgram* program, const char* name) {
    if (program)
        for (int i = 0; i < program->fragDataLocations.size; i++) {
            const SparseArray_Entry* binding = &program->fragDataLocations.entries[i];
            if (strcmp(name, binding->value) == 0)
                return binding->key;
        }
    return -1;
}
static uint32_t output_slots(const ShaderVariable* variable, int start) {
    int size = MAX(1, variable->arraySize);
    uint32_t mask = 0;
    for (int i = start; i < 32 && i - start < size; i++)
        mask |= 1u << i;
    return mask;
}
static void injectVariableDecorations(ShaderObject* shader, ShaderProgram* program) {
    uint32_t occupied = 0;
    if (shader->type == GL_FRAGMENT_SHADER) {
        for (int i = 0; i < shader->code.variables.size; i++) {
            ShaderVariable* variable = shader->code.variables.entries[i].value;
            if (cstartswith("gl_", variable->name) || variable->scopeId > 0 || variable->typeQualifier != TYPE_QUALIFIER_OUT)
                continue;
            int desired =
                variable->location >= 0 ? variable->location : fragment_binding(program, variable->name);
            if (desired >= 0)
                occupied |= output_slots(variable, desired);
        }
    }
    for (int i = 0; i < shader->code.variables.size; i++) {
        ShaderVariable* variable = shader->code.variables.entries[i].value;
        if (cstartswith("gl_", variable->name) || variable->scopeId > 0)
            continue;

        if (variable->typeQualifier == TYPE_QUALIFIER_NONE ||
            (variable->typeQualifier == TYPE_QUALIFIER_UNIFORM && shader->code.version <= 120)) {
            char* oldLine = shader->code.lines.elements[variable->lineStart];
            MARK_START_COMMENT(oldLine);
            bool hasEquals = strchr(oldLine, '=') != NULL;
            UNMARK_START_COMMENT();

            if (hasEquals) {
                char* newLine;
                if (variable->typeQualifier == TYPE_QUALIFIER_NONE) {
                    newLine = strjoin(0, 2, "const ", oldLine);
                } else
                    newLine = str_replace("uniform ", "const ", oldLine);
                shader->code.lines.elements[variable->lineStart] = newLine;
                free(oldLine);
                variable->typeQualifier = TYPE_QUALIFIER_CONST;
            }
        } else if (shader->type == GL_FRAGMENT_SHADER && variable->typeQualifier == TYPE_QUALIFIER_OUT &&
                   variable->location == -1) {
            char* oldLine = shader->code.lines.elements[variable->lineStart];
            int location = fragment_binding(program, variable->name);
            if (location < 0) {
                for (location = 0; location < 32; location++)
                    if (!(occupied & output_slots(variable, location)))
                        break;
                occupied |= output_slots(variable, location);
            }
            char* decorated = NULL;
            if (asprintf(&decorated, "layout(location = %d) %s", location, oldLine) >= 0) {
                variable->location = location;
                shader->code.lines.elements[variable->lineStart] = decorated;
                free(oldLine);
            }
        }
    }
}

static void removeReservedBuiltinNames(ShaderObject* shader) {
    /* Conservative depth declarations are optional optimization promises. ES
       can keep ordinary depth writes when the desktop qualifier is unavailable. */
    for (int i = 0; i < shader->code.lines.size; i++) {
        char* line = shader->code.lines.elements[i];
        if (strstr(line, "gl_FragDepth") && strstr(line, "layout") &&
            (strstr(line, "depth_greater") || strstr(line, "depth_less") ||
             strstr(line, "depth_unchanged") || strstr(line, "depth_any"))) {
            /* Keep source indices stable for the declaration metadata. */
            line[0] = '\0';
        }
    }
    /* ES supplies gl_FragDepth and forbids the desktop output redeclaration.
       Keep every reference and assignment to the native depth builtin. */
    if (shader->type == GL_FRAGMENT_SHADER) {
        ShaderVariable* depth = ArrayMap_get(&shader->code.variables,"gl_FragDepth");
        if (depth && depth->type == GL_FLOAT && depth->typeQualifier == TYPE_QUALIFIER_OUT)
            removeCodeLine(shader,depth->lineStart);
    }
    const char* names[] = {"gl_Position", "gl_VertexID", "gl_InstanceID", "gl_FragCoord"};
    for (int i = 0; i < ARRAY_SIZE(names); i++) {
        ShaderVariable* variable = ArrayMap_get(&shader->code.variables, names[i]);
        if (variable) removeCodeLine(shader, variable->lineStart);
    }
}

static void injectBuiltinVariables(ShaderProgram* program, ShaderObject* shader) {
    int numMainFunctions = countMainFunctions(shader);
    ShaderFunction* mainFunctions[numMainFunctions];
    for (int i = 0, j = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* shaderFunction = shader->code.functions.elements[i];
        if (strcmp(shaderFunction->name, "main") == 0) mainFunctions[j++] = shaderFunction;
    }

    int head = 0;
    insertCodeLine(shader, head++, strdup("#version 320 es"));
    insertCodeLine(shader, head++, strdup("#define GD_ARB_sample_shading 1"));
    /* Desktop GLSL has no ES sampler precision requirement. Integer volume
       samplers and cube samplers occur in Teardown's fragment shaders. */
    insertCodeLine(shader, head++, strdup("precision highp float;"));
    insertCodeLine(shader, head++, strdup("precision highp int;"));
    static const char* samplers[] = {
        "sampler2D", "sampler3D", "samplerCube", "sampler2DArray", "samplerCubeArray",
        "sampler2DShadow", "samplerCubeShadow", "sampler2DArrayShadow", "samplerCubeArrayShadow",
        "isampler2D", "isampler3D", "isamplerCube", "isampler2DArray", "isamplerCubeArray",
        "usampler2D", "usampler3D", "usamplerCube", "usampler2DArray", "usamplerCubeArray",
        "sampler2DMS", "isampler2DMS", "usampler2DMS",
        "sampler2DMSArray", "isampler2DMSArray", "usampler2DMSArray",
        "samplerBuffer", "isamplerBuffer", "usamplerBuffer"
    };
    for(unsigned i=0;i<ARRAY_SIZE(samplers);i++){
        char declaration[80];
        snprintf(declaration,sizeof(declaration),"precision highp %s;",samplers[i]);
        insertCodeLine(shader,head++,strdup(declaration));
    }

    if (shader->compiledSource && strstr(shader->compiledSource,"sampler1D")) {
        insertCodeLine(shader,head++,strdup("vec4 gd_1D_texture(sampler2D s, float x) { return texture(s, vec2(x,0.5)); }"));
        insertCodeLine(shader,head++,strdup("vec4 gd_1D_texture(sampler2D s, float x, float b) { return texture(s, vec2(x,0.5),b); }"));
        insertCodeLine(shader,head++,strdup("vec4 gd_1D_textureLod(sampler2D s, float x, float l) { return textureLod(s,vec2(x,0.5),l); }"));
        insertCodeLine(shader,head++,strdup("vec4 gd_1D_textureProj(sampler2D s, vec2 p) { return texture(s,vec2(p.x/p.y,0.5)); }"));
    }
    const char* prefix = shader->type == GL_VERTEX_SHADER ? "out" : "in";

    if (shader->type == GL_VERTEX_SHADER) {
        if ((shader->code.flags & FLAG_BUILTIN_COLOR)) insertCodeLine(shader, head++, strdup("in vec4 gd_Color;"));
        if ((shader->code.flags & FLAG_BUILTIN_SECONDARY_COLOR)) insertCodeLine(shader, head++, strdup("in vec4 gd_SecondaryColor;"));
        if ((shader->code.flags & FLAG_BUILTIN_VERTEX)) insertCodeLine(shader, head++, strdup("in vec4 gd_Vertex;"));
        if ((shader->code.flags & FLAG_BUILTIN_NORMAL)) insertCodeLine(shader, head++, strdup("in vec3 gd_Normal;"));

        if (shader->code.flags & FLAG_BUILTIN_MULTITEXCOORD) {
            char text[64];
            for (int i = 0; i < MAX_TEXTURES; i++) {
                sprintf(text, "in vec4 gd_MultiTexCoord%d;", i);
                insertCodeLine(shader, head++, strdup(text));
            }
        }

        if (shader->code.flags & FLAG_BUILTIN_FOGCOORD) insertCodeLine(shader, head++, strdup("in float gd_FogCoord;"));
    }

    if ((shader->code.flags & FLAG_BUILTIN_FRONT_COLOR) || (shader->code.flags & FLAG_BUILTIN_BACK_COLOR)) {
        insertCodeLine(shader, head++, strjoin(' ', 2, prefix, "vec4 gd_FrontColor;"));
        insertCodeLine(shader, head++, strjoin(' ', 2, prefix, "vec4 gd_BackColor;"));

        if (shader->type == GL_VERTEX_SHADER && !(shader->code.flags & FLAG_BUILTIN_BACK_COLOR)) {
            for (int i = 0; i < numMainFunctions; i++) insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup("gd_BackColor = gd_FrontColor;"));
        }
    }

    if ((shader->code.flags & FLAG_BUILTIN_FRONT_SECONDARY_COLOR) || (shader->code.flags & FLAG_BUILTIN_BACK_SECONDARY_COLOR)) {
        insertCodeLine(shader, head++, strjoin(' ', 2, prefix, "vec4 gd_FrontSecondaryColor;"));
        insertCodeLine(shader, head++, strjoin(' ', 2, prefix, "vec4 gd_BackSecondaryColor;"));

        if (shader->type == GL_VERTEX_SHADER && !(shader->code.flags & FLAG_BUILTIN_BACK_SECONDARY_COLOR)) {
            for (int i = 0; i < numMainFunctions; i++) insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup("gd_BackSecondaryColor = gd_FrontSecondaryColor;"));
        }
    }

    if (shader->code.flags & FLAG_BUILTIN_TEXCOORD) {
        char text[64];
        sprintf(text, "%s vec4 gd_TexCoord[%d];", prefix, MAX_TEXTURES);
        insertCodeLine(shader, head++, strdup(text));
    }

    if (shader->code.flags & FLAG_BUILTIN_FOG_FRAGCOORD) {
        insertCodeLine(shader, head++, strjoin(' ', 2, prefix, "float gd_FogFragCoord;"));
    }

    if (shader->code.flags & FLAG_BUILTIN_FRAG_COLOR) {
        bool hasOutVariable = false;
        for (int i = 0; i < shader->code.variables.size && !hasOutVariable; i++) {
            ShaderVariable* variable = shader->code.variables.entries[i].value;
            if (variable->typeQualifier == TYPE_QUALIFIER_OUT) hasOutVariable = true;
        }
        if (hasOutVariable) {
            insertCodeLine(shader, head++, strdup("vec4 gd_FragColor = vec4(0.0, 0.0, 0.0, 1.0);"));
        }
        else insertCodeLine(shader, head++, strdup("out vec4 gd_FragColor;"));
    }
    if (shader->code.flags & FLAG_BUILTIN_MODEL_VIEW_MATRIX) insertCodeLine(shader, head++, strdup("uniform mat4 gd_ModelViewMatrix;"));
    if (shader->code.flags & FLAG_BUILTIN_PROJECTION_MATRIX) insertCodeLine(shader, head++, strdup("uniform mat4 gd_ProjectionMatrix;"));
    if (shader->code.flags & FLAG_BUILTIN_MODEL_VIEW_PROJECTION_MATRIX) insertCodeLine(shader, head++, strdup("uniform mat4 gd_ModelViewProjectionMatrix;"));
    if (shader->code.flags & FLAG_FTRANSFORM)
        insertCodeLine(shader, head++, strdup("vec4 gd_ftransform(){return gd_ModelViewProjectionMatrix*gd_Vertex;}"));

    if (shader->code.flags & FLAG_NORMAL_MATRIX)
        insertCodeLine(shader, head++, strdup("uniform mat3 gd_NormalMatrix;"));
    if (shader->code.flags & FLAG_LIGHT_SOURCE) {
        char declaration[1024];
        snprintf(declaration, sizeof(declaration),
            "struct gd_LightSourceParameters {vec4 ambient;vec4 diffuse;vec4 specular;vec4 position;vec4 halfVector;vec3 spotDirection;float spotExponent;float spotCutoff;float spotCosCutoff;float constantAttenuation;float linearAttenuation;float quadraticAttenuation;};uniform gd_LightSourceParameters gd_LightSource[%d];", MAX_LIGHTS);
        insertCodeLine(shader, head++, strdup(declaration));
    }
    if (shader->code.flags & FLAG_MATERIAL)
        insertCodeLine(shader, head++, strdup("struct gd_MaterialParameters {vec4 emission;vec4 ambient;vec4 diffuse;vec4 specular;float shininess;};uniform gd_MaterialParameters gd_FrontMaterial;uniform gd_MaterialParameters gd_BackMaterial;"));

    if (shader->code.flags & FLAG_BUILTIN_TEXTURE_MATRIX) {
        char text[64];
        sprintf(text, "uniform mat4 gd_TextureMatrix[%d];", MAX_TEXTURES);
        insertCodeLine(shader, head++, strdup(text));
    }

    if (shader->code.flags & FLAG_BUILTIN_FOG) {
        char* fogShader = strdup(SHADER_CHUNK_FOG);
        FOREACH_LINE(fogShader, strlen(fogShader)+1, insertCodeLine(shader, head++, strdup(line)););
        free(fogShader);
    }

    if (shader->code.version < 140 && shader->type == GL_FRAGMENT_SHADER) {
        insertCodeLine(shader, head++, strdup("#define GD_ALPHA_TEST 1"));

        char* alphaTestShader = strdup(SHADER_CHUNK_ALPHA_TEST);
        for (int i = 0; i < numMainFunctions; i++) {
            FOREACH_LINE(alphaTestShader, strlen(alphaTestShader)+1, insertCodeLine(shader, mainFunctions[i]->lineStart, strdup(line)););

            insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup("#if GD_ALPHA_TEST"));
            ShaderVariable* colorOut = NULL;
            if (program->fragDataLocations.size > 0) {
                char* fragColorName = SparseArray_get(&program->fragDataLocations, 0);
                if (fragColorName) colorOut = ArrayMap_get(&shader->code.variables, fragColorName);
            }
            else if ((shader->code.flags & FLAG_BUILTIN_FRAG_COLOR)) {
                insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup("applyAlphaTest(gd_FragColor.a);"));
            }
            else {
                for (int j = 0; j < shader->code.variables.size; j++) {
                    ShaderVariable* variable = shader->code.variables.entries[j].value;
                    if (variable->typeQualifier == TYPE_QUALIFIER_OUT) {
                        if (!colorOut || variable->location == 0) colorOut = variable;
                    }
                }
            }

            if (colorOut) {
                ShaderVariable* variable = ArrayMap_get(&shader->code.variables, colorOut->name);
                char string[128];
                if (variable && variable->arraySize > 0) {
                    sprintf(string, "applyAlphaTest(%s[0].a);", colorOut->name);
                }
                else sprintf(string, "applyAlphaTest(%s.a);", colorOut->name);
                insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup(string));
            }

            insertCodeLine(shader, mainFunctions[i]->lineEnd, strdup("#endif"));
        }
        free(alphaTestShader);
    }
}

static void clearShaderCode(ShaderObject* shader) {
    numeric_free_model(shader->code.numericModel);shader->code.numericModel=NULL;
    for (int i = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* function = shader->code.functions.elements[i];
        IntArray_clear(&function->paramTypes);
        MEMFREE(function->name);
    }

    for (int i = 0; i < shader->code.variables.size; i++) {
        ShaderVariable* variable = shader->code.variables.entries[i].value;
        ShaderVariable* next = variable->members;
        while (next) {
            ShaderVariable* member = next;
            next = next->members;
            MEMFREE(member->name);
            MEMFREE(member);
        }

        MEMFREE(variable->name);
        MEMFREE(variable->blockName);
        MEMFREE(variable);
    }

    ArrayList_free(&shader->code.functions, true);
    ArrayMap_free(&shader->code.variables, false, false);
    ArrayMap_free(&shader->code.definedMacros, true, true);
    ArrayList_free(&shader->code.lines, true);
    memset(&shader->code, 0, sizeof(shader->code));
}

static void destroyShaderObject(GLClientState* clientState, ShaderObject* shader) {
    if (!shader) return;
    for (int i = 0; i < clientState->programs->size; i++) {
        ShaderProgram* program = clientState->programs->entries[i].value;
        ArrayList_remove(&program->attachedShaders, shader);
    }

    clearShaderCode(shader);
    free(shader->source);
    free(shader->compiledSource);
    free(shader->nativeSource);
    free(shader->nativeSourceInput);
    free(shader);
}

static void destroyShaderProgram(ShaderProgram* program) {
    if (!program) return;
    SparseArray_free(&program->fragDataLocations, true);
    ArrayList_free(&program->attachedShaders, false);
    free(program);
}

bool ShaderConverter_setShaderSource(GLuint shaderId, GLsizei count, const GLchar* const* strings, const GLint* lengths) {
    if (count < 0 || (count && !strings)) return false;
    size_t total = 0;
    for (int i = 0; i < count; ++i) {
        if (!strings[i]) return false;
        size_t n = lengths && lengths[i] >= 0 ? (size_t)lengths[i] : strlen(strings[i]);
        if (n > INT_MAX - total) return false;
        total += n;
    }
    char* source = malloc(total + 1);
    if (!source) return false;
    size_t offset = 0;
    for (int i = 0; i < count; ++i) {
        size_t n = lengths && lengths[i] >= 0 ? (size_t)lengths[i] : strlen(strings[i]);
        memcpy(source + offset, strings[i], n); offset += n;
    }
    source[total] = 0;
    GLX_CONTEXT_LOCK();
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);
    if (shader) { free(shader->source); shader->source = source; }
    else free(source);
    GLX_CONTEXT_UNLOCK();
    return shader != NULL;
}
/* Injection uses source-line boundaries. Keep braces of compact function
   bodies on distinct lines without changing comments or preprocessor text. */
static char* splitShaderBlocks(const char* source) {
    size_t size = strlen(source);
    if (size > (SIZE_MAX - 1) / 3) return NULL;
    char* result = malloc(size * 3 + 1);
    if (!result) return NULL;
    size_t out = 0;
    bool lineComment = false, blockComment = false, directive = false, lineStart = true, quoted=false,escaped=false;
    for (size_t i = 0; i < size; ++i) {
        char c = source[i], next = source[i+1];
        if (!quoted && !lineComment && !blockComment && lineStart && c != ' ' && c != '\t' && c != '\r' && c != '\n' && !(c=='/'&&(next=='/'||next=='*'))) {
            directive = c == '#'; lineStart = false;
        }
        if(!lineComment&&!blockComment&&(quoted||c=='"')){
            result[out++]=c;
            if(c=='"'&&!escaped)quoted=!quoted;
            escaped=c=='\\'&&!escaped;
            continue;
        }
        if (!lineComment && !blockComment && c == '/' && next == '/') lineComment = true;
        if (!lineComment && !blockComment && c == '/' && next == '*') {
            blockComment = true; result[out++] = c; result[out++] = source[++i]; continue;
        }
        if (blockComment && c == '*' && next == '/') {
            result[out++] = c; result[out++] = source[++i]; blockComment = false; continue;
        }
        if (!directive && !lineComment && !blockComment && c == '}') {
            if (out && result[out-1] != '\n') result[out++] = '\n';
        }
        result[out++] = c;
        if (!directive && !lineComment && !blockComment && (c == '{' || c == '}' || c == ';') && next != '\n') result[out++] = '\n';
        if (c == '\n') {
            bool continued=(i&&source[i-1]=='\\')||(i>1&&source[i-1]=='\r'&&source[i-2]=='\\');
            if(!continued&&!blockComment){lineComment=false;directive=false;lineStart=true;}
            else if(!continued&&!directive)lineStart=true;
        }
    }
    result[out] = 0;
    return result;
}

static void parseCompiledSource(ShaderObject* shader,ShaderProgram* program) {
    clearShaderCode(shader);
    char* source = splitShaderBlocks(shader->compiledSource ? shader->compiledSource : "");
    iterateShaderSource(shader, source, strlen(source));
    free(source);
    removeReservedBuiltinNames(shader);
    injectVariableDecorations(shader,program);
}

void ShaderConverter_getShaderSource(ShaderObject* shader, ArrayBuffer* outSource) {
    for (int i = 0; i < shader->code.lines.size; i++) {
        char* line = shader->code.lines.elements[i];
        ArrayBuffer_putBytes(outSource, line, strlen(line));
        ArrayBuffer_put(outSource, '\n');
    }
    ArrayBuffer_put(outSource, '\0');
}

GLuint ShaderConverter_createShader(GLenum type) {
    GLX_CONTEXT_LOCK();
    GLuint shaderId = glCreateShader(type);
    if (!shaderId) { GLX_CONTEXT_UNLOCK(); return 0; }
    ShaderObject* shaderObject = calloc(1, sizeof(ShaderObject));
    shaderObject->id = shaderId;
    shaderObject->type = type;

    SparseArray_put(currentRenderer->clientState.shaders, shaderId, shaderObject);
    GLX_CONTEXT_UNLOCK();
    return shaderId;
}

ShaderObject* ShaderConverter_getShader(GLuint shaderId) {
    GLX_CONTEXT_LOCK();
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);
    GLX_CONTEXT_UNLOCK();
    return shader;
}

void ShaderConverter_deleteShader(GLuint shaderId) {
    GLX_CONTEXT_LOCK();
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);
    if (shader) {
        shader->deleted = true;
        if (!shader->attached) {
            glDeleteShader(shader->id);
            SparseArray_remove(currentRenderer->clientState.shaders, shader->id);
            destroyShaderObject(&currentRenderer->clientState, shader);
        }
    }
    GLX_CONTEXT_UNLOCK();
}

ShaderProgram* ShaderConverter_getProgram(GLuint programId) {
    if (programId == 0) return NULL;
    GLX_CONTEXT_LOCK();
    ShaderProgram* program = SparseArray_get(currentRenderer->clientState.programs, programId);
    GLX_CONTEXT_UNLOCK();
    return program;
}

static void destroyProgramLocked(ShaderProgram* program) {
    GLuint id=program->id;
    while (program->attachedShaders.size > 0) {
        ShaderObject* shader=ArrayList_removeAt(&program->attachedShaders,0);
        if (shader->attached) --shader->attached;
        if (shader->deleted && !shader->attached) {
            glDeleteShader(shader->id);
            SparseArray_remove(currentRenderer->clientState.shaders,shader->id);
            destroyShaderObject(&currentRenderer->clientState,shader);
        }
    }
    SparseArray_remove(currentRenderer->clientState.programs,id);
    destroyShaderProgram(program);
}
void ShaderConverter_deleteProgram(GLuint id) {
    GLX_CONTEXT_LOCK();
    ShaderProgram* p=SparseArray_get(currentRenderer->clientState.programs,id);
    if (p) {
        if (!p->deleted) { p->deleted=true;glDeleteProgram(id); }
        if (!p->users) destroyProgramLocked(p);
    }
    GLX_CONTEXT_UNLOCK();
}
bool ShaderConverter_useProgram(GLuint id) {
    GLX_CONTEXT_LOCK();
    ShaderProgram* p=id?SparseArray_get(currentRenderer->clientState.programs,id):NULL;
    if (id&&!p) { GLX_CONTEXT_UNLOCK();return false; }
    if (id) {
        GLint linked=0;glGetProgramiv(id,GL_LINK_STATUS,&linked);
        if(!linked){
            if(p->atlasRecovered&&currentRenderer->profile.enabled)
                println("GladioAtlasUse program=%u link_status=0",id);
            GLX_CONTEXT_UNLOCK();return false;
        }
    }
    ShaderProgram* old=currentRenderer->clientState.program;
    GLRenderer_bindProgram(currentRenderer,id);
    if(p&&p->atlasRecovered&&currentRenderer->profile.enabled&&!p->atlasUseReported){
        GLint native=0;glGetIntegerv(GL_CURRENT_PROGRAM,&native);
        println("GladioAtlasUse program=%u native_program=%d link_status=1",id,native);
        p->atlasUseReported=true;
    }
    currentRenderer->clientState.program=p;
    if (p!=old) {
        if (p)++p->users;
        if (old&&old->users&&!--old->users&&old->deleted)destroyProgramLocked(old);
    }
    GLX_CONTEXT_UNLOCK();return true;
}

GLuint ShaderConverter_createProgram() {
    GLX_CONTEXT_LOCK();
    GLuint programId = glCreateProgram();
    if (!programId) { GLX_CONTEXT_UNLOCK(); return 0; }
    ShaderProgram* program = calloc(1, sizeof(ShaderProgram));
    program->id = programId;
    for (int i = 0; i < sizeof(program->location); i += sizeof(GLint)) *(GLint*)((char*)&program->location + i) = -1;

    SparseArray_put(currentRenderer->clientState.programs, programId, program);
    GLX_CONTEXT_UNLOCK();
    return programId;
}

void ShaderConverter_attachShader(GLuint programId, GLuint shaderId) {
    GLX_CONTEXT_LOCK();
    ShaderProgram* program = SparseArray_get(currentRenderer->clientState.programs, programId);
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);

    if (program && shader && ArrayList_indexOf(&program->attachedShaders, shader) == -1) {
        ++shader->attached;
        ArrayList_add(&program->attachedShaders, shader);
    }
    GLX_CONTEXT_UNLOCK();
}

void ShaderConverter_detachShader(GLuint programId, GLuint shaderId) {
    GLX_CONTEXT_LOCK();
    ShaderProgram* program = SparseArray_get(currentRenderer->clientState.programs, programId);
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);

    if (program && shader && ArrayList_indexOf(&program->attachedShaders, shader) >= 0) {
        if (shader->attached) --shader->attached;
        ArrayList_remove(&program->attachedShaders, shader);
        if (shader->deleted && !shader->attached) {
            glDeleteShader(shader->id);
            SparseArray_remove(currentRenderer->clientState.shaders, shader->id);
            destroyShaderObject(&currentRenderer->clientState, shader);
        }
    }
    GLX_CONTEXT_UNLOCK();
}

/* Driver diagnostics can establish scalar types even when a user-defined
 * structure is outside our declaration model. Repair only a unique operand
 * on that exact line/operator, never a global literal or division rewrite. */
typedef struct {unsigned line;char op[3];} NumericDiagnostic;
static bool diagnostic_scalar(const char* row,const char* end,const char* marker,const char* type){
    const char* p=strstr(row,marker);if(!p||p>=end)return false;
    p=strchr(p,'\'');if(!p||p>=end)return false;p++;
    for(unsigned i=0;i<2;i++){
        if(!strncmp(p,"const ",6))p+=6;
        else if(!strncmp(p,"highp ",6))p+=6;
        else if(!strncmp(p,"mediump ",8))p+=8;
        else if(!strncmp(p,"lowp ",5))p+=5;
    }
    size_t n=strlen(type);return p+n<end&&!strncmp(p,type,n)&&p[n]=='\'';
}
static char* repair_numeric_diagnostics(const char* source,const char* log){
    if(strlen(source)>1024*1024)return NULL;
    NumericParser directive={.line=(char*)source};
    for(numeric_next(&directive);directive.token[0];numeric_next(&directive)){
        if(strcmp(directive.token,"#"))continue;
        numeric_next(&directive);if(!strcmp(directive.token,"line"))return NULL;
    }
    NumericDiagnostic rules[16];unsigned count=0;
    for(const char* row=log;*row && count<ARRAY_SIZE(rules);){
        const char* end=strchr(row,'\n');if(!end)end=row+strlen(row);
        const char* error=strstr(row,"ERROR: 0:");
        if(error&&error<end&&diagnostic_scalar(row,end,"left-hand operand of type","float")&&
           diagnostic_scalar(row,end,"right operand of type","int")){
            char* next;unsigned long line=strtoul(error+9,&next,10);
            const char* quote=strchr(next,'\'');
            if(line>0&&line<100000&&quote&&quote<end){
                const char* close=strchr(quote+1,'\'');size_t n=close?(size_t)(close-quote-1):0;
                if(n>0&&n<=2&&close<end){
                    char op[3]={0};memcpy(op,quote+1,n);
                    if(!strcmp(op,">=")||!strcmp(op,"<=")||!strcmp(op,">")||!strcmp(op,"<")||
                       !strcmp(op,"==")||!strcmp(op,"!=")||!strcmp(op,"/")||!strcmp(op,"*")||
                       !strcmp(op,"+")||!strcmp(op,"-")){
                        bool duplicate=false;for(unsigned i=0;i<count;i++)duplicate|=rules[i].line==line&&!strcmp(rules[i].op,op);
                        if(!duplicate){rules[count].line=(unsigned)line;memcpy(rules[count++].op,op,3);}
                    }
                }
            }
        }
        row=*end?end+1:end;
    }
    if(!count)return NULL;
    ShaderObject scratch={0};NumericCast edits[16];unsigned editsCount=0,line=1;
    for(const char* at=source;*at;line++){
        const char* end=strchr(at,'\n');if(!end)end=at+strlen(at);
        char* text=strndup(at,end-at);
        if(!text){clearShaderCode(&scratch);return NULL;}
        extractShaderDataTypes(&scratch.code,text);
        const char* first=text;while(isspace((unsigned char)*first))first++;
        for(unsigned i=0;i<count;i++)if(rules[i].line==line && *first!='#'){
            NumericParser p={.code=&scratch.code,.line=text,.repairOp=rules[i].op};
            numeric_next(&p);
            while(p.token[0]){int before=p.cursor;numeric_expression(&p,1,0);if(before==p.cursor)numeric_next(&p);}
            if(p.repairMatches==1&&p.repairRhs.end>p.repairRhs.begin){
                NumericCast e={.begin=(int)(at-source)+p.repairRhs.begin,.end=(int)(at-source)+p.repairRhs.end,.type=GL_FLOAT};
                bool duplicate=false;for(unsigned k=0;k<editsCount;k++)duplicate|=edits[k].begin==e.begin&&edits[k].end==e.end;
                if(!duplicate)edits[editsCount++]=e;
            }
        }
        removeVariablesOutOfScope(&scratch.code);
        ArrayList_add(&scratch.code.lines,text);
        at=*end?end+1:end;
    }
    clearShaderCode(&scratch);
    if(!editsCount)return NULL;
    ArrayBuffer result={0};size_t length=strlen(source);
    for(size_t i=0;i<=length;i++){
        for(unsigned k=0;k<editsCount;k++)if(edits[k].end==(int)i)ArrayBuffer_put(&result,')');
        for(unsigned k=0;k<editsCount;k++)if(edits[k].begin==(int)i)ArrayBuffer_putBytes(&result,"float(",6);
        ArrayBuffer_put(&result,source[i]);
    }
    return result.buffer;
}
#if !defined(__ANDROID__)
__attribute__((visibility("default"))) char* gd_test_numeric_repair(const char* source,const char* log){
    return repair_numeric_diagnostics(source,log);
}
#endif
static bool retry_numeric_diagnostics(ShaderObject* shader,const char* source,const char* initialLog){
    char log[2048];snprintf(log,sizeof(log),"%s",initialLog);
    const char* current=source;char* owned=NULL;
    for(unsigned attempt=0;attempt<2;attempt++){
        char* retry=repair_numeric_diagnostics(current,log);if(!retry)break;
        free(owned);owned=retry;current=retry;
        glShaderSource(shader->id,1,&current,NULL);
        uint64_t start=gd_profile_start(&currentRenderer->profile);
        glCompileShader(shader->id);gd_profile_end(&currentRenderer->profile,GD_COMPILE,start,strlen(current));
        GLint ok=0;glGetShaderiv(shader->id,GL_COMPILE_STATUS,&ok);
        if(ok){
            free(shader->nativeSourceInput);shader->nativeSourceInput=shader->nativeSource;
            shader->nativeSource=strdup(current);
            println("GladioShaderRecovery shader=%u reason=scalar-float-int attempt=%u",shader->id,attempt+1);
            free(owned);return true;
        }
        glGetShaderInfoLog(shader->id,sizeof(log),NULL,log);
    }
    if(!owned)return false;
    free(owned);
    glShaderSource(shader->id,1,&source,NULL);glCompileShader(shader->id);
    return false;
}

/* Unknown types, such as user-defined structure members, can prevent the
 * numeric pass from resolving this overload. Retry only a diagnostic that
 * names min itself, leaving working shaders and application overloads alone. */
static bool retry_min_overload(ShaderObject* shader, const char* source, const char* log) {
    if (shader->code.version < 130 || strstr(source, "gd_compat_min")) return false;
    bool minError = false;
    for (const char* line = log; *line;) {
        const char* end = strchr(line, '\n');
        if (!end) end = line + strlen(line);
        const char* qualcomm = strstr(line, "'min' : no matching overloaded function");
        const char* mesa = strstr(line, "no matching function for call to `min(");
        if ((qualcomm && qualcomm < end) || (mesa && mesa < end)) {
            minError = true;
            break;
        }
        line = *end ? end + 1 : end;
    }
    if (!minError) return false;
    for (int i = 0; i < shader->code.functions.size; i++) {
        ShaderFunction* function = shader->code.functions.elements[i];
        if (!strcmp(function->name, "min")) return false;
    }
    /* Reject a macro or token-pasted name we cannot safely rewrite. */
    NumericParser lexer = {.line = (char*)source};
    for (numeric_next(&lexer); lexer.token[0]; numeric_next(&lexer)) {
        if (strcmp(lexer.token, "#")) continue;
        int directive = lexer.start;
        numeric_next(&lexer);
        if (!strcmp(lexer.token, "#")) return false;
        if (strcmp(lexer.token, "define") && strcmp(lexer.token, "undef")) continue;
        numeric_next(&lexer);
        if (!memchr(source + directive, '\n', lexer.start - directive) &&
            !strcmp(lexer.token, "min")) return false;
    }
    /* Place wrappers after the version and precision prologue. */
    const char* marker="precision highp int;\n";
    const char* at=strstr(source,marker);
    if (!at) return false;
    at+=strlen(marker);
    ArrayBuffer retry={0};
    ArrayBuffer_putBytes(&retry,source,at-source);
    static const char* scalars[]={"float","int","uint"};
    static const char* vectors[]={"vec","ivec","uvec"};
    char line[192];
    for(unsigned k=0;k<3;k++) {
        const char* s=scalars[k];
        snprintf(line,sizeof(line),"%s gd_compat_min(%s a,%s b){return min(a,b);}\n",s,s,s);
        ArrayBuffer_putBytes(&retry,line,strlen(line));
        for(unsigned n=2;n<=4;n++) {
            char v[12];snprintf(v,sizeof(v),"%s%u",vectors[k],n);
            snprintf(line,sizeof(line),"%s gd_compat_min(%s a,%s b){return min(a,b);}\n"
                "%s gd_compat_min(%s a,%s b){return min(a,b);}\n",v,v,v,v,v,s);
            ArrayBuffer_putBytes(&retry,line,strlen(line));
        }
    }
    for(unsigned k=1;k<3;k++) {
        const char* s=scalars[k];
        snprintf(line,sizeof(line),"float gd_compat_min(float a,%s b){return min(a,float(b));}\n"
            "float gd_compat_min(%s a,float b){return min(float(a),b);}\n",s,s);
        ArrayBuffer_putBytes(&retry,line,strlen(line));
        for(unsigned n=2;n<=4;n++) {
            char v[12],i[12];snprintf(v,sizeof(v),"vec%u",n);snprintf(i,sizeof(i),"%s%u",vectors[k],n);
            snprintf(line,sizeof(line),"%s gd_compat_min(%s a,%s b){return min(a,float(b));}\n",v,v,s);
            ArrayBuffer_putBytes(&retry,line,strlen(line));
            snprintf(line,sizeof(line),"%s gd_compat_min(%s a,float b){return min(%s(a),b);}\n",v,i,v);
            ArrayBuffer_putBytes(&retry,line,strlen(line));
            snprintf(line,sizeof(line),"%s gd_compat_min(%s a,%s b){return min(a,%s(b));}\n",v,v,i,v);
            ArrayBuffer_putBytes(&retry,line,strlen(line));
            snprintf(line,sizeof(line),"%s gd_compat_min(%s a,%s b){return min(%s(a),b);}\n",v,i,v,v);
            ArrayBuffer_putBytes(&retry,line,strlen(line));
        }
    }
    const char* define="#define min gd_compat_min\n";
    ArrayBuffer_putBytes(&retry,define,strlen(define));
    ArrayBuffer_putBytes(&retry,at,strlen(at)+1);
    const GLchar* text=retry.buffer;
    glShaderSource(shader->id,1,&text,NULL);
    uint64_t start=gd_profile_start(&currentRenderer->profile);
    glCompileShader(shader->id);
    gd_profile_end(&currentRenderer->profile,GD_COMPILE,start,strlen(text));
    GLint ok=0;glGetShaderiv(shader->id,GL_COMPILE_STATUS,&ok);
    if(ok)println("gladio: shader %u recovered mixed min overload",shader->id);
    else {
        /* Restore the original diagnostic and failed compile state. */
        glShaderSource(shader->id,1,&source,NULL);
        glCompileShader(shader->id);
    }
    ArrayBuffer_free(&retry);
    return ok!=0;
}

/* Capture declarations automatically when bounded diagnostics were not
 * enough to recover a shader. Failure-only and capped per context. */
static void report_failed_shader_sources(ShaderObject* shader,const char* native){
    if(!currentRenderer->profile.enabled || currentRenderer->shaderFailureDumps>=2)return;
    currentRenderer->shaderFailureDumps++;
    const char* sources[]={shader->source?shader->source:"",native};
    const char* kinds[]={"desktop","translated"};
    for(unsigned k=0;k<2;k++){
        const char* at=sources[k];unsigned limit=k?128:64;
        for(unsigned line=1;*at&&line<=limit;line++){
            const char* end=strchr(at,'\n');if(!end)end=at+strlen(at);
            println("GladioShaderSource shader=%u kind=%s line=%u text=%.*s",shader->id,kinds[k],line,(int)MIN(end-at,512),at);
            at=*end?end+1:end;
        }
    }
}
static void compileShaderObject(ShaderProgram* program, ShaderObject* shader) {
    ArrayBuffer shaderSource = {0};
    ShaderConverter_getShaderSource(shader, &shaderSource);

#if IS_DEBUG_ENABLED(DEBUG_MODE_SHADER_INFO)
    printShaderLines(shader->type, shader->id, program->id, shaderSource.buffer, strlen(shaderSource.buffer));
#endif

    const char* cachedInput=shader->nativeSourceInput?shader->nativeSourceInput:shader->nativeSource;
    if(cachedInput&&strcmp(cachedInput,shaderSource.buffer)==0){
        ArrayBuffer_free(&shaderSource);
        return;
    }
    free(shader->nativeSourceInput);shader->nativeSourceInput=NULL;
    free(shader->nativeSource);
    shader->nativeSource=strdup(shaderSource.buffer);
    glShaderSource(shader->id, 1, (const GLchar* const*)&shaderSource.buffer, NULL);
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    glCompileShader(shader->id);
    gd_profile_end(&currentRenderer->profile,GD_COMPILE,profile,strlen(shaderSource.buffer));
    GLint compileStatus;
    glGetShaderiv(shader->id, GL_COMPILE_STATUS, &compileStatus);
    if (!compileStatus) {
        char log[2048] = {0};
        glGetShaderInfoLog(shader->id, sizeof(log), NULL, log);
        compileStatus=retry_numeric_diagnostics(shader,shaderSource.buffer,log);
        if(!compileStatus)compileStatus=retry_min_overload(shader,shaderSource.buffer,log);
        if (!compileStatus) {
            println("gladio: shader %u compile failed: %s", shader->id, log);
            report_failed_shader_sources(shader,shaderSource.buffer);
            if (getenv("GLADIO_SHADER_DEBUG")) println("gladio: translated shader %u:\n%s", shader->id, shaderSource.buffer);
            else {
                /* Bounded context around compiler-reported line numbers. */
                const char* p=log;
                unsigned printed=0;
                while (*p && printed<8) {
                    const char* colon=strchr(p,':');
                    if(!colon)break;
                    char* end;
                    long file=strtol(colon+1,&end,10);
                    if(end!=colon+1&&*end==':'&&file==0) {
                        const char* begin=end+1;
                        long number=strtol(begin,&end,10);
                        if(end!=begin&&number>0&&number<100000) {
                            const char* line=shaderSource.buffer;
                            for(long n=1;n<number&&line;n++) {
                                line=strchr(line,'\n');if(line)++line;
                            }
                            if(line) {
                                const char* stop=strchr(line,'\n');
                                int length=(int)(stop?stop-line:strlen(line));
                                println("gladio: shader %u line %ld: %.*s",shader->id,number,MIN(length,400),line);
                                ++printed;
                            }
                        }
                    }
                    p=colon+1;
                }
            }
        }
    }
    shader->compileStatus = compileStatus ? COMPILE_STATUS_SUCCESS : COMPILE_STATUS_ERROR;
    ArrayBuffer_free(&shaderSource);

#if IS_DEBUG_ENABLED(DEBUG_MODE_SHADER_INFO)
    if (!compileStatus) {
        GLchar infoLog[512];
        glGetShaderInfoLog(shader->id, 512, NULL, infoLog);
        println("gladio: %s:%d compile error \n%s\n", glEnumToString(shader->type), shader->id, infoLog);
        exit(1);
    }
#endif
}

void ShaderConverter_compileShader(GLuint shaderId) {
    GLX_CONTEXT_LOCK();
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);
    if (shader) {
        char* source = gd_shader_preprocess(shader->source ? shader->source : "",getGLExtensions(NULL));
        if(!source)source=strdup("#version 330\n#error GLSL preprocessing failed\n");
        if (source) {
            free(shader->compiledSource); shader->compiledSource = source;
            parseCompiledSource(shader,NULL);
            ShaderProgram standalone = {0};
            injectBuiltinVariables(&standalone, shader);
            compileShaderObject(&standalone, shader);
            shader->standaloneNative=shader->compileStatus==COMPILE_STATUS_SUCCESS;
        }
    }
    GLX_CONTEXT_UNLOCK();
}

static ShaderFunction* findOriginFunction(ShaderFunction* targetFunction, ArrayList* functions) {
    for (int i = 0; i < functions->size; i++) {
        ShaderFunction* originFunction = functions->elements[i];
        if (strcmp(originFunction->name, targetFunction->name) == 0 && originFunction->paramTypes.size == targetFunction->paramTypes.size) {
            bool found = true;
            for (int j = 0; j < originFunction->paramTypes.size && found; j++) {
                if (originFunction->paramTypes.values[j] != targetFunction->paramTypes.values[j]) found = false;
            }
            if (found) return originFunction;
        }
    }
    return NULL;
}

static void mergeSeparateShaders(ShaderProgram* program, ShaderObject* mainShader) {
    int head = 0;
    for (int i = 0, j, k; i < program->attachedShaders.size; i++) {
        ShaderObject* separateShader = program->attachedShaders.elements[i];
        if (separateShader != mainShader && separateShader->type == mainShader->type && countMainFunctions(separateShader) == 0) {
            for (j = 0; j < separateShader->code.variables.size; j++) {
                ShaderVariable* targetVariable = separateShader->code.variables.entries[j].value;
                ShaderVariable* originVariable = ArrayMap_get(&mainShader->code.variables, targetVariable->name);
                if (!originVariable && targetVariable->scopeId == 0 && targetVariable->groupId == 0) {
                    insertCodeLine(mainShader, head++, stringifyShaderVariable(targetVariable));
                }
            }

            for (j = 0; j < separateShader->code.functions.size; j++) {
                ShaderFunction* targetFunction = separateShader->code.functions.elements[j];
                ShaderFunction* originFunction = findOriginFunction(targetFunction, &mainShader->code.functions);
                if (originFunction && !originFunction->hasBody && targetFunction->hasBody) {
                    int lineIndex = originFunction->lineStart;
                    removeCodeLine(mainShader, lineIndex);
                    for (k = targetFunction->lineStart; k <= targetFunction->lineEnd; k++) {
                        char* line = separateShader->code.lines.elements[k];
                        insertCodeLine(mainShader, lineIndex++, strdup(line));
                    }
                }
            }

            mainShader->code.flags |= separateShader->code.flags;
        }
    }
}

/* Some native linkers reject the identical struct varying used by the
 * shared vector/bitmap atlas shader. Split only this exact interface after
 * a native link failure. Keep the struct private so helper parameters,
 * whole-struct expressions and early returns retain their semantics. */
static char* atlas_varying_source(const char* source,bool vertex) {
    if(!source||strstr(source,"gd_atlas_v_")||strstr(source,"gd_atlas_main"))return NULL;
    static const char shape[]="struct vertex {\nvec4 color;\nvec4 texcoord;\nmat2x4 color_xform;\nfloat depth_bias;\n}\n;\n";
    const char* def=strstr(source,shape);
    const char* declaration=vertex?"out vertex v;":"in vertex v;";
    const char* at=strstr(source,declaration);
    const char* mainfn=strstr(source,"void main(");
    if(!def||!at||!mainfn||def>at||at>mainfn||at==source||at[-1]!='\n'||
       mainfn==source||mainfn[-1]!='\n')return NULL;
    const char* direction=vertex?"out":"in";
    const char* after=at+strlen(declaration);
    if(*after!='\n')return NULL;
    size_t size=strlen(source)+1024;
    char* text=malloc(size);if(!text)return NULL;
    snprintf(text,size,"%.*svertex v;\n"
             "%s highp vec4 gd_atlas_v_color;\n"
             "%s highp vec4 gd_atlas_v_texcoord;\n"
             "%s highp vec4 gd_atlas_v_xform0;\n"
             "%s highp vec4 gd_atlas_v_xform1;\n"
             "%s highp float gd_atlas_v_depth;\n"
             "%.*svoid gd_atlas_main(%s\n%s",
             (int)(at-source),source,direction,direction,direction,direction,direction,
             (int)(mainfn-after),after,mainfn+strlen("void main("),
             vertex?
             "void main(){gd_atlas_main();gd_atlas_v_color=v.color;"
             "gd_atlas_v_texcoord=v.texcoord;gd_atlas_v_xform0=v.color_xform[0];"
             "gd_atlas_v_xform1=v.color_xform[1];gd_atlas_v_depth=v.depth_bias;}\n":
             "void main(){v.color=gd_atlas_v_color;v.texcoord=gd_atlas_v_texcoord;"
             "v.color_xform=mat2x4(gd_atlas_v_xform0,gd_atlas_v_xform1);"
             "v.depth_bias=gd_atlas_v_depth;gd_atlas_main();}\n");
    return text;
}
static bool retry_atlas_varyings(ShaderProgram* program) {
    if(program->attachedShaders.size!=2)return false;
    GLint feedback=0;
    glGetProgramiv(program->id,GL_TRANSFORM_FEEDBACK_VARYINGS,&feedback);
    if(feedback)return false;
    ShaderObject* original[2]={NULL,NULL};
    for(int i=0;i<2;i++){
        ShaderObject* shader=program->attachedShaders.elements[i];
        int slot=shader->type==GL_VERTEX_SHADER?0:shader->type==GL_FRAGMENT_SHADER?1:-1;
        if(slot<0||original[slot])return false;
        original[slot]=shader;
    }
    GLuint replacement[2]={0,0};
    char* text[2]={NULL,NULL};
    bool linked=false,attached=false;
    for(int i=0;i<2;i++){
        text[i]=atlas_varying_source(original[i]->nativeSource,i==0);
        if(!text[i])goto done;
        replacement[i]=glCreateShader(original[i]->type);
        if(!replacement[i])goto done;
        const GLchar* src=text[i];
        glShaderSource(replacement[i],1,&src,NULL);glCompileShader(replacement[i]);
        GLint ok=0;glGetShaderiv(replacement[i],GL_COMPILE_STATUS,&ok);
        if(!ok)goto done;
    }
    for(int i=0;i<2;i++){
        glDetachShader(program->id,original[i]->id);
        glAttachShader(program->id,replacement[i]);
    }
    attached=true;
    glLinkProgram(program->id);
    GLint status=0;glGetProgramiv(program->id,GL_LINK_STATUS,&status);
    linked=status!=0;
done:
    for(int i=0;i<2;i++){
        /* Keep the actual linked stages attached on success. Some native
           linkers defer executable creation until first use/validation.
           Delete-mark the private shader objects: the program owns their
           lifetime until its next relink or deletion. Desktop attachment
           queries continue to use the original tracked shader objects. */
        if(attached&&!linked){glDetachShader(program->id,replacement[i]);glAttachShader(program->id,original[i]->id);}
        if(replacement[i])glDeleteShader(replacement[i]);
        free(text[i]);
    }
    program->atlasRecovered=linked;
    /* Do not leave a failed compatibility link replacing the original
       driver's status or log. Attached desktop shader objects stay intact. */
    if(attached&&!linked)glLinkProgram(program->id);
    if(linked&&currentRenderer->profile.enabled)
        println("GladioCompatibility program=%u flattened_atlas_varyings=1",program->id);
    return linked;
}

/* Bumped whenever a program is (re)linked: linking resets every uniform value,
   so the builtin uniform cache must not skip uploads on stale values. */
static unsigned gd_uniformCacheEpoch = 0;

static void linkShaderProgram(ShaderProgram* program) {
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    glLinkProgram(program->id);
    gd_profile_end(&currentRenderer->profile,GD_LINK,profile,0);
    GLint linked;glGetProgramiv(program->id,GL_LINK_STATUS,&linked);
    bool retry=false;
    if(!linked){
        char log[2048]={0};glGetProgramInfoLog(program->id,sizeof(log),NULL,log);
        retry=strstr(log,"input v not declared in output from previous stage")!=NULL;
    }
#ifdef GLADIO_HOST_X11_TEST
    bool forceAtlas=getenv("GLADIO_TEST_ATLAS_VARYINGS")!=NULL;
    retry|=forceAtlas;
#endif
    if(retry){
        bool recovered=retry_atlas_varyings(program);
#ifdef GLADIO_HOST_X11_TEST
        if(forceAtlas&&!recovered)abort();
#endif
        if(recovered)linked=1;
    }
    if(!linked) {
        char log[2048]={0};glGetProgramInfoLog(program->id,sizeof(log),NULL,log);
        println("gladio: program %u link failed: %s",program->id,log);
        if(currentRenderer->profile.enabled) {
            GLint outputs=0,inputs=0;
            glGetIntegerv(GL_MAX_VERTEX_OUTPUT_COMPONENTS,&outputs);
            glGetIntegerv(GL_MAX_FRAGMENT_INPUT_COMPONENTS,&inputs);
            println("GladioLinkFailure program=%u vertex_output_limit=%d fragment_input_limit=%d attachments=%d",
                program->id,outputs,inputs,program->attachedShaders.size);
            bool dumpSources=currentRenderer->linkFailureDumps<2;
            if(dumpSources)currentRenderer->linkFailureDumps++;
            for(int i=0;i<program->attachedShaders.size;i++) {
                ShaderObject* shader=program->attachedShaders.elements[i];
                GLint compiled=0;glGetShaderiv(shader->id,GL_COMPILE_STATUS,&compiled);
                println("GladioLinkShader program=%u shader=%u stage=0x%x compiled=%d flags=0x%x",
                    program->id,shader->id,shader->type,compiled,shader->code.flags);
                /* A useful driver log can still omit the declarations that
                   caused a stage-interface mismatch. Capture both inputs on
                   failure only, bounded independently of compile failures. */
                if(dumpSources) {
                    const char* sources[]={shader->source,shader->nativeSource};
                    const char* kinds[]={"desktop","translated"};
                    for(unsigned k=0;k<2;k++) {
                        const char* line=sources[k]?sources[k]:"";
                        for(unsigned number=1;*line&&number<=160;number++) {
                            const char* end=strchr(line,'\n');
                            size_t length=end?(size_t)(end-line):strlen(line);
                            println("GladioLinkSource shader=%u kind=%s line=%u: %.*s",shader->id,kinds[k],number,(int)MIN(length,512),line);
                            if(!end)break;
                            line=end+1;
                        }
                    }
                }
            }
        }
        return;
    }
    program->hasBuiltinUniforms=false;program->hasBuiltinColor=false;
    program->directUnsafe=false;program->profileAtlasExamined=false;
    /* Distinguish an inactive sampler from a program which never reaches
       the draw capture. This inspection is opt-in and happens at link only. */
    if(currentRenderer->profile.enabled){
        bool atlas=false;
        for(int i=0;i<program->attachedShaders.size;i++){
            ShaderObject* shader=program->attachedShaders.elements[i];
            const char* source=shader->nativeSource;
            if(source&&(strstr(source,"bitmap_atlas")||strstr(source,"gradient_atlas")))atlas=true;
        }
        if(atlas){
            GLint count=0;glGetProgramiv(program->id,GL_ACTIVE_UNIFORMS,&count);
            println("GladioAtlasLink program=%u gradient=%d bitmap=%d metadata=%d active_uniforms=%d",
                    program->id,glGetUniformLocation(program->id,"gradient_atlas"),
                    glGetUniformLocation(program->id,"bitmap_atlas"),
                    glGetUniformLocation(program->id,"bitmap_atlas_info"),count);
            for(GLint j=0;j<count;j++){
                char name[256];GLsizei length=0;GLint size=0;GLenum type=0;
                glGetActiveUniform(program->id,j,sizeof(name),&length,&size,&type,name);
                if(length>0&&(strstr(name,"atlas")||type==GL_SAMPLER_2D_ARRAY||type==GL_SAMPLER_BUFFER))
                    println("GladioAtlasUniform program=%u name=%s type=0x%x size=%d location=%d",
                            program->id,name,type,size,glGetUniformLocation(program->id,name));
            }
        }
    }
    /* Coordinate-dependent fragment inputs and derivatives need additional
       shader translation. Keep the conventional path for these programs. */
    for(int i=0;i<program->attachedShaders.size;i++){
        ShaderObject* shader=program->attachedShaders.elements[i];
        const char* source=shader->compiledSource?shader->compiledSource:"";
        const char* original=shader->source?shader->source:"";
        const char* names[]={"gl_FragCoord","gl_PointCoord","dFdy","fwidth","interpolateAtOffset",
                            "interpolateAtSample","gl_SamplePosition","##"};
        if(shader->type!=GL_VERTEX_SHADER&&shader->type!=GL_FRAGMENT_SHADER)program->directUnsafe=true;
        for(unsigned j=0;j<ARRAY_SIZE(names);j++)
            if(strstr(source,names[j])||strstr(original,names[j]))program->directUnsafe=true;
    }
    memset(&program->location,0xff,sizeof(program->location));
    gd_uniformCacheEpoch++;


#if IS_DEBUG_ENABLED(DEBUG_MODE_SHADER_INFO)
    GLint linkStatus;
    glGetProgramiv(program->id, GL_LINK_STATUS, &linkStatus);

    if (!linkStatus) {
        GLchar infoLog[512];
        glGetProgramInfoLog(program->id, 512, NULL, infoLog);
        char attachedShaders[64] = {0};
        for (int i = 0; i < program->attachedShaders.size; i++) {
            ShaderObject* shader = program->attachedShaders.elements[i];
            sprintf(attachedShaders, "%s%s%d", attachedShaders, i > 0 ? "," : "", shader->id);
        }
        println("gladio: program %d link error [shaders: %s] \n%s\n", program->id, attachedShaders, infoLog);
        exit(1);
    }
#endif

    program->builtinFlags = 0;
    bool hasBuiltinAttributes = false;
    bool hasBuiltinUniforms = false;
    for (int i = 0; i < program->attachedShaders.size; i++) {
        ShaderObject* shader = program->attachedShaders.elements[i];
        program->builtinFlags |= shader->code.flags;
        if ((shader->code.flags & (FLAG_BUILTIN_VERTEX | FLAG_BUILTIN_COLOR | FLAG_BUILTIN_NORMAL | FLAG_BUILTIN_MULTITEXCOORD | FLAG_BUILTIN_SECONDARY_COLOR | FLAG_BUILTIN_FOGCOORD))) {
            hasBuiltinAttributes = true;
            if (shader->code.flags & FLAG_BUILTIN_COLOR) program->hasBuiltinColor = true;
        }
        if ((shader->code.flags & (FLAG_BUILTIN_MODEL_VIEW_MATRIX |
                                   FLAG_BUILTIN_PROJECTION_MATRIX |
                                   FLAG_BUILTIN_MODEL_VIEW_PROJECTION_MATRIX |
                                   FLAG_BUILTIN_TEXTURE_MATRIX |
                                   FLAG_BUILTIN_FOG | FLAG_LIGHT_SOURCE | FLAG_MATERIAL | FLAG_NORMAL_MATRIX))) {
            hasBuiltinUniforms = true;
        }
    }

    program->hasBuiltinAttributes=hasBuiltinAttributes;
    if (hasBuiltinAttributes) {
        program->location.attributes[POSITION_ARRAY_INDEX] = glGetAttribLocation(program->id, "gd_Vertex");
        program->location.attributes[COLOR_ARRAY_INDEX] = glGetAttribLocation(program->id, "gd_Color");
        program->location.attributes[NORMAL_ARRAY_INDEX] = glGetAttribLocation(program->id, "gd_Normal");
        program->location.attributes[SECONDARY_COLOR_ARRAY_INDEX] = glGetAttribLocation(program->id, "gd_SecondaryColor");
        program->location.attributes[FOG_COORD_ARRAY_INDEX] = glGetAttribLocation(program->id, "gd_FogCoord");

        for (int i = 0, j = TEXCOORD_ARRAY_INDEX; i < MAX_TEXTURES; i++, j++) {
            char attribName[32];
            sprintf(attribName, "gd_MultiTexCoord%d", i);
            program->location.attributes[j] = glGetAttribLocation(program->id, attribName);
        }
    }

    /* Resolve mixed shader inputs once, not during draws. */
    GLint active=0;glGetProgramiv(program->id,GL_ACTIVE_ATTRIBUTES,&active);
    unsigned known=0;
    uint32_t conventionalMask=0;
    for(unsigned i=0;i<GENERIC_VERTEX_ARRAY_INDEX;i++) {
        GLint loc=program->location.attributes[i];
        if(loc>=0) {
            ++known;
            if(loc<32)conventionalMask|=1u<<loc;
        }
    }
    program->genericFastMask=0;
    program->genericInputMask=0;
    program->flatAttributes=false;
    program->conventionalFast=active>0&&program->location.attributes[POSITION_ARRAY_INDEX]>=0;
    program->genericFast=active>0;
    GLint maxName=0;glGetProgramiv(program->id,GL_ACTIVE_ATTRIBUTE_MAX_LENGTH,&maxName);
    char* name=maxName>0?malloc((size_t)maxName):NULL;
    unsigned resolved=0;
    if(!name)program->conventionalFast=program->genericFast=false;
    for(GLint i=0;name&&i<active;i++) {
        GLint size=0;GLenum type=0;
        glGetActiveAttrib(program->id,i,maxName,NULL,&size,&type,name);
        GLint loc=glGetAttribLocation(program->id,name);
        bool vector=type==GL_FLOAT||type==GL_FLOAT_VEC2||type==GL_FLOAT_VEC3||type==GL_FLOAT_VEC4||
            type==GL_INT||type==GL_INT_VEC2||type==GL_INT_VEC3||type==GL_INT_VEC4||
            type==GL_UNSIGNED_INT||type==GL_UNSIGNED_INT_VEC2||type==GL_UNSIGNED_INT_VEC3||type==GL_UNSIGNED_INT_VEC4;
        if(loc<0||loc>=MAX_GENERIC_VERTEX_ATTRIBS||size!=1||!vector||
           (program->genericInputMask&(1u<<loc))) {
            program->conventionalFast=program->genericFast=false;
            break;
        }
        program->genericInputMask|=1u<<loc;
        if(!(conventionalMask&(1u<<loc))) {
            program->genericFastMask|=1u<<loc;
            ++resolved;
        }
    }
    free(name);
    if(known+resolved!=(unsigned)active)program->conventionalFast=false;
    const char* rejection=program->conventionalFast?"none":"attributes";
    for(int i=0;i<program->attachedShaders.size;i++){
        ShaderObject* shader=program->attachedShaders.elements[i];
        if(shader->type!=GL_VERTEX_SHADER&&shader->type!=GL_FRAGMENT_SHADER) {
            program->conventionalFast=program->genericFast=false;rejection="stage";continue;
        }
        NumericParser lexer={.line=shader->compiledSource?shader->compiledSource:""};
        numeric_next(&lexer);
        while(lexer.token[0]) {
            if(!strcmp(lexer.token,"flat")) program->flatAttributes=true;
            if(!strcmp(lexer.token,"gl_VertexID")||!strcmp(lexer.token,"gl_PrimitiveID")||
               !strcmp(lexer.token,"flat")||!strcmp(lexer.token,"gl_BaseVertex")||
               !strcmp(lexer.token,"gl_BaseInstance")||!strcmp(lexer.token,"gl_DrawID")||
               (lexer.token[0]=='#' && lexer.line[lexer.end]=='#')) {
                program->conventionalFast=program->genericFast=false;rejection="topology";
            }
            numeric_next(&lexer);
        }
    }
    program->location.alphaTest = glGetUniformLocation(program->id, "gd_AlphaTest");
    if (hasBuiltinUniforms) {
        program->location.modelViewMatrix = glGetUniformLocation(program->id, "gd_ModelViewMatrix");
        program->location.projectionMatrix = glGetUniformLocation(program->id, "gd_ProjectionMatrix");
        program->location.modelViewProjectionMatrix = glGetUniformLocation(program->id, "gd_ModelViewProjectionMatrix");

        char uniformName[32] = {0};
        for (int i = 0; i < MAX_TEXTURES; i++) {
            sprintf(uniformName, "gd_TextureMatrix[%d]", i);
            program->location.textureMatrix[i] = glGetUniformLocation(program->id, uniformName);
        }

        ShaderMaterial_getFogUniformLocations(program->id, program->location.fog);
        program->location.normalMatrix = glGetUniformLocation(program->id, "gd_NormalMatrix");
        static const char *lightFields[] = {"ambient",           "diffuse",
                                            "specular",          "position",
                                            "halfVector",        "spotDirection",
                                            "spotExponent",      "spotCutoff",
                                            "spotCosCutoff",     "constantAttenuation",
                                            "linearAttenuation", "quadraticAttenuation"};
        for (int i = 0; i < MAX_LIGHTS; i++)
            for (int j = 0; j < 12; j++) {
                char name[80];
                snprintf(name, sizeof(name), "gd_LightSource[%d].%s", i, lightFields[j]);
                program->location.lights[i][j] = glGetUniformLocation(program->id, name);
            }
        static const char *materialFields[] = {"emission", "ambient", "diffuse", "specular",
                                               "shininess"};
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 5; j++) {
                char name[80];
                snprintf(name, sizeof(name), "gd_%sMaterial.%s", i ? "Back" : "Front",
                         materialFields[j]);
                program->location.materials[i][j] = glGetUniformLocation(program->id, name);
            }
    }

    for (int i = 0; i < sizeof(program->location); i += sizeof(GLint)) {
        if (*(GLint*)((char*)&program->location + i) != -1) {
            program->hasBuiltinUniforms = true;
            break;
        }
    }
    if(currentRenderer->profile.enabled)println("GladioProgram id=%u active_attributes=%d conventional_attributes=%u direct_conventional=%d mvp_location=%d reject=%s",
        program->id,active,known,program->conventionalFast,program->location.modelViewProjectionMatrix,rejection);
}

void ShaderConverter_linkProgram(GLuint programId) {
    GLX_CONTEXT_LOCK();
    ShaderProgram* program = SparseArray_get(currentRenderer->clientState.programs, programId);
    if (!program) {
        GLX_CONTEXT_UNLOCK();
        return;
    }

    program->atlasRecovered=false;
    program->atlasUseReported=false;
    program->atlasValidationReported=false;
    GLint attachedCount = 0;
    glGetProgramiv(programId, GL_ATTACHED_SHADERS, &attachedCount);
    GLuint* attached = attachedCount > 0 ? malloc(attachedCount * sizeof(GLuint)) : NULL;
    if (attached) {
        glGetAttachedShaders(programId, attachedCount, NULL, attached);
        for (int i = 0; i < attachedCount; ++i) glDetachShader(programId, attached[i]);
        free(attached);
    }
    /* One successfully compiled modern shader per stage can be attached
       directly. Program-specific fragment bindings and split legacy stages
       still need the translation and merge pass. */
    bool reuse=program->fragDataLocations.size==0;
    bool modernVertexOnly=true;
    unsigned stages=0;
    for(int i=0;i<program->attachedShaders.size;i++){
        ShaderObject* shader=program->attachedShaders.elements[i];
        unsigned stage=shader->type==GL_VERTEX_SHADER?1:shader->type==GL_FRAGMENT_SHADER?2:4;
        if(!shader->standaloneNative||shader->code.version<140||shader->compileStatus!=COMPILE_STATUS_SUCCESS||(stages&stage)||countMainFunctions(shader)!=1)reuse=false;
        if(shader->type!=GL_VERTEX_SHADER || shader->code.version<140 ||
           shader->compileStatus!=COMPILE_STATUS_SUCCESS)modernVertexOnly=false;
        stages|=stage;
    }
    if(!reuse){
        for(int i=0;i<program->attachedShaders.size;i++){
            ShaderObject* shader=program->attachedShaders.elements[i];
            if(shader->compileStatus==COMPILE_STATUS_SUCCESS)parseCompiledSource(shader,program);
        }
    }
    for(int i=0;i<program->attachedShaders.size;i++){
        ShaderObject* shader=program->attachedShaders.elements[i];
        if(!reuse&&shader->compileStatus==COMPILE_STATUS_SUCCESS){
            if(countMainFunctions(shader)==0)continue; /* merged into the main shader */
            mergeSeparateShaders(program,shader);
            injectBuiltinVariables(program,shader);
            compileShaderObject(program,shader);
            shader->standaloneNative=false;
        }
        glAttachShader(programId,shader->id); /* uncompiled attachments must fail the link */
    }

    /* Desktop depth/stencil programs can omit the fragment stage. ES requires
       one for linking, even with color writes masked off (BFG shadow volumes).
       Keep this native-only stage outside desktop object/attachment tracking. */
    GLuint depthFragment=0;
    if(stages==1 && modernVertexOnly) {
        static const char* source="#version 320 es\nprecision highp float;\nvoid main(){}\n";
        depthFragment=glCreateShader(GL_FRAGMENT_SHADER);
        if(depthFragment) {
            glShaderSource(depthFragment,1,&source,NULL);glCompileShader(depthFragment);
            GLint compiled=0;glGetShaderiv(depthFragment,GL_COMPILE_STATUS,&compiled);
            if(compiled)glAttachShader(programId,depthFragment);
            if(currentRenderer->profile.enabled)
                println("GladioCompatibility program=%u depth_stencil_fragment=%d",programId,compiled);
        }
    }
    linkShaderProgram(program);
    if(depthFragment) {
        GLint compiled=0;glGetShaderiv(depthFragment,GL_COMPILE_STATUS,&compiled);
        if(compiled)glDetachShader(programId,depthFragment);
        glDeleteShader(depthFragment);
    }
    GLX_CONTEXT_UNLOCK();
}

void ShaderConverter_getShaderiv(GLuint shaderId, GLenum pname, GLint* params) {
    GLX_CONTEXT_LOCK();
    ShaderObject* shader = SparseArray_get(currentRenderer->clientState.shaders, shaderId);
    *params = 0;
    if (!shader) {
        GLX_CONTEXT_UNLOCK();
        return;
    }

    switch (pname) {
        case GL_SHADER_SOURCE_LENGTH:
            *params = shader->source ? strlen(shader->source) + 1 : 0;
            break;
        case GL_SHADER_TYPE:
            *params = shader->type;
            break;
        case GL_DELETE_STATUS:
            *params = shader->deleted;
            break;
        case GL_COMPILE_STATUS:
            *params = shader->compileStatus == COMPILE_STATUS_SUCCESS ? GL_TRUE : GL_FALSE;
            break;
        case GL_INFO_LOG_LENGTH:
            glGetShaderiv(shaderId, pname, params);
            break;
        default:
            println("gladio:getShaderiv: unimplemented pname %x", pname);
            break;
    }
    GLX_CONTEXT_UNLOCK();
}

void ShaderConverter_getProgramiv(GLuint target, GLenum pname, GLint* params) {
    *params = 0;
    if(pname==GL_ATTACHED_SHADERS){ShaderProgram* p=ShaderConverter_getProgram(target);*params=p?p->attachedShaders.size:0;return;}
    switch (pname) {
        case GL_ACTIVE_ATTRIBUTES:
        case GL_ACTIVE_ATTRIBUTE_MAX_LENGTH:
        case GL_ACTIVE_UNIFORM_BLOCKS:
        case GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH:
        case GL_ACTIVE_UNIFORMS:
        case GL_ACTIVE_UNIFORM_MAX_LENGTH:
        case GL_ATTACHED_SHADERS:
        case GL_DELETE_STATUS:
        case GL_INFO_LOG_LENGTH:
        case GL_LINK_STATUS:
        case GL_PROGRAM_BINARY_RETRIEVABLE_HINT:
        case GL_TRANSFORM_FEEDBACK_BUFFER_MODE:
        case GL_TRANSFORM_FEEDBACK_VARYINGS:
        case GL_TRANSFORM_FEEDBACK_VARYING_MAX_LENGTH:
        case GL_VALIDATE_STATUS:
            glGetProgramiv(target, pname, params);
            break;
        case GL_MAX_PROGRAM_LOCAL_PARAMETERS_ARB:
        case GL_MAX_PROGRAM_ENV_PARAMETERS_ARB:
            *params = 256;
            break;
        case GL_MAX_PROGRAM_NATIVE_INSTRUCTIONS_ARB:
        case GL_MAX_PROGRAM_INSTRUCTIONS_ARB:
            *params = 4096;
            break;
        case GL_MAX_PROGRAM_NATIVE_TEMPORARIES_ARB:
        case GL_MAX_PROGRAM_TEMPORARIES_ARB:
        case GL_MAX_PROGRAM_NATIVE_PARAMETERS_ARB:
        case GL_MAX_PROGRAM_PARAMETERS_ARB:
            *params = 64;
            break;
        case GL_MAX_PROGRAM_NATIVE_ADDRESS_REGISTERS_ARB:
        case GL_MAX_PROGRAM_ADDRESS_REGISTERS_ARB:
            *params = 4;
            break;
        case GL_MAX_PROGRAM_NATIVE_TEX_INSTRUCTIONS_ARB:
        case GL_MAX_PROGRAM_TEX_INSTRUCTIONS_ARB:
            *params = 32;
            break;
        case GL_MAX_PROGRAM_NATIVE_ALU_INSTRUCTIONS_ARB:
        case GL_MAX_PROGRAM_ALU_INSTRUCTIONS_ARB:
            *params = 1024;
            break;
        case GL_MAX_PROGRAM_TEX_INDIRECTIONS_ARB:
        case GL_MAX_PROGRAM_NATIVE_TEX_INDIRECTIONS_ARB:
            *params = 8;
            break;
        case GL_PROGRAM_LENGTH_ARB: {
            ARBProgram* program=ARBProgram_getBound(target);
            *params=program?program->asmLength:0;
            break;
        }
        case GL_PROGRAM_FORMAT_ARB:
            *params = ARBProgram_getBound(target) ? GL_PROGRAM_FORMAT_ASCII_ARB : 0;
            break;
        case GL_PROGRAM_BINDING_ARB: {
            ARBProgram* program = ARBProgram_getBound(target);
            *params = program ? program->id : 0;
            break;
        }
        case GL_PROGRAM_UNDER_NATIVE_LIMITS_ARB:
            *params = 1;
            break;
        default:
            println("gladio:getProgramiv: unimplemented pname %x", pname);
            break;
    }
}

static bool gd_constant_attrib(GLint loc, const GLfloat value[4]) {
    if (loc < 0 || loc >= 32)
        return false;
    GLRenderer* r = currentRenderer;
    uint32_t bit = 1u << loc;
    if ((r->fastConstantMask & bit) && memcmp(r->fastConstants[loc], value, 4 * sizeof(GLfloat)) == 0)
        return false;
    memcpy(r->fastConstants[loc], value, 4 * sizeof(GLfloat));
    r->fastConstantMask |= bit;
    return true;
}

static void updateBoundProgramImpl() {
    GLClientState* clientState = &currentRenderer->clientState;
    if (!clientState->program) {
        GLRenderer_useARBProgram(currentRenderer, true);
        return;
    }

    ShaderProgram* program = clientState->program;

    GLint secondary = program->location.attributes[SECONDARY_COLOR_ARRAY_INDEX];
    GLint fog = program->location.attributes[FOG_COORD_ARRAY_INDEX];
    if (secondary >= 0 && !clientState->vao->attribs[SECONDARY_COLOR_ARRAY_INDEX].state) {
        GLRenderer_disableVertexAttribute(currentRenderer, secondary);
        if (gd_constant_attrib(secondary, currentRenderer->state.secondaryColor))
            glVertexAttrib4fv(secondary, currentRenderer->state.secondaryColor);
    }
    if (fog >= 0 && !clientState->vao->attribs[FOG_COORD_ARRAY_INDEX].state) {
        GLRenderer_disableVertexAttribute(currentRenderer, fog);
        GLfloat fogValue[4] = {currentRenderer->state.fogCoord, 0, 0, 1};
        if (gd_constant_attrib(fog, fogValue))
            glVertexAttrib4fv(fog, fogValue);
    }
    if (program->hasBuiltinColor && program->location.attributes[COLOR_ARRAY_INDEX] != -1) {
        GLVertexAttrib* colorAttrib = &clientState->vao->attribs[COLOR_ARRAY_INDEX];
        if (!colorAttrib->state && !colorAttrib->boundArrayBuffer) {
            GLRenderer_disableVertexAttribute(currentRenderer, program->location.attributes[COLOR_ARRAY_INDEX]);
            GLint colorLoc = program->location.attributes[COLOR_ARRAY_INDEX];
            if (gd_constant_attrib(colorLoc, currentRenderer->state.color))
                glVertexAttrib4fv(colorLoc, currentRenderer->state.color);
        }
    }

    if (!program->hasBuiltinUniforms) return;

    /* Per-program uniform cache: alternating between programs must not
       force every uniform to be uploaded again. */
    typedef struct {
        GLuint program;
        unsigned epoch;
        bool hasAlphaTest, hasMV, hasP, hasMVP, hasTex, hasNormal, hasFog;
        GLfloat alphaFunc, alphaRef;
        GLfloat mv[16], p[16], tex[16], normal[9];
        GLfloat fogColor[4], fogD, fogS, fogE;
        uint8_t lightValid, materialValid, lightRawValid;
        GLfloat lightState[MAX_LIGHTS][29];
        GLfloat lightRaw[MAX_LIGHTS][21];
        GLfloat materialState[2][21];
    } UniformCache;
    static UniformCache caches[32];
    UniformCache* c = &caches[(program->id * 2654435761u >> 27) & 31u];
    if (c->program != program->id || c->epoch != gd_uniformCacheEpoch) {
        memset(c, 0, sizeof(*c));
        c->program = program->id;
        c->epoch = gd_uniformCacheEpoch;
        ++gd_diagUniformResets;
    }

    if (program->location.alphaTest != -1) {
        float func = (float)(currentRenderer->state.alphaTest.enabled ? currentRenderer->state.alphaTest.func : GL_ALWAYS);
        float ref = currentRenderer->state.alphaTest.ref;
        if (!c->hasAlphaTest || c->alphaFunc != func || c->alphaRef != ref) {
            c->alphaFunc = func;
            c->alphaRef = ref;
            c->hasAlphaTest = true;
            (++gd_diagUniforms, glUniform2f(program->location.alphaTest, func, ref));
        }
    }

    float* mv = NULL;
    float* p = NULL;
    bool mvDirty = false;
    bool pDirty = false;

    if (program->location.modelViewMatrix != -1 ||
        program->location.modelViewProjectionMatrix != -1 ||
        program->location.normalMatrix != -1) {
        mv = GLRenderer_getMatrixFromStack(currentRenderer, MODEL_VIEW_MATRIX_INDEX);
        if (!c->hasMV || memcmp(c->mv, mv, sizeof(c->mv)) != 0) {
            memcpy(c->mv, mv, sizeof(c->mv));
            c->hasMV = true;
            mvDirty = true;
        }
    }
    if (program->location.projectionMatrix != -1 ||
        program->location.modelViewProjectionMatrix != -1) {
        p = GLRenderer_getMatrixFromStack(currentRenderer, PROJECTION_MATRIX_INDEX);
        if (!c->hasP || memcmp(c->p, p, sizeof(c->p)) != 0) {
            memcpy(c->p, p, sizeof(c->p));
            c->hasP = true;
            pDirty = true;
        }
    }

    if (program->location.modelViewMatrix != -1 && mvDirty) {
        (++gd_diagUniforms, glUniformMatrix4fv(program->location.modelViewMatrix, 1, GL_FALSE, mv));
    }
    if (program->location.projectionMatrix != -1 && pDirty) {
        (++gd_diagUniforms, glUniformMatrix4fv(program->location.projectionMatrix, 1, GL_FALSE, p));
    }
    if (program->location.modelViewProjectionMatrix != -1 && (!c->hasMVP || mvDirty || pDirty)) {
        float mvp[16];
        mat4_multiply(mvp, p, mv);
        (++gd_diagUniforms, glUniformMatrix4fv(program->location.modelViewProjectionMatrix, 1, GL_FALSE, mvp));
        c->hasMVP = true;
    }

    bool anyTexMatrix = false;
    for (int i = 0; i < MAX_TEXTURES; i++) {
        if (program->location.textureMatrix[i] != -1) {
            anyTexMatrix = true;
            break;
        }
    }
    if (anyTexMatrix) {
        const float* tex = GLRenderer_getMatrixFromStack(currentRenderer, TEXTURE_MATRIX_INDEX);
        if (!c->hasTex || memcmp(c->tex, tex, sizeof(c->tex)) != 0) {
            memcpy(c->tex, tex, sizeof(c->tex));
            c->hasTex = true;
            for (int i = 0; i < MAX_TEXTURES; i++) {
                if (program->location.textureMatrix[i] != -1) {
                    (++gd_diagUniforms, glUniformMatrix4fv(program->location.textureMatrix[i], 1, GL_FALSE, tex));
                }
            }
        }
    }

    if (program->location.normalMatrix != -1 && (!c->hasNormal || mvDirty)) {
        float inverse[16];
        mat4_inverse(inverse, mv);
        float normal[9];
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                normal[col * 3 + row] = inverse[row * 4 + col];
            }
        }
        if (!c->hasNormal || memcmp(c->normal, normal, sizeof(c->normal)) != 0) {
            memcpy(c->normal, normal, sizeof(c->normal));
            c->hasNormal = true;
            (++gd_diagUniforms, glUniformMatrix3fv(program->location.normalMatrix, 1, GL_FALSE, normal));
        }
    }

    if (program->builtinFlags & FLAG_LIGHT_SOURCE) {
        for (int i = 0; i < MAX_LIGHTS; i++) {
            GLint* loc = program->location.lights[i];
            bool active = false;
            for (int j = 0; j < 12; j++)
                active |= loc[j] >= 0;
            if (!active) continue;

            GLLight* light = &currentRenderer->lights[i];
            GLfloat raw[21];
            memcpy(raw + 0, light->ambient, 3 * sizeof(GLfloat));
            memcpy(raw + 3, light->diffuse, 3 * sizeof(GLfloat));
            memcpy(raw + 6, light->specular, 3 * sizeof(GLfloat));
            memcpy(raw + 9, light->position, 4 * sizeof(GLfloat));
            memcpy(raw + 13, light->attenuation, 3 * sizeof(GLfloat));
            memcpy(raw + 16, light->spotCutoffExponent, 2 * sizeof(GLfloat));
            memcpy(raw + 18, light->spotDirection, 3 * sizeof(GLfloat));
            if ((c->lightRawValid & (1u << i)) && memcmp(c->lightRaw[i], raw, sizeof(raw)) == 0)
                continue;
            memcpy(c->lightRaw[i], raw, sizeof(raw));
            c->lightRawValid |= (uint8_t)(1u << i);
            GLfloat state[29];
            memcpy(state + 0, light->ambient, 4 * sizeof(GLfloat));
            memcpy(state + 4, light->diffuse, 4 * sizeof(GLfloat));
            memcpy(state + 8, light->specular, 4 * sizeof(GLfloat));
            memcpy(state + 12, light->position, 4 * sizeof(GLfloat));
            float half[4] = {light->position[0], light->position[1], light->position[2], 0.0f};
            float length = sqrtf(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
            if (length > 0.0f) {
                float inv = 1.0f / length;
                half[0] *= inv; half[1] *= inv; half[2] *= inv;
            }
            half[2] += 1.0f;
            length = sqrtf(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
            if (length > 0.0f) {
                float inv = 1.0f / length;
                half[0] *= inv; half[1] *= inv; half[2] *= inv;
            }
            memcpy(state + 16, half, 4 * sizeof(GLfloat));
            memcpy(state + 20, light->spotDirection, 3 * sizeof(GLfloat));
            state[23] = light->spotCutoffExponent[1];
            state[24] = light->spotCutoffExponent[0] * (180.0f / 3.14159265358979323846f);
            state[25] = cosf(light->spotCutoffExponent[0]);
            memcpy(state + 26, light->attenuation, 3 * sizeof(GLfloat));
            if ((c->lightValid & (1u << i)) && memcmp(c->lightState[i], state, sizeof(state)) == 0)
                continue;
            memcpy(c->lightState[i], state, sizeof(state));
            c->lightValid |= (uint8_t)(1u << i);
            if (loc[0] >= 0) (++gd_diagUniforms, glUniform4fv(loc[0], 1, state + 0));
            if (loc[1] >= 0) (++gd_diagUniforms, glUniform4fv(loc[1], 1, state + 4));
            if (loc[2] >= 0) (++gd_diagUniforms, glUniform4fv(loc[2], 1, state + 8));
            if (loc[3] >= 0) (++gd_diagUniforms, glUniform4fv(loc[3], 1, state + 12));
            if (loc[4] >= 0) (++gd_diagUniforms, glUniform4fv(loc[4], 1, state + 16));
            if (loc[5] >= 0) (++gd_diagUniforms, glUniform3fv(loc[5], 1, state + 20));
            if (loc[6] >= 0) (++gd_diagUniforms, glUniform1f(loc[6], state[23]));
            if (loc[7] >= 0) (++gd_diagUniforms, glUniform1f(loc[7], state[24]));
            if (loc[8] >= 0) (++gd_diagUniforms, glUniform1f(loc[8], state[25]));
            for (int j = 0; j < 3; j++)
                if (loc[9 + j] >= 0) (++gd_diagUniforms, glUniform1f(loc[9 + j], state[26 + j]));
        }
    }

    if (program->builtinFlags & FLAG_MATERIAL) {
        for (int i = 0; i < 2; i++) {
            GLint* loc = program->location.materials[i];
            bool active = false;
            for (int j = 0; j < 5; j++)
                active |= loc[j] >= 0;
            if (!active) continue;

            GLMaterial* material = &currentRenderer->materials[i];
            GLfloat state[17];
            memcpy(state + 0, material->emission, 4 * sizeof(GLfloat));
            memcpy(state + 4, material->ambient, 4 * sizeof(GLfloat));
            memcpy(state + 8, material->diffuse, 4 * sizeof(GLfloat));
            state[12] = material->specular[0];
            state[13] = material->specular[1];
            state[14] = material->specular[2];
            state[15] = material->specularAlpha;
            state[16] = material->specular[3];
            if ((c->materialValid & (1u << i)) && memcmp(c->materialState[i], state, 17 * sizeof(GLfloat)) == 0)
                continue;
            memcpy(c->materialState[i], state, 17 * sizeof(GLfloat));
            c->materialValid |= (uint8_t)(1u << i);
            if (loc[0] >= 0) (++gd_diagUniforms, glUniform4fv(loc[0], 1, state + 0));
            if (loc[1] >= 0) (++gd_diagUniforms, glUniform4fv(loc[1], 1, state + 4));
            if (loc[2] >= 0) (++gd_diagUniforms, glUniform4fv(loc[2], 1, state + 8));
            if (loc[3] >= 0) (++gd_diagUniforms, glUniform4fv(loc[3], 1, state + 12));
            if (loc[4] >= 0) (++gd_diagUniforms, glUniform1f(loc[4], state[16]));
        }
    }

    if (program->location.fog[0] != -1) {
        const float* fc = currentRenderer->state.fog.color;
        float fd = currentRenderer->state.fog.density;
        float fs = currentRenderer->state.fog.start;
        float fe = currentRenderer->state.fog.end;
        if (!c->hasFog || memcmp(c->fogColor, fc, sizeof(c->fogColor)) != 0 ||
            c->fogD != fd || c->fogS != fs || c->fogE != fe) {
            memcpy(c->fogColor, fc, sizeof(c->fogColor));
            c->fogD = fd;
            c->fogS = fs;
            c->fogE = fe;
            c->hasFog = true;

            (++gd_diagUniforms, glUniform4fv(program->location.fog[0], 1, fc));
            (++gd_diagUniforms, glUniform1f(program->location.fog[1], fd));
            (++gd_diagUniforms, glUniform1f(program->location.fog[2], fs));
            (++gd_diagUniforms, glUniform1f(program->location.fog[3], fe));
            float range = fe - fs;
            float scale = (range != 0.0f) ? (1.0f / range) : 0.0f;
            (++gd_diagUniforms, glUniform1f(program->location.fog[4], scale));
        }
    }
}


void ShaderConverter_updateBoundProgram() {
    uint64_t profile = gd_profile_start(&currentRenderer->profile);
    updateBoundProgramImpl();
    gd_profile_end(&currentRenderer->profile, GD_SETUP, profile, 0);
}

void ShaderConverter_onDestroy(GLClientState* clientState) {
    for (int i = clientState->shaders->size-1; i >= 0; i--) {
        ShaderObject* shader = clientState->shaders->entries[i].value;
        destroyShaderObject(clientState, shader);
        SparseArray_removeAt(clientState->shaders, i);
    }

    for (int i = clientState->programs->size-1; i >= 0; i--) {
        ShaderProgram* program = clientState->programs->entries[i].value;
        destroyShaderProgram(program);
        SparseArray_removeAt(clientState->programs, i);
    }
}
