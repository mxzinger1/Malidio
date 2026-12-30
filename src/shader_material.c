#include "shader_material.h"
#include "shader_converter.h"
#include "gl_renderer.h"
extern unsigned gd_diagUseProgram, gd_diagUniforms, gd_diagUniformResets;

#if DEBUG_MODE
#include "debug_utils.h"
#endif

static void setupMaterial(ShaderMaterial* material, MaterialOptions* options) {
    for (int i = 0; i < VERTEX_ATTRIB_COUNT; i++) material->location.attributes[i] = -1;

    const char* attribNames[] = {"gd_Vertex", "gd_Color", "gd_Normal", "gd_SecondaryColor", "gd_FogCoord"};
    for (int i = 0; i < ARRAY_SIZE(attribNames); i++) {
        material->location.attributes[i] = glGetAttribLocation(material->program, attribNames[i]);
    }

    if (options->transformVertex) {
        material->location.modelViewMatrix = glGetUniformLocation(material->program, "gd_ModelViewMatrix");
        material->location.projectionMatrix = glGetUniformLocation(material->program, "gd_ProjectionMatrix");
    }
    else {
        material->location.modelViewMatrix = -1;
        material->location.projectionMatrix = -1;
    }

    if (options->numTextures >= 1) {
        char uniformName[32];
        material->location.textureMatrix = glGetUniformLocation(material->program, "gd_TextureMatrix");

        const char* texEnvStructNames[] = {"mode", "color", "combineRGBA", "rgbaScale", "sourceRGBA", "operandRGBA", "lodBias", "sourceRGBA2", "operandRGBA2"};
        for (int i = 0; i < MAX_TEXTURES; i++) {
            material->location.texture[i] = -1;
            for (int j = 0; j < ARRAY_SIZE(texEnvStructNames); j++) material->location.texEnv[i][j] = -1;
        }

        for (int i = 0; i < MAX_TEXTURES; i++) {
            sprintf(uniformName, "gd_Texture%d", i);
            material->location.texture[i] = glGetUniformLocation(material->program, uniformName);

            for (int j = 0; j < ARRAY_SIZE(texEnvStructNames); j++) {
                sprintf(uniformName, "gd_TexEnv%d.%s", i, texEnvStructNames[j]);
                material->location.texEnv[i][j] = glGetUniformLocation(material->program, uniformName);
            }
        }

        for (int i = TEXCOORD_ARRAY_INDEX, j = 0; j < MAX_TEXTURES; j++, i++) {
            char attribName[32];
            sprintf(attribName, "gd_MultiTexCoord%d", j);
            material->location.attributes[i] = glGetAttribLocation(material->program, attribName);
        }
    }

    for (int i = GENERIC_VERTEX_ARRAY_INDEX, j = 0; j < MAX_GENERIC_VERTEX_ATTRIBS; j++, i++) {
        char attribName[32];
        sprintf(attribName, "gd_GenericAttrib%d", i);
        material->location.attributes[i] = glGetAttribLocation(material->program, attribName);
    }

    if (options->alphaTest) {
        material->location.alphaTest = glGetUniformLocation(material->program, "gd_AlphaTest");
    }

    if (options->fog) ShaderMaterial_getFogUniformLocations(material->program, material->location.fog);
    ShaderMaterial_getPointUniformLocations(material->program, material->location.point);

    if(options->texgen) {
        char name[64];
        material->location.texgenNormal=glGetUniformLocation(material->program,"gd_GenNormal");
        for(unsigned i=0;i<MAX_TEXTURES;i++) {
            snprintf(name,sizeof(name),"gd_GenMode[%u]",i);material->location.texgenMode[i]=glGetUniformLocation(material->program,name);
            snprintf(name,sizeof(name),"gd_GenObject[%u]",i);material->location.texgenObject[i]=glGetUniformLocation(material->program,name);
            snprintf(name,sizeof(name),"gd_GenEye[%u]",i);material->location.texgenEye[i]=glGetUniformLocation(material->program,name);
        }
    }
    if (options->lighting) {
        char uniformName[32] = {0};
        const char* lightStructNames[] = {"ambient", "diffuse", "specular", "position", "attenuation", "spotCutoffExponent", "spotDirection"};
        for (int i = 0; i < MAX_LIGHTS; i++) {
            for (int j = 0; j < ARRAY_SIZE(lightStructNames); j++) {
                sprintf(uniformName, "lights[%d].%s", i, lightStructNames[j]);
                material->location.lights[i][j] = glGetUniformLocation(material->program, uniformName);
            }
        }
        material->location.numLights = glGetUniformLocation(material->program, "numLights");
        material->location.lightModelAmbient = glGetUniformLocation(material->program, "gd_LightModelAmbient");
        material->location.colorMaterial = glGetUniformLocation(material->program, "gd_ColorMaterial");
        material->location.twoSide = glGetUniformLocation(material->program, "gd_TwoSide");

        const char* materialStructNames[] = {"ambient", "diffuse", "specular", "emission", "alpha"};
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < ARRAY_SIZE(materialStructNames); j++) {
                sprintf(uniformName, "materials[%d].%s", i, materialStructNames[j]);
                material->location.materials[i][j] = glGetUniformLocation(material->program, uniformName);
            }
        }
    }
}

static const char* getVertexShaderHead() {
    return
        "#version 320 es\n"

        "#define GD_MAX_LIGHTS 0\n"
        "#define GD_USE_TEXTURE 0\n"
        "#define GD_FOG 0\n"
        "#define GD_FOG_COORD 0\n"
        "#define GD_COLOR_SUM 0\n"
        "#define GD_TRANSFORM_VERTEX 0\n"
        "#define GD_TEXGEN 0\n"

    "#if GD_TRANSFORM_VERTEX\n"
        "uniform mat4 gd_ProjectionMatrix;\n"
        "uniform mat4 gd_ModelViewMatrix;\n"
    "#endif\n"

    "#if GD_MAX_LIGHTS > 0\n"
        "struct Light {\n"
            "vec3 ambient;\n"
            "vec3 diffuse;\n"
            "vec3 specular;\n"
            "vec4 position;\n"
            "vec3 attenuation;\n"
            "vec2 spotCutoffExponent;\n"
            "vec3 spotDirection;\n"
        "};\n"

        "struct Material {\n"
            "vec3 ambient;\n"
            "vec3 diffuse;\n"
            "vec4 specular;\n"
            "vec3 emission;\n"
            "float alpha;\n"
        "};\n"

        "uniform Light lights[GD_MAX_LIGHTS];\n"
        "uniform int numLights;\n"
        "uniform vec3 gd_LightModelAmbient;\n"
        "uniform Material materials[2];\n"
        // GL_COLOR_MATERIAL per face: 1.0 = the vertex color replaces ambient/diffuse/specular/emission
        "uniform vec4 gd_ColorMaterial[2];\n"
        "uniform float gd_TwoSide;\n"
        "out vec4 gd_BackColor;\n"

        // attenuation only applies to positional lights
        "float getLightAttenuation(Light light, vec3 viewPosition) {\n"
            "if (light.position.w == 0.0) return 1.0;\n"
            "float distance = length(light.position.xyz - viewPosition);\n"
            "return 1.0 / (light.attenuation.x + light.attenuation.y * distance + light.attenuation.z * (distance * distance));\n"
        "}\n"

        // a cutoff below 180 degrees makes a spot light, also with an exponent of 0
        "float computeSpotIntensity(Light light, vec3 lightDirection) {\n"
            "if (light.position.w == 0.0 || light.spotCutoffExponent.x >= 3.14) return 1.0;\n"
            "float angleCos = dot(-light.spotDirection, lightDirection);\n"
            "float spotCutoff = cos(light.spotCutoffExponent.x);\n"
            "return angleCos >= spotCutoff ? pow(max(angleCos, 0.0), light.spotCutoffExponent.y) : 0.0;\n"
        "}\n"

        "vec3 getLightDirection(Light light, vec3 viewPosition) {\n"
            "return light.position.w != 0.0 ? normalize(light.position.xyz - viewPosition) : light.position.xyz;\n"
        "}\n"
    "#endif\n"

        SHADER_CHUNK_POINT

        "float getPointSizeAttenuation(gd_PointParameters point, vec3 viewPosition) {\n"
            "float distance = length(viewPosition);\n"
            "return inversesqrt(point.distanceConstantAttenuation + point.distanceLinearAttenuation * distance + point.distanceQuadraticAttenuation * (distance * distance));\n"
        "}\n"

        "in vec4 gd_Vertex;\n"
        "in vec4 gd_Color;\n"
        "in vec3 gd_Normal;\n"
        "in vec4 gd_MultiTexCoord;\n"

    "#if GD_TEXGEN\n"
        "uniform ivec4 gd_GenMode[8];uniform mat4 gd_GenObject[8];uniform mat4 gd_GenEye[8];uniform mat3 gd_GenNormal;\n"
        "vec4 gd_generate(vec4 tc,vec4 vertex,int unit){\n"
        "vec4 eye=gd_ModelViewMatrix*vertex;vec3 n=normalize(gd_GenNormal*gd_Normal);\n"
        "vec3 r=reflect(normalize(eye.xyz),n);float m=2.0*length(r+vec3(0,0,1));\n"
        "for(int c=0;c<4;c++){int mode=gd_GenMode[unit][c];\n"
        "if(mode==9217)tc[c]=dot(vertex,gd_GenObject[unit][c]);\n"
        "else if(mode==9216)tc[c]=dot(eye,gd_GenEye[unit][c]);\n"
        "else if(mode==9218)tc[c]=m>0.0?r[c]/m+0.5:0.5;\n"
        "else if(mode==34065)tc[c]=n[c];else if(mode==34066)tc[c]=r[c];}return tc;}\n"
    "#endif\n"
        "out vec4 gd_FrontColor;\n"
    "#if GD_COLOR_SUM\n"
        "in vec4 gd_SecondaryColor;\n"
        "out vec3 gd_SecondaryVarying;\n"
    "#endif\n"

    "#if GD_USE_TEXTURE\n"
        "uniform mat4 gd_TextureMatrix;\n"
        "out vec4 gd_TexCoord;\n"
    "#endif\n"

    "#if GD_FOG\n"
        "#if GD_FOG_COORD\n"
            "in float gd_FogCoord;\n"
        "#endif\n"
        "out float gd_FogFragCoord;\n"
    "#endif\n"
    ;
}

static const char* getVertexShaderBody() {
    return
    "#if GD_MAX_LIGHTS > 0\n"
        // per-vertex lighting of one face as in GL: the result replaces the vertex color, which only
        // contributes through GL_COLOR_MATERIAL; the alpha is the one of the diffuse material color
        "vec4 computeLighting(vec3 n, int face, vec3 viewPosition) {\n"
            "vec4 cm = gd_ColorMaterial[face];\n"
            "vec3 mAmbient = mix(materials[face].ambient, gd_Color.rgb, cm.x);\n"
            "vec3 mDiffuse = mix(materials[face].diffuse, gd_Color.rgb, cm.y);\n"
            "float mAlpha = mix(materials[face].alpha, gd_Color.a, cm.y);\n"
            "vec3 mSpecular = mix(materials[face].specular.rgb, gd_Color.rgb, cm.z);\n"
            "vec3 lit = mix(materials[face].emission, gd_Color.rgb, cm.w) + gd_LightModelAmbient * mAmbient;\n"
            "vec3 viewDirection = normalize(-viewPosition);\n"
            "float shininess = materials[face].specular.w;\n"
            "for (int i = 0; i < numLights; i++) {\n"
                "vec3 lightDirection = getLightDirection(lights[i], viewPosition);\n"
                "float factor = computeSpotIntensity(lights[i], lightDirection) * getLightAttenuation(lights[i], viewPosition);\n"
                "float NdotL = max(dot(n, lightDirection), 0.0);\n"
                "vec3 contribution = lights[i].ambient * mAmbient + NdotL * lights[i].diffuse * mDiffuse;\n"
                "if (NdotL > 0.0) {\n"
                    "vec3 halfVector = normalize(lightDirection + viewDirection);\n"
                    "contribution += pow(max(dot(n, halfVector), 0.0001), shininess) * lights[i].specular * mSpecular;\n"
                "}\n"
                "lit += factor * contribution;\n"
            "}\n"
            "return vec4(clamp(lit, 0.0, 1.0), mAlpha);\n"
        "}\n"
    "#endif\n"

        "void main() {\n"
            "gd_FrontColor = gd_Color;\n"

        "#if GD_USE_TEXTURE\n"
            "gd_TexCoord = gd_TextureMatrix * gd_MultiTexCoord;\n"
        "#endif\n"

        "#if GD_TRANSFORM_VERTEX\n"
            "vec4 position = gd_ModelViewMatrix * gd_Vertex;\n"
        "#else\n"
            "vec4 position = gd_Vertex;\n"
        "#endif\n"

        // with GL_LIGHT_MODEL_TWO_SIDE the back face is lit as well, and the fragment shader picks
        // the color by the orientation of the primitive like GL does
        "#if GD_MAX_LIGHTS > 0\n"
            "vec3 mvNormal = normalize(vec3(gd_ModelViewMatrix * vec4(gd_Normal, 0.0)));\n"
            "gd_FrontColor = computeLighting(mvNormal, 0, position.xyz);\n"
            "gd_BackColor = gd_TwoSide > 0.5 ? computeLighting(-mvNormal, 1, position.xyz) : gd_FrontColor;\n"
        "#endif\n"

        "#if GD_COLOR_SUM\n"
            "gd_SecondaryVarying = clamp(gd_SecondaryColor.rgb, 0.0, 1.0);\n"
        "#endif\n"
        "#if GD_FOG\n"
            "#if GD_FOG_COORD\n"
                "gd_FogFragCoord = abs(gd_FogCoord);\n"
            "#else\n"
                "gd_FogFragCoord = abs(position.z);\n"
            "#endif\n"
        "#endif\n"

        "#if GD_TRANSFORM_VERTEX\n"
            "gl_Position = gd_ProjectionMatrix * position;\n"
        "#else\n"
            "gl_Position = position;\n"
        "#endif\n"

            "if (gd_Point.size > 0.0) gl_PointSize = clamp(gd_Point.size * getPointSizeAttenuation(gd_Point, position.xyz), gd_Point.sizeMin, gd_Point.sizeMax);\n"
        "}\n"
    ;
}

static const char* getFragmentShaderHead() {
    return
        "#version 320 es\n"
        "precision highp float;\n"
        "precision highp int;\n"

        "#define GD_MAX_LIGHTS 0\n"
        "#define GD_USE_TEXTURE 0\n"
        "#define GD_ALPHA_TEST 0\n"
        "#define GD_FOG 0\n"
        "#define GD_FOG_COORD 0\n"
        "#define GD_COLOR_SUM 0\n"
        "#define GD_POINT_SPRITE 0\n"

    SHADER_CHUNK_ALPHA_TEST

        "in vec4 gd_FrontColor;\n"
    "#if GD_COLOR_SUM\n"
        "in vec3 gd_SecondaryVarying;\n"
    "#endif\n"
    "#if GD_MAX_LIGHTS > 0\n"
        "in vec4 gd_BackColor;\n"
    "#endif\n"

    "#if GD_USE_TEXTURE\n"
        "struct gd_TexEnvParameters {\n"
            "int mode;\n"
            "vec4 color;\n"
            "ivec2 combineRGBA;\n"
            "vec2 rgbaScale;\n"
            "ivec4 sourceRGBA;\n"
            "ivec4 operandRGBA;\n"
            "ivec2 sourceRGBA2;\n"
            "ivec2 operandRGBA2;\n"
            "float lodBias;\n"
        "};\n"

        "uniform sampler2D gd_Texture;\n"
        "uniform gd_TexEnvParameters gd_TexEnv;\n"
        "in vec4 gd_TexCoord;\n"

        "vec4 getTexEnvCombineSource(ivec2 mode, vec4 textureColor, vec4 fragColor, vec4 texEnvColor) {\n"
            "vec4 result = vec4(1.0);\n"
            "if (mode.x == " TEXENV_COMBINE_PREVIOUS ") result.rgb = fragColor.rgb;\n"
            "else if (mode.x == " TEXENV_COMBINE_TEXTURE ") result.rgb = textureColor.rgb;\n"
            "else if (mode.x == " TEXENV_COMBINE_CONSTANT ") result.rgb = texEnvColor.rgb;\n"
            "else if (mode.x == " TEXENV_COMBINE_PRIMARY_COLOR ") result.rgb = gd_FrontColor.rgb;\n"
            "if (mode.y == " TEXENV_COMBINE_PREVIOUS ") result.a = fragColor.a;\n"
            "else if (mode.y == " TEXENV_COMBINE_TEXTURE ") result.a = textureColor.a;\n"
            "else if (mode.y == " TEXENV_COMBINE_CONSTANT ") result.a = texEnvColor.a;\n"
            "else if (mode.y == " TEXENV_COMBINE_PRIMARY_COLOR ") result.a = gd_FrontColor.a;\n"
            "return result;\n"
        "}\n"

        "vec4 getTexEnvCombineOperand(ivec2 mode, vec4 source) {\n"
            "vec4 result = vec4(1.0);\n"
            "if (mode.x == " TEXENV_COMBINE_SRC_COLOR ") result.rgb = source.rgb;\n"
            "else if (mode.x == " TEXENV_COMBINE_ONE_MINUS_SRC_COLOR ") result.rgb = 1.0 - source.rgb;\n"
            "else if (mode.x == " TEXENV_COMBINE_SRC_ALPHA ") result.rgb = vec3(source.a);\n"
            "else if (mode.x == " TEXENV_COMBINE_ONE_MINUS_SRC_ALPHA ") result.rgb = vec3(1.0 - source.a);\n"
            "if (mode.y == " TEXENV_COMBINE_SRC_ALPHA ") result.a = source.a;\n"
            "else if (mode.y == " TEXENV_COMBINE_ONE_MINUS_SRC_ALPHA ") result.a = 1.0 - source.a;\n"
            "return result;\n"
        "}\n"

        "vec4 applyTexEnv(vec4 textureColor, gd_TexEnvParameters texEnv, vec4 fragColor) {\n"
            "int modeRGB = texEnv.mode;\n"
            "int modeAlpha = " TEXENV_MODE_MODULATE ";\n"
            "vec4 operand0 = textureColor;\n"
            "vec4 operand1 = fragColor;\n"
            "vec4 operand2 = textureColor;\n"

            "if (texEnv.mode == " TEXENV_MODE_COMBINE ") {\n"
                "modeRGB = texEnv.combineRGBA.x;\n"
                "modeAlpha = texEnv.combineRGBA.y;\n"
                "vec4 source0 = getTexEnvCombineSource(texEnv.sourceRGBA.xz, textureColor, fragColor, texEnv.color);\n"
                "vec4 source1 = getTexEnvCombineSource(texEnv.sourceRGBA.yw, textureColor, fragColor, texEnv.color);\n"
                "vec4 source2 = getTexEnvCombineSource(texEnv.sourceRGBA2, textureColor, fragColor, texEnv.color);\n"
                "operand0 = getTexEnvCombineOperand(texEnv.operandRGBA.xz, source0);\n"
                "operand1 = getTexEnvCombineOperand(texEnv.operandRGBA.yw, source1);\n"
                "operand2 = getTexEnvCombineOperand(texEnv.operandRGBA2, source2);\n"
            "}\n"
            "else if (texEnv.mode == " TEXENV_MODE_REPLACE ") {\n"
                "modeAlpha = " TEXENV_MODE_REPLACE ";\n"
            "}\n"
            "else if (texEnv.mode == " TEXENV_MODE_DECAL ") {\n"
                "operand0.a = fragColor.a;\n"
                "modeAlpha = " TEXENV_MODE_REPLACE ";\n"
            "}\n"

            "if (modeRGB == " TEXENV_MODE_MODULATE ")\n"
                "operand0.rgb *= operand1.rgb;\n"
            "else if (modeRGB == " TEXENV_MODE_DECAL ")\n"
                "operand0.rgb = operand1.rgb * (1.0 - operand0.a) + operand0.rgb * operand0.a;\n"
            "else if (modeRGB == " TEXENV_MODE_INTERPOLATE ")\n"
                "operand0.rgb = texEnv.mode == " TEXENV_MODE_COMBINE " ? operand0.rgb * operand2.rgb + operand1.rgb * (1.0 - operand2.rgb) : operand1.rgb * (1.0 - operand0.rgb) + texEnv.color.rgb * operand0.rgb;\n"
            "else if (modeRGB == " TEXENV_MODE_ADD ")\n"
                "operand0.rgb += operand1.rgb;\n"
            "else if (modeRGB == " TEXENV_MODE_ADD_SIGNED ")\n"
                "operand0.rgb = operand0.rgb + operand1.rgb - 0.5;\n"
            "else if (modeRGB == " TEXENV_MODE_SUBTRACT ")\n"
                "operand0.rgb -= operand1.rgb;\n"
            "else if (modeRGB == " TEXENV_MODE_DOT3_RGB ") {\n"
                "operand0.rgb = vec3(4.0*((operand0.r - 0.5)*(operand1.r - 0.5)+(operand0.g - 0.5)*(operand1.g - 0.5)+(operand0.b - 0.5)*(operand1.b - 0.5)));\n"

            "}\n"
            "else if (modeRGB == " TEXENV_MODE_DOT3_RGBA ") {\n"
                "operand0.rgba = vec4(4.0*((operand0.r - 0.5)*(operand1.r - 0.5)+(operand0.g - 0.5)*(operand1.g - 0.5)+(operand0.b - 0.5)*(operand1.b - 0.5)));\n"
                "modeAlpha = " TEXENV_MODE_REPLACE ";\n"
            "}\n"

            "if (modeAlpha == " TEXENV_MODE_MODULATE ")\n"
                "operand0.a *= operand1.a;\n"
            "else if (modeAlpha == " TEXENV_MODE_DECAL ")\n"
                "operand0.a = operand1.a * (1.0 - operand0.a) + operand0.a * operand0.a;\n"
            "else if (modeAlpha == " TEXENV_MODE_INTERPOLATE ")\n"
                "operand0.a = texEnv.mode == " TEXENV_MODE_COMBINE " ? operand0.a * operand2.a + operand1.a * (1.0 - operand2.a) : operand1.a * (1.0 - operand0.a) + texEnv.color.a * operand0.a;\n"
            "else if (modeAlpha == " TEXENV_MODE_ADD ")\n"
                "operand0.a += operand1.a;\n"
            "else if (modeAlpha == " TEXENV_MODE_ADD_SIGNED ")\n"
                "operand0.a = operand0.a + operand1.a - 0.5;\n"
            "else if (modeAlpha == " TEXENV_MODE_SUBTRACT ")\n"
                "operand0.a -= operand1.a;\n"

            "operand0.rgb *= texEnv.rgbaScale.x;\n"
            "operand0.a *= texEnv.rgbaScale.y;\n"
            "return operand0;\n"
        "}\n"
    "#endif\n"

    "#if GD_FOG\n"
        SHADER_CHUNK_FOG

        "in float gd_FogFragCoord;\n"

        "vec3 applyFog(gd_FogParameters fog, vec3 fragColor, float fogFragCoord) {\n"
            "float fogFactor = 0.0;\n"
            "int fogMode = int(fog.scale);\n"

            "if (fogMode == " FOG_MODE_LINEAR ") {\n"
                "fogFactor = fog.start == fog.end ? step(fog.end, fogFragCoord) : clamp((fogFragCoord - fog.start) / (fog.end - fog.start), 0.0, 1.0);\n"
            "}\n"
            "else if (fogMode == " FOG_MODE_EXP ") {\n"
                "fogFactor = 1.0 - clamp(exp(-fog.density * fogFragCoord), 0.0, 1.0);\n"
            "}\n"
            "else if (fogMode == " FOG_MODE_EXP2 ") {\n"
                "const float LOG2 = 1.442695;\n"
                "fogFactor = 1.0 - clamp(exp2(-fog.density * fog.density * fogFragCoord * fogFragCoord * LOG2), 0.0, 1.0);\n"
            "}\n"

            "return mix(fragColor, fog.color.rgb, fogFactor);\n"
        "}\n"
    "#endif\n"

    "#if GD_POINT_SPRITE\n"
        "uniform sampler2D gd_PointSprite;\n"

        SHADER_CHUNK_POINT
    "#endif\n"

        "out vec4 gd_FragColor;\n"
    ;
}

static const char* getFragmentShaderBody() {
    return
        "void main() {\n"

        "#if GD_MAX_LIGHTS > 0\n"
            "vec4 finalColor = gl_FrontFacing ? gd_FrontColor : gd_BackColor;\n"
        "#else\n"
            "vec4 finalColor = gd_FrontColor;\n"
        "#endif\n"

        "#if GD_POINT_SPRITE\n"
            "if (gd_Point.size > 0.0) {\n"
                "finalColor *= texture(gd_PointSprite, gl_PointCoord);\n"
                "if (finalColor.a <= 0.1) discard;\n"
            "}\n"
        "#endif\n"

        "#if GD_USE_TEXTURE\n"
            "finalColor = applyTexEnv(gd_Texture, gd_TexCoord, gd_TexEnv, finalColor);\n"
        "#endif\n"

        "#if GD_COLOR_SUM\n"
            "finalColor.rgb = clamp(finalColor.rgb + gd_SecondaryVarying, 0.0, 1.0);\n"
        "#endif\n"
        "#if GD_FOG\n"
            "finalColor.rgb = applyFog(gd_Fog, finalColor.rgb, gd_FogFragCoord);\n"
        "#endif\n"

        "#if GD_ALPHA_TEST\n"
            "applyAlphaTest(finalColor.a);\n"
        "#endif\n"

            "gd_FragColor = finalColor;\n"
        "}\n"
    ;
}

static void specialize_texture_stage(ArrayBuffer* code,unsigned unit,uint8_t variant,bool cube) {
    if(!variant)return;
    char sample[192];
    if(cube)snprintf(sample,sizeof(sample),"texture(gd_Texture%u,gd_TexCoord%u.xyz,gd_TexEnv%u.lodBias)",unit,unit,unit);
    else snprintf(sample,sizeof(sample),"texture(gd_Texture%u,gd_TexCoord%u.xy/gd_TexCoord%u.w,gd_TexEnv%u.lodBias)",unit,unit,unit,unit);
    if(variant==1){
        ArrayBuffer_putString(code,"finalColor = gd_TexEnv%d.mode != 0 ? applyTexEnv(%s, gd_TexEnv%d, finalColor) : finalColor;\n",unit,sample,unit);
        return;
    }
    ArrayBuffer_putString(code,"{ vec4 texel=%s;\n",sample);
    const char* expressions[]={"","","finalColor.rgb*=texel.rgb;","finalColor*=texel;",
        "finalColor.rgb=texel.rgb;","finalColor=texel;",
        "finalColor.rgb=clamp(finalColor.rgb+texel.rgb,0.0,1.0);",
        "finalColor=vec4(clamp(finalColor.rgb+texel.rgb,0.0,1.0),finalColor.a*texel.a);",
        "finalColor.rgb=mix(finalColor.rgb,texel.rgb,texel.a);",
        "finalColor.a*=texel.a;","finalColor.a=texel.a;"};
    ArrayBuffer_putString(code,"%s }\n",expressions[variant]);
}
static char* defineShaderOptions(GLenum type, char* source, MaterialOptions* options) {
    int maxLights = options->lighting ? MAX_LIGHTS : 0;

    bool useTexture = options->numTextures >= 1;
    if (useTexture) {
        if (type == GL_VERTEX_SHADER) {
            ArrayBuffer replaces[3] = {0};
            for (int i = 0; i < options->numTextures; i++) {
                ArrayBuffer_putString(&replaces[0], "in vec4 gd_MultiTexCoord%d;\n", i);
                ArrayBuffer_putString(&replaces[1], "out vec4 gd_TexCoord%d;\n", i);
                if(options->texgen)
                    ArrayBuffer_putString(&replaces[2], "gd_TexCoord%d = gd_TextureMatrix * gd_generate(gd_MultiTexCoord%d,gd_Vertex,%d);\n", i, i,i);
                else ArrayBuffer_putString(&replaces[2], "gd_TexCoord%d = gd_TextureMatrix * gd_MultiTexCoord%d;\n", i, i);
            }

            char* searches[] = {
                "in vec4 gd_MultiTexCoord;",
                "out vec4 gd_TexCoord;",
                "gd_TexCoord = gd_TextureMatrix * gd_MultiTexCoord;"
            };
            char* oldSource = NULL;
            for (int i = 0; i < ARRAY_SIZE(replaces); i++) {
                ArrayBuffer_put(&replaces[i], '\0');
                source = str_replace(searches[i], replaces[i].buffer, oldSource = source);
                free(oldSource);
                ArrayBuffer_free(&replaces[i]);
            }
        }
        else if (type == GL_FRAGMENT_SHADER) {
            ArrayBuffer replaces[4] = {0};
            for (int i = 0; i < options->numTextures; i++) {
                if (options->fragmentProgram) {
                    char* samplerType;
                    switch (options->fragmentProgram->samplerTypes[i]) {
                        case 3:
                            samplerType = "sampler3D";
                            break;
                        case 4:
                            samplerType = "samplerCube";
                            break;
                        default:
                            samplerType = "sampler2D";
                            break;
                    }
                    ArrayBuffer_putString(&replaces[0], "uniform %s gd_Texture%d;\n", samplerType, i);
                }
                else ArrayBuffer_putString(&replaces[0], "uniform %s gd_Texture%d;\n", (options->cubeMask&(1u<<i))?"samplerCube":"sampler2D",i);
                ArrayBuffer_putString(&replaces[1], "uniform gd_TexEnvParameters gd_TexEnv%d;\n", i);
                ArrayBuffer_putString(&replaces[2], "in vec4 gd_TexCoord%d;\n", i);

                specialize_texture_stage(&replaces[3],i,options->fragmentProgram?1:options->texEnvVariant[i],!!(options->cubeMask&(1u<<i)));
            }

            char* searches[] = {
                "uniform sampler2D gd_Texture;",
                "uniform gd_TexEnvParameters gd_TexEnv;",
                "in vec4 gd_TexCoord;",
                "finalColor = applyTexEnv(gd_Texture, gd_TexCoord, gd_TexEnv, finalColor);"
            };
            char* oldSource = NULL;
            for (int i = 0; i < ARRAY_SIZE(replaces); i++) {
                ArrayBuffer_put(&replaces[i], '\0');
                source = str_replace(searches[i], replaces[i].buffer, oldSource = source);
                free(oldSource);
                ArrayBuffer_free(&replaces[i]);
            }
        }
    }

    FOREACH_LINE(source, strlen(source)+1,
         if (cstartswith("#define GD_MAX_LIGHTS", line)) {
             line[lineLen-1] = INT2CHR(maxLights);
         }
         else if (cstartswith("#define GD_USE_TEXTURE", line)) {
             line[lineLen-1] = INT2CHR(useTexture);
         }
         else if (cstartswith("#define GD_ALPHA_TEST", line)) {
             line[lineLen-1] = INT2CHR(options->alphaTest);
         }
         else if (cstartswith("#define GD_FOG_COORD", line)) {
             line[lineLen-1] = INT2CHR(options->explicitFogCoord);
         }
         else if (cstartswith("#define GD_COLOR_SUM", line)) {
             line[lineLen-1] = INT2CHR(options->colorSum);
         }
         else if (cstartswith("#define GD_FOG", line)) {
             line[lineLen-1] = INT2CHR(options->fog);
         }
         else if (cstartswith("#define GD_POINT_SPRITE", line)) {
             line[lineLen-1] = INT2CHR(options->pointSprite);
         }
         else if (cstartswith("#define GD_TEXGEN", line)) {line[lineLen-1]=INT2CHR(options->texgen);}
         else if (cstartswith("#define GD_TRANSFORM_VERTEX", line)) {
             line[lineLen-1] = INT2CHR(options->transformVertex);
         }
    );

    return source;
}

ShaderMaterial* ShaderMaterial_create(MaterialOptions* options) {
    ShaderMaterial* material = calloc(1, sizeof(ShaderMaterial));
    if (!material) return NULL;
    GLuint vertexShaderId=0,fragmentShaderId=0,program=0;

    char* vertexShader = strjoin('\n', 2, getVertexShaderHead(), options->vertexProgram ? options->vertexProgram->shaderCode : getVertexShaderBody());
    char* fragmentShader = strjoin('\n', 2, getFragmentShaderHead(), options->fragmentProgram ? options->fragmentProgram->shaderCode : getFragmentShaderBody());

    vertexShader = defineShaderOptions(GL_VERTEX_SHADER, vertexShader, options);
    fragmentShader = defineShaderOptions(GL_FRAGMENT_SHADER, fragmentShader, options);

    vertexShaderId = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderId, 1, (const GLchar* const*) &vertexShader, NULL);
    uint64_t profile=gd_profile_start(&currentRenderer->profile);
    glCompileShader(vertexShaderId);
    gd_profile_end(&currentRenderer->profile,GD_COMPILE,profile,strlen(vertexShader));
    GLint success;

#if IS_DEBUG_ENABLED(DEBUG_MODE_SHADER_INFO)
    if (options->vertexProgram) printASMSource(options->vertexProgram->id, options->vertexProgram->asmSource);
    printShaderLines(GL_VERTEX_SHADER, vertexShaderId, generateMaterialHash(options), vertexShader, strlen(vertexShader));
#endif

    glGetShaderiv(vertexShaderId, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetShaderInfoLog(vertexShaderId, 512, NULL, infoLog);
        println("gladio: could not compile vertex shader\n%s\n", infoLog);
        goto fail;
    }

    fragmentShaderId = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderId, 1, (const GLchar* const*)&fragmentShader, NULL);
    profile=gd_profile_start(&currentRenderer->profile);
    glCompileShader(fragmentShaderId);
    gd_profile_end(&currentRenderer->profile,GD_COMPILE,profile,strlen(fragmentShader));

#if IS_DEBUG_ENABLED(DEBUG_MODE_SHADER_INFO)
    if (options->fragmentProgram) printASMSource(options->fragmentProgram->id, options->fragmentProgram->asmSource);
    printShaderLines(GL_FRAGMENT_SHADER, fragmentShaderId, generateMaterialHash(options), fragmentShader, strlen(fragmentShader));
#endif

    glGetShaderiv(fragmentShaderId, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetShaderInfoLog(fragmentShaderId, 512, NULL, infoLog);
        println("gladio: could not compile fragment shader\n%s\n", infoLog);
        goto fail;
    }

    program = glCreateProgram();
    glAttachShader(program, vertexShaderId);
    glAttachShader(program, fragmentShaderId);
    profile=gd_profile_start(&currentRenderer->profile);
    glLinkProgram(program);
    gd_profile_end(&currentRenderer->profile,GD_LINK,profile,0);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        println("gladio: could not link program %d\n%s\n", program, infoLog);
        goto fail;
    }

    glDeleteShader(vertexShaderId);
    glDeleteShader(fragmentShaderId);

    free(vertexShader);
    free(fragmentShader);

    material->program = program;
    material->key=*options;
    setupMaterial(material, options);

    return material;
fail:
    if(program)glDeleteProgram(program);
    if(vertexShaderId)glDeleteShader(vertexShaderId);
    if(fragmentShaderId)glDeleteShader(fragmentShaderId);
    free(vertexShader);free(fragmentShader);free(material);return NULL;
}

void ShaderMaterial_destroy(ShaderMaterial* material) {
    if (!material) return;
    glDeleteProgram(material->program);
    free(material);
}

static void setLightUniforms(GLRenderer* renderer, ShaderMaterial* material) {
    bool changed = !material->lightValid;
    int numLights = 0;
    for (int i = 0; i < MAX_LIGHTS; i++) {
        GLLight* light = &renderer->lights[i];
        if (material->lightState[i].enabled != light->enabled) {
            changed = true;
            material->lightState[i].enabled = light->enabled;
        }
        if (light->enabled) {
            if (memcmp(material->lightState[i].ambient, light->ambient, 3 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].diffuse, light->diffuse, 3 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].specular, light->specular, 3 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].position, light->position, 4 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].attenuation, light->attenuation, 3 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].spotCutoffExponent, light->spotCutoffExponent, 2 * sizeof(float)) != 0 ||
                memcmp(material->lightState[i].spotDirection, light->spotDirection, 3 * sizeof(float)) != 0) {
                changed = true;
                memcpy(material->lightState[i].ambient, light->ambient, 3 * sizeof(float));
                memcpy(material->lightState[i].diffuse, light->diffuse, 3 * sizeof(float));
                memcpy(material->lightState[i].specular, light->specular, 3 * sizeof(float));
                memcpy(material->lightState[i].position, light->position, 4 * sizeof(float));
                memcpy(material->lightState[i].attenuation, light->attenuation, 3 * sizeof(float));
                memcpy(material->lightState[i].spotCutoffExponent, light->spotCutoffExponent, 2 * sizeof(float));
                memcpy(material->lightState[i].spotDirection, light->spotDirection, 3 * sizeof(float));
            }
            numLights++;
        }
    }
    if (memcmp(material->lightModelAmbientState, renderer->state.lightModelAmbient, 3 * sizeof(float)) != 0) {
        changed = true;
        memcpy(material->lightModelAmbientState, renderer->state.lightModelAmbient, 3 * sizeof(float));
    }
    if (material->cmEnabledState != renderer->state.colorMaterial.enabled ||
        material->cmFaceState != renderer->state.colorMaterial.face ||
        material->cmModeState != renderer->state.colorMaterial.mode) {
        changed = true;
        material->cmEnabledState = renderer->state.colorMaterial.enabled;
        material->cmFaceState = renderer->state.colorMaterial.face;
        material->cmModeState = renderer->state.colorMaterial.mode;
    }
    if (material->twoSideState != renderer->state.lightModelTwoSide) {
        changed = true;
        material->twoSideState = renderer->state.lightModelTwoSide;
    }
    if (!changed) return;
    material->lightValid = true;

    int j = 0;
    for (int i = 0; i < MAX_LIGHTS; i++) {
        GLLight* light = &renderer->lights[i];
        if (light->enabled) {
            glUniform3fv(material->location.lights[j][0], 1, (const GLfloat*)light->ambient);
            glUniform3fv(material->location.lights[j][1], 1, (const GLfloat*)light->diffuse);
            glUniform3fv(material->location.lights[j][2], 1, (const GLfloat*)light->specular);
            glUniform4fv(material->location.lights[j][3], 1, (const GLfloat*)light->position);
            glUniform3fv(material->location.lights[j][4], 1, (const GLfloat*)light->attenuation);
            glUniform2fv(material->location.lights[j][5], 1, (const GLfloat*)light->spotCutoffExponent);
            glUniform3fv(material->location.lights[j][6], 1, (const GLfloat*)light->spotDirection);
            j++;
        }
    }
    glUniform1i(material->location.numLights, numLights);
    glUniform3fv(material->location.lightModelAmbient, 1, renderer->state.lightModelAmbient);

    // GL_COLOR_MATERIAL: which material colors of each face follow the vertex color
    float colorMaterial[8] = {0};
    if (renderer->state.colorMaterial.enabled) {
        GLenum face = renderer->state.colorMaterial.face;
        GLenum mode = renderer->state.colorMaterial.mode;
        for (int i = 0; i < 2; i++) {
            if ((i == 0 && face == GL_BACK) || (i == 1 && face == GL_FRONT)) continue;
            colorMaterial[i * 4 + 0] = mode == GL_AMBIENT || mode == GL_AMBIENT_AND_DIFFUSE ? 1.0f : 0.0f;
            colorMaterial[i * 4 + 1] = mode == GL_DIFFUSE || mode == GL_AMBIENT_AND_DIFFUSE ? 1.0f : 0.0f;
            colorMaterial[i * 4 + 2] = mode == GL_SPECULAR ? 1.0f : 0.0f;
            colorMaterial[i * 4 + 3] = mode == GL_EMISSION ? 1.0f : 0.0f;
        }
    }
    glUniform4fv(material->location.colorMaterial, 2, colorMaterial);
    glUniform1f(material->location.twoSide, renderer->state.lightModelTwoSide ? 1.0f : 0.0f);
}

static void setMaterialUniforms(GLRenderer* renderer, ShaderMaterial* material) {
    if (!renderer->materials) return;
    GLMaterial* materials = renderer->materials;

    bool changed = !material->materialValid;
    for (int i = 0; i < 2; i++) {
        if (memcmp(material->materialState[i].ambient, materials[i].ambient, 3 * sizeof(float)) != 0 ||
            memcmp(material->materialState[i].diffuse, materials[i].diffuse, 3 * sizeof(float)) != 0 ||
            memcmp(material->materialState[i].specular, materials[i].specular, 4 * sizeof(float)) != 0 ||
            memcmp(material->materialState[i].emission, materials[i].emission, 3 * sizeof(float)) != 0 ||
            material->materialState[i].alpha != materials[i].alpha) {
            changed = true;
            memcpy(material->materialState[i].ambient, materials[i].ambient, 3 * sizeof(float));
            memcpy(material->materialState[i].diffuse, materials[i].diffuse, 3 * sizeof(float));
            memcpy(material->materialState[i].specular, materials[i].specular, 4 * sizeof(float));
            memcpy(material->materialState[i].emission, materials[i].emission, 3 * sizeof(float));
            material->materialState[i].alpha = materials[i].alpha;
        }
    }
    if (!changed) return;
    material->materialValid = true;

    for (int i = 0; i < 2; i++) {
        glUniform3fv(material->location.materials[i][0], 1, (const GLfloat*)materials[i].ambient);
        glUniform3fv(material->location.materials[i][1], 1, (const GLfloat*)materials[i].diffuse);
        glUniform4fv(material->location.materials[i][2], 1, (const GLfloat*)materials[i].specular);
        glUniform3fv(material->location.materials[i][3], 1, (const GLfloat*)materials[i].emission);
        glUniform1f(material->location.materials[i][4], materials[i].alpha);
    }
}

static const GLfloat* arbUniformValue(ARBProgram* program, ARBUniform* uniform) {
    if(uniform->index>=0 && uniform->index<256) {
        if(uniform->type==ARB_UNIFORM_TYPE_PROGRAM_LOCAL)return program->localParameters[uniform->index];
        if(uniform->type==ARB_UNIFORM_TYPE_PROGRAM_ENV)return currentRenderer->clientState.arbEnvParameters[indexOfGLTarget(program->type)][uniform->index];
    }
    return uniform->value;
}

static void uploadARBUniform(ShaderMaterial* material, ARBProgram* program, ARBVariable* variable,
                             ARBUniform* uniform, uint8_t typeIdx, int arrayIndex) {
    if (!uniform->locationLookedUp || uniform->locationProgram != material->program) {
        char uniformName[64];
        if (arrayIndex >= 0)
            sprintf(uniformName, "%s%u[%d]", variable->name, typeIdx, arrayIndex);
        else
            sprintf(uniformName, "%s%u", variable->name, typeIdx);
        uniform->location = glGetUniformLocation(material->program, uniformName);
        uniform->locationProgram = material->program;
        uniform->locationLookedUp = true;
        uniform->cached = false;
    }
    if (uniform->location == -1) return;
    const GLfloat* value = arbUniformValue(program, uniform);
    if (!uniform->cached || uniform->cachedProgram != material->program ||
        memcmp(uniform->cachedValue, value, 4 * sizeof(GLfloat)) != 0) {
        glUniform4fv(uniform->location, 1, value);
        memcpy(uniform->cachedValue, value, 4 * sizeof(GLfloat));
        uniform->cachedProgram = material->program;
        uniform->cached = true;
    }
}

static void setARBProgramUniforms(ShaderMaterial* material, ARBProgram* program) {
    const uint8_t typeIdx = indexOfGLTarget(program->type);

    for (int i = 0, j; i < program->variables.size; i++) {
        ARBVariable* variable = program->variables.elements[i];
        if (variable->arraySize > 0) {
            for (j = 0; j < variable->arraySize; j++)
                uploadARBUniform(material, program, variable, variable->uniforms.elements[j], typeIdx, j);
        }
        else {
            uploadARBUniform(material, program, variable, variable->uniforms.elements[0], typeIdx, -1);
        }
    }
}

void ShaderMaterial_updatePointUniforms(ShaderMaterial* material, GLRenderer* renderer) {
    glUniform1f(material->location.point[0], renderer->state.point.size);
    material->pointZero = (renderer->state.point.size == 0.0f);
    glUniform1f(material->location.point[1], renderer->state.point.sizeMin);
    glUniform1f(material->location.point[2], renderer->state.point.sizeMax);
    glUniform1f(material->location.point[4], renderer->state.point.distanceAttenuation[0]);
    glUniform1f(material->location.point[5], renderer->state.point.distanceAttenuation[1]);
    glUniform1f(material->location.point[6], renderer->state.point.distanceAttenuation[2]);
}

static bool fixed_uniform_changed(ShaderMaterial* m, unsigned slot, const void* data, size_t size, bool cache){
    if(!cache||size>sizeof(m->fixedUniforms[slot].bytes))return true;
    if(m->fixedUniforms[slot].size==size&&!memcmp(m->fixedUniforms[slot].bytes,data,size))return false;
    memcpy(m->fixedUniforms[slot].bytes,data,size);
    m->fixedUniforms[slot].size=(uint8_t)size;return true;
}
void ShaderMaterial_updateUniforms(ShaderMaterial* material, GLRenderer* renderer, MaterialOptions* options) {
    bool cache = true;
    if (options->transformVertex) {
        static const float identityMat[16] = IDENTITY_MATRIX;
        const float* mv = renderer->batchPreTransformed
            ? identityMat
            : GLRenderer_getMatrixFromStack(renderer, MODEL_VIEW_MATRIX_INDEX);
        const float* proj=GLRenderer_getMatrixFromStack(renderer, PROJECTION_MATRIX_INDEX);
        if(fixed_uniform_changed(material,0,mv,16*sizeof(float),cache))
            (++gd_diagUniforms, glUniformMatrix4fv(material->location.modelViewMatrix,1,GL_FALSE,mv));
        if(fixed_uniform_changed(material,1,proj,16*sizeof(float),cache))
            (++gd_diagUniforms, glUniformMatrix4fv(material->location.projectionMatrix,1,GL_FALSE,proj));
    }

    if (options->numTextures >= 1) {
        if (!options->vertexProgram) {
            const float* tex=GLRenderer_getMatrixFromStack(renderer,TEXTURE_MATRIX_INDEX);
            if(fixed_uniform_changed(material,2,tex,16*sizeof(float),cache))
                (++gd_diagUniforms, glUniformMatrix4fv(material->location.textureMatrix,1,GL_FALSE,tex));
        }

                for (int i = 0; i < MAX_TEXTURES; i++) {
            if (material->location.texture[i] == -1) continue;
            if (!renderer->state.enabledTextures[i]) {
                uint32_t zero = 0;
                if (!fixed_uniform_changed(material, 3 + i, &zero, sizeof(zero), cache)) continue;
                (++gd_diagUniforms, glUniform1i(material->location.texEnv[i][0], 0));
                continue;
            }
            GLTexture* texture = renderer->clientState.texture[i][indexOfGLTarget((options->cubeMask&(1u<<i))?GL_TEXTURE_CUBE_MAP:GL_TEXTURE_2D)];
            struct { TexEnv env; uint32_t enabled, alpha; } snapshot;
            memset(&snapshot,0,sizeof(snapshot));
            memcpy(&snapshot.env,&renderer->state.texEnv[i],sizeof(TexEnv));
            snapshot.enabled=renderer->state.enabledTextures[i];
            snapshot.alpha=texture&&texture->originFormat==GL_ALPHA;
            if(!fixed_uniform_changed(material,3+i,&snapshot,sizeof(snapshot),cache))continue;
            (++gd_diagUniforms, glUniform1i(material->location.texture[i], i));
            if (snapshot.alpha) {
                (++gd_diagUniforms, glUniform1i(material->location.texEnv[i][0], renderer->state.enabledTextures[i] ? GL_COMBINE : 0));
                (++gd_diagUniforms, glUniform2i(material->location.texEnv[i][2], GL_REPLACE, renderer->state.texEnv[i].mode));
                (++gd_diagUniforms, glUniform4i(material->location.texEnv[i][4], GL_PREVIOUS, GL_PREVIOUS, GL_TEXTURE, GL_PREVIOUS));
                (++gd_diagUniforms, glUniform4i(material->location.texEnv[i][5], GL_SRC_COLOR, GL_SRC_COLOR, GL_SRC_ALPHA, GL_SRC_ALPHA));
                (++gd_diagUniforms, glUniform2i(material->location.texEnv[i][7], GL_CONSTANT, GL_CONSTANT));
                (++gd_diagUniforms, glUniform2i(material->location.texEnv[i][8], GL_SRC_ALPHA, GL_SRC_ALPHA));
            }
                else {
                    (++gd_diagUniforms, glUniform1i(material->location.texEnv[i][0], renderer->state.enabledTextures[i] ? renderer->state.texEnv[i].mode : 0));
                    (++gd_diagUniforms, glUniform2iv(material->location.texEnv[i][2], 1, renderer->state.texEnv[i].combineRGBA));
                    (++gd_diagUniforms, glUniform4iv(material->location.texEnv[i][4], 1, renderer->state.texEnv[i].sourceRGBA));
                    (++gd_diagUniforms, glUniform4iv(material->location.texEnv[i][5], 1, renderer->state.texEnv[i].operandRGBA));
                    (++gd_diagUniforms, glUniform2iv(material->location.texEnv[i][7], 1, renderer->state.texEnv[i].sourceRGBA2));
                    (++gd_diagUniforms, glUniform2iv(material->location.texEnv[i][8], 1, renderer->state.texEnv[i].operandRGBA2));
                }

                (++gd_diagUniforms, glUniform4fv(material->location.texEnv[i][1], 1, renderer->state.texEnv[i].color));
                (++gd_diagUniforms, glUniform2fv(material->location.texEnv[i][3], 1, renderer->state.texEnv[i].rgbaScale));
                (++gd_diagUniforms, glUniform1f(material->location.texEnv[i][6], renderer->state.texEnv[i].lodBias));
            }
        }

    if (options->alphaTest) {
        GLfloat alpha[]={renderer->state.alphaTest.enabled ? renderer->state.alphaTest.func : GL_ALWAYS,renderer->state.alphaTest.ref};
        if(fixed_uniform_changed(material,3+MAX_TEXTURES,alpha,sizeof(alpha),cache))
            (++gd_diagUniforms, glUniform2f(material->location.alphaTest,alpha[0],alpha[1]));
    }

    if (options->fog) {
        GLfloat fog[8];
        memcpy(fog, renderer->state.fog.color, 4 * sizeof(GLfloat));
        fog[4] = renderer->state.fog.density;
        fog[5] = renderer->state.fog.start;
        fog[6] = renderer->state.fog.end;
        fog[7] = renderer->state.fog.mode;
        if (fixed_uniform_changed(material, 4 + MAX_TEXTURES, fog, sizeof(fog), cache)) {
            (++gd_diagUniforms, glUniform4fv(material->location.fog[0], 1, fog));
            for (int i = 1; i < 5; ++i)
                (++gd_diagUniforms, glUniform1f(material->location.fog[i], fog[3+i]));
        }
    }

    if(options->texgen) {
        const GLfloat* mv=GLRenderer_getMatrixFromStack(renderer,MODEL_VIEW_MATRIX_INDEX);
        if(fixed_uniform_changed(material,3+MAX_TEXTURES+2,mv,16*sizeof(float),true)) {
            float inverse[16],normal[9];mat4_inverse(inverse,(float*)mv);
            for(int col=0;col<3;col++)for(int row=0;row<3;row++)normal[col*3+row]=inverse[row*4+col];
            (++gd_diagUniforms, glUniformMatrix3fv(material->location.texgenNormal,1,GL_FALSE,normal));
        }
        _Static_assert(sizeof(GLTexGen)<=160,"TexGen snapshot capacity");
        for(unsigned i=0;i<options->numTextures;i++) {
            GLTexGen* gen=&renderer->state.texGen[i];
            if((material->texgenValid&(1u<<i))&&!memcmp(material->texgenState[i],gen,sizeof(*gen)))continue;
            GLint mode[4];for(unsigned c=0;c<4;c++)mode[c]=(gen->enabled&(1u<<c))?gen->mode[c]:0;
            (++gd_diagUniforms, glUniform4iv(material->location.texgenMode[i],1,mode));
            (++gd_diagUniforms, glUniformMatrix4fv(material->location.texgenObject[i],1,GL_FALSE,gen->objectPlane));
            (++gd_diagUniforms, glUniformMatrix4fv(material->location.texgenEye[i],1,GL_FALSE,gen->eyePlane));
            memcpy(material->texgenState[i],gen,sizeof(*gen));material->texgenValid|=1u<<i;
        }
    }
    if (options->lighting) {
        setLightUniforms(renderer, material);
        setMaterialUniforms(renderer, material);
    }

    if (options->vertexProgram) setARBProgramUniforms(material, options->vertexProgram);
    if (options->fragmentProgram) setARBProgramUniforms(material, options->fragmentProgram);
}
