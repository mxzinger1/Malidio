#include "direct.h"
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#define LOAD(type, var, name) type var = (type)dlsym(library,name); assert(var)
static void check_shader(GLuint id, PFNGLGETSHADERIVPROC get, PFNGLGETSHADERINFOLOGPROC log) {
    GLint ok; get(id,GL_COMPILE_STATUS,&ok);
    if (!ok) { char text[2048]; log(id,sizeof(text),NULL,text); fprintf(stderr,"compile: %s\n",text); }
    assert(ok);
}
int main(int argc, char** argv) {
    assert(argc == 2);
    void* library = dlopen(argv[1],RTLD_NOW|RTLD_LOCAL); assert(library);
    LOAD(PFNGLCREATESHADERPROC, create_shader, "glCreateShader");
    LOAD(PFNGLSHADERSOURCEPROC, source, "glShaderSource");
    LOAD(PFNGLCOMPILESHADERPROC, compile, "glCompileShader");
    LOAD(PFNGLGETSHADERIVPROC, get_shader, "glGetShaderiv");
    LOAD(PFNGLGETSHADERINFOLOGPROC, shader_log, "glGetShaderInfoLog");
    LOAD(PFNGLGETSHADERSOURCEPROC, get_source, "glGetShaderSource");
    LOAD(PFNGLCREATEPROGRAMPROC, create_program, "glCreateProgram");
    LOAD(PFNGLATTACHSHADERPROC, attach, "glAttachShader");
    LOAD(PFNGLLINKPROGRAMPROC, link, "glLinkProgram");
    LOAD(PFNGLGETPROGRAMIVPROC, get_program, "glGetProgramiv");
    LOAD(PFNGLGETPROGRAMINFOLOGPROC, program_log, "glGetProgramInfoLog");
    LOAD(PFNGLDELETEPROGRAMPROC, delete_program, "glDeleteProgram");
    LOAD(PFNGLDELETESHADERPROC, delete_shader, "glDeleteShader");
    LOAD(PFNGLUSEPROGRAMPROC, use, "glUseProgram");
    LOAD(PFNGLVIEWPORTPROC, viewport, "glViewport");
    LOAD(PFNGLREADPIXELSPROC, pixels, "glReadPixels");
    void (*begin)(GLenum) = dlsym(library,"glBegin");
    void (*vertex)(GLfloat,GLfloat) = dlsym(library,"glVertex2f");
    void (*end)(void) = dlsym(library,"glEnd");
    GDContext* ctx = gd_context_create(16,16,NULL); assert(ctx);
    assert(gd_context_make_current(ctx));
    {
        /* Same struct and matrix interface as the captured native linker
           failure. Force the compatibility retry on Mesa, then check pixels. */
        const char* vs="#version 150\nstruct vertex {vec4 color;vec4 texcoord;mat2x4 color_xform;float depth_bias;};\n"
            "out vertex v;\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
            "gl_Position=vec4(p*2.-1.,0,1);v.color=vec4(0,1,0,1);v.texcoord=vec4(0.25);"
            "v.color_xform=mat2x4(vec4(0,1,0,1),vec4(1,0,0,1));v.depth_bias=0.5;}\n";
        const char* fs="#version 150\nstruct vertex {vec4 color;vec4 texcoord;mat2x4 color_xform;float depth_bias;};\n"
            "in vertex v;\nout vec4 c;\nvec4 shade(in vertex v){return v.color+v.color_xform[1]*0.0;}\n"
            "void main(){c=(v.texcoord.x==0.25&&v.depth_bias==0.5&&v.color_xform[0].y==1.0)?shade(v):vec4(1,0,0,1);}\n";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&vs,NULL);compile(a);check_shader(a,get_shader,shader_log);
        source(b,1,&fs,NULL);compile(b);check_shader(b,get_shader,shader_log);
        GLuint prog=create_program();attach(prog,a);attach(prog,b);
        setenv("GLADIO_TEST_ATLAS_VARYINGS","1",1);link(prog);unsetenv("GLADIO_TEST_ATLAS_VARYINGS");
        GLint linked=0;get_program(prog,GL_LINK_STATUS,&linked);assert(linked);
        LOAD(PFNGLDRAWARRAYSPROC,atlas_draw,"glDrawArrays");
        LOAD(PFNGLGETATTACHEDSHADERSPROC,atlas_attached,"glGetAttachedShaders");
        LOAD(PFNGLVALIDATEPROGRAMPROC,atlas_validate,"glValidateProgram");
        LOAD(PFNGLGETERRORPROC,atlas_error,"glGetError");
        LOAD(PFNGLGETINTEGERVPROC,atlas_get,"glGetIntegerv");
        GLuint attached[2]={0};GLsizei count=0;
        atlas_attached(prog,2,&count,attached);
        assert(count==2&&((attached[0]==a&&attached[1]==b)||(attached[0]==b&&attached[1]==a)));
        for(int pass=0;pass<3;pass++){
            if(pass==2){
                setenv("GLADIO_TEST_ATLAS_VARYINGS","1",1);link(prog);unsetenv("GLADIO_TEST_ATLAS_VARYINGS");
                get_program(prog,GL_LINK_STATUS,&linked);assert(linked);
            }
            use(prog);GLint current=0;atlas_get(GL_CURRENT_PROGRAM,&current);assert(current==(GLint)prog);
            atlas_validate(prog);GLint valid=0;get_program(prog,GL_VALIDATE_STATUS,&valid);assert(valid);
            viewport(0,0,16,16);atlas_draw(GL_TRIANGLES,0,3);
            unsigned char px[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
            assert(px[1]>240&&px[0]<10&&px[2]<10&&!atlas_error());
            use(0);
        }
        delete_program(prog);delete_shader(a);delete_shader(b);
    }
    {
        /* Noita noise lookup: decimal points in an expression are not swizzles. */
        const char* vs="#version 120\nvoid main(){gl_Position=gl_Vertex;}";
        const char* fs="#version 120\nuniform sampler2D tex_noise;\n"
            "vec4 unpack_noise(vec4 n){return n;}\n"
            "void main(){vec2 tex_coord=vec2(0.75,0.25);vec2 noise_scale=vec2(1);float noise_time=0.0;"
            "gl_FragColor=unpack_noise(texture2D(tex_noise,tex_coord * noise_scale + noise_time * 10.0));}";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&vs,NULL);compile(a);check_shader(a,get_shader,shader_log);
        source(b,1,&fs,NULL);compile(b);check_shader(b,get_shader,shader_log);
        GLuint prog=create_program();attach(prog,a);attach(prog,b);link(prog);
        GLint linked;get_program(prog,GL_LINK_STATUS,&linked);assert(linked);
        LOAD(PFNGLGENTEXTURESPROC,gen,"glGenTextures");LOAD(PFNGLBINDTEXTUREPROC,bind,"glBindTexture");
        LOAD(PFNGLTEXIMAGE2DPROC,image,"glTexImage2D");LOAD(PFNGLTEXPARAMETERIPROC,param,"glTexParameteri");
        LOAD(PFNGLDELETETEXTURESPROC,remove_texture,"glDeleteTextures");
        GLuint tex;gen(1,&tex);bind(GL_TEXTURE_2D,tex);param(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);param(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        unsigned char colors[]={255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255};
        image(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,colors);
        use(prog);viewport(0,0,16,16);begin(GL_TRIANGLES);vertex(-1,-1);vertex(3,-1);vertex(-1,3);end();
        unsigned char px[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[0]==0&&px[1]==255&&px[2]==0);
        use(0);remove_texture(1,&tex);delete_program(prog);delete_shader(a);delete_shader(b);
    }
    {
        const char* uint_function="#version 330\nfloat flagToSNorm(uint flags)\n{\nreturn flags / 127.0f;\n}\nout vec4 c;\nvoid main(){c=vec4(flagToSNorm(127u));}\n";
        GLuint f=create_shader(GL_FRAGMENT_SHADER);source(f,1,&uint_function,NULL);compile(f);check_shader(f,get_shader,shader_log);delete_shader(f);
    }

    {
        const char* vs="#version 330\nvoid main(){gl_Position=gl_Vertex;}\n";
        const char* fs="#version 330\n"
            "float flagToSNorm(uint flags)\n{\nreturn flags / 127.0f;\n}\n"
            "void clip(float v){if(v<0.0)discard;}\n"
            "void clip(vec2 v){if(any(lessThan(v,vec2(0))))discard;}\n"
            "void clip(vec3 v){if(any(lessThan(v,vec3(0))))discard;}\n"
            "void clip(vec4 v){if(any(lessThan(v,vec4(0))))discard;}\n"
            "float exact(float v){return 0.0;}\nfloat exact(int v){return 1.0;}\n"
            "uniform int signValue;out vec4 c;\n"
            "#if defined ( GL_compatibility_profile )\n#error wrong compatibility macro\n"
            "#elif GL_core_profile\n#define PROFILE_OK 1\n#else\n#error missing core profile\n#endif\n"
            "#ifndef GL_core_profile\n#error missing ifndef semantics\n#endif\n"
            "#ifdef __cplusplus\n#define DECLARE_TEXTURE2D(name,slot)\n#elif GL_core_profile\n#define DECLARE_TEXTURE2D(name,slot) uniform sampler2D name\n#endif\n"
            "DECLARE_TEXTURE2D(uAccVel,21);\n"
            "#ifndef GL_core_profile\n#if LIGHT_FLARE\nstatic const uint kUnsupported = sizeof(UnknownType);\n#endif\n"
            "#if BINDLESS_TEXTURING\n#error wrong HLSL branch\n#endif\n#endif\n"
            "void main(){clip(signValue);uvec2 bits=uvec2(127u,254u);vec2 scaled=bits/127.0f;"
            "bool ok=abs(flagToSNorm(bits.x)-1.0)<.001 && abs(scaled.y-2.0)<.001 && (bits.x&3u)==3u && exact(-1)==1.0;"
            "c=ok?vec4(0,1,0,1):vec4(0,0,1,1);}";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&vs,NULL);compile(a);check_shader(a,get_shader,shader_log);
        source(b,1,&fs,NULL);compile(b);check_shader(b,get_shader,shader_log);
        GLuint prog=create_program();attach(prog,a);attach(prog,b);link(prog);
        GLint linked;get_program(prog,GL_LINK_STATUS,&linked);assert(linked);use(prog);
        LOAD(PFNGLGETUNIFORMLOCATIONPROC,fixture_location,"glGetUniformLocation");
        LOAD(PFNGLUNIFORM1IPROC,fixture_uniform,"glUniform1i");
        LOAD(PFNGLCLEARCOLORPROC,fixture_color,"glClearColor");LOAD(PFNGLCLEARPROC,fixture_clear,"glClear");
        GLint sign=fixture_location(prog,"signValue");assert(sign>=0);
        for(int n=-1;n<=1;n+=2){fixture_color(1,0,0,1);fixture_clear(GL_COLOR_BUFFER_BIT);fixture_uniform(sign,n);
            begin(GL_TRIANGLES);vertex(-1,-1);vertex(3,-1);vertex(-1,3);end();
            unsigned char px[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
            assert(px[0]==(n<0?255:0)&&px[1]==(n<0?0:255)&&px[2]==0);
        }
        use(0);delete_program(prog);delete_shader(a);delete_shader(b);
        const char* flarenodraw="#version 150\n"
            "void clip(float v){if(v<0.0)discard;}\nvoid clip(vec2 v){if(any(lessThan(v,vec2(0))))discard;}\n"
            "void clip(vec3 v){if(any(lessThan(v,vec3(0))))discard;}\nvoid clip(vec4 v){if(any(lessThan(v,vec4(0))))discard;}\n"
            "out vec4 c;void main(){clip(-1);c=vec4(0);}";
        b=create_shader(GL_FRAGMENT_SHADER);source(b,1,&flarenodraw,NULL);compile(b);check_shader(b,get_shader,shader_log);delete_shader(b);
        const char* ambiguous="#version 330\nfloat pick(int x,float y){return 0.0;}\nfloat pick(float x,int y){return 1.0;}\n"
            "out vec4 c;void main(){c=vec4(pick(1,1));}";
        b=create_shader(GL_FRAGMENT_SHADER);source(b,1,&ambiguous,NULL);compile(b);
        GLint bad;get_shader(b,GL_COMPILE_STATUS,&bad);assert(!bad);delete_shader(b);
        const char* compat="#version 330 compatibility\n#ifdef GL_core_profile\n#error wrong core macro\n"
            "#elif defined GL_compatibility_profile && !GL_core_profile\n#define PASS 1\n#else\n#error bad compatibility profile\n#endif\n"
            "out vec4 c;void main(){c=vec4(1);}";
        b=create_shader(GL_FRAGMENT_SHADER);source(b,1,&compat,NULL);compile(b);check_shader(b,get_shader,shader_log);delete_shader(b);
    }
    {
        const char* v="#version 330\nvoid main(){gl_Position=gl_Vertex;}";
        const char* f="#version 330\n"
            "#define float4 vec4\n#define DECLARE_CONSTANT_BUFFER(name,slot) layout(std140) uniform name\n"
            "#ifdef __cplusplus\n#define DECLARE_TEXTURE2D(name,slot)\n#elif GL_core_profile\n"
            "#define DECLARE_TEXTURE2D(name,slot) uniform sampler2D name;\n#endif\n"
            "DECLARE_TEXTURE2D(uAccVel,21);\nDECLARE_CONSTANT_BUFFER(WaterBlock,3)\n{\nfloat4 mubFoamParams;\n};\n"
            "#if BINDLESS_TEXTURING\n#error unexpected bindless branch before definition\n#endif\n"
            "#define BINDLESS_TEXTURING 0\n#if BINDLESS_TEXTURING\n#error unexpected defined bindless branch\n#endif\n"
            "#if GL_core_profile\n#define MAX_AMBIENT_LIGHT_DIST 512\n#endif\n#define DIST MAX_AMBIENT_LIGHT_DIST\n"
            "float raycastAmbient(vec3 pos,vec3 normal,vec3 dir,float dist){return dist;}\n"
            "out vec4 c;void main(){vec3 pos=vec3(0);vec3 normal=vec3(1);vec3 dir=vec3(1);"
            "float hitDist=raycastAmbient(pos,normal,dir,DIST);"
            "if(mubFoamParams.r!=0 && mubFoamParams.g!=0 && mubFoamParams.b!=0 && hitDist==512.0)c=vec4(0,1,0,1);else c=vec4(1,0,0,1);c*=texture(uAccVel,vec2(0.5));}";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&v,NULL);compile(a);check_shader(a,get_shader,shader_log);
        char* windows=malloc(strlen(f)*2+1);assert(windows);size_t length=0;
        for(const char* at=f;*at;at++){if(*at=='\n')windows[length++]='\r';windows[length++]=*at;}windows[length]=0;
        const char* input=windows;source(b,1,&input,NULL);
        char* roundtrip=malloc(length+1);assert(roundtrip);GLsizei written=0;
        get_source(b,length+1,&written,roundtrip);assert(written==(GLsizei)length&&!memcmp(windows,roundtrip,length+1));
        free(roundtrip);free(windows);compile(b);check_shader(b,get_shader,shader_log);
        GLuint prog=create_program();attach(prog,a);attach(prog,b);link(prog);GLint linked;get_program(prog,GL_LINK_STATUS,&linked);assert(linked);use(prog);
        LOAD(PFNGLGENBUFFERSPROC,macro_gen,"glGenBuffers");LOAD(PFNGLBINDBUFFERPROC,macro_bind,"glBindBuffer");
        LOAD(PFNGLBUFFERDATAPROC,macro_data,"glBufferData");LOAD(PFNGLBINDBUFFERBASEPROC,macro_base,"glBindBufferBase");
        LOAD(PFNGLGETUNIFORMBLOCKINDEXPROC,macro_block,"glGetUniformBlockIndex");LOAD(PFNGLUNIFORMBLOCKBINDINGPROC,macro_binding,"glUniformBlockBinding");
        GLuint buffer;macro_gen(1,&buffer);macro_bind(GL_UNIFORM_BUFFER,buffer);
        const float params[]={1,2,3,0};macro_data(GL_UNIFORM_BUFFER,sizeof(params),params,GL_STATIC_DRAW);
        macro_binding(prog,macro_block(prog,"WaterBlock"),0);macro_base(GL_UNIFORM_BUFFER,0,buffer);
        LOAD(PFNGLACTIVETEXTUREPROC,unit_active,"glActiveTexture");LOAD(PFNGLGENTEXTURESPROC,unit_gen,"glGenTextures");
        LOAD(PFNGLBINDTEXTUREPROC,unit_bind,"glBindTexture");LOAD(PFNGLTEXIMAGE2DPROC,unit_image,"glTexImage2D");
        LOAD(PFNGLTEXPARAMETERIPROC,unit_param,"glTexParameteri");LOAD(PFNGLGETINTEGERVPROC,unit_get,"glGetIntegerv");
        LOAD(PFNGLGETUNIFORMLOCATIONPROC,unit_location,"glGetUniformLocation");LOAD(PFNGLUNIFORM1IPROC,unit_sampler,"glUniform1i");
        LOAD(PFNGLGETERRORPROC,unit_error,"glGetError");
        GLint combined,fragment,fixed;unit_get(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS,&combined);unit_get(GL_MAX_TEXTURE_IMAGE_UNITS,&fragment);unit_get(0x84e2,&fixed);
        assert(combined>21&&combined<=192&&fragment>=16&&fixed==8);
        unit_active(GL_TEXTURE0+combined);assert(unit_error()==GL_INVALID_ENUM);
        GLuint textures[2];unit_gen(2,textures);const unsigned char red[4]={255,0,0,255},white[4]={255,255,255,255};
        for(unsigned n=0;n<2;n++){unit_active(GL_TEXTURE0+(n?21:0));unit_bind(GL_TEXTURE_2D,textures[n]);
            unit_param(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);unit_param(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            unit_image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,n?white:red);}
        GLint bound=0;unit_get(GL_TEXTURE_BINDING_2D,&bound);assert(bound==(GLint)textures[1]);
        unit_sampler(unit_location(prog,"uAccVel"),21);unit_active(GL_TEXTURE0);unit_get(GL_TEXTURE_BINDING_2D,&bound);assert(bound==(GLint)textures[0]);
        begin(GL_TRIANGLES);vertex(-1,-1);vertex(3,-1);vertex(-1,3);end();unsigned char px[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);assert(px[0]==0&&px[1]==255&&px[2]==0);
        LOAD(PFNGLDELETEBUFFERSPROC,macro_delete,"glDeleteBuffers");macro_base(GL_UNIFORM_BUFFER,0,0);macro_bind(GL_UNIFORM_BUFFER,0);macro_delete(1,&buffer);
        LOAD(PFNGLDELETETEXTURESPROC,unit_delete,"glDeleteTextures");unit_delete(2,textures);
        unit_active(GL_TEXTURE0+21);unit_get(GL_TEXTURE_BINDING_2D,&bound);assert(!bound);unit_active(GL_TEXTURE0);
        use(0);delete_program(prog);delete_shader(a);delete_shader(b);
    }
    {
        const char* v="#version 150\nout vec4 gl_FrontColor;\nvoid main(){gl_Position=gl_Vertex;gl_FrontColor=vec4(1);}";
        const char* f="#version 150\nin vec4 gl_Color;\nuniform sampler1D samp;\nout vec4 gl_FragColor;\nvec4 helper(sampler1D s,vec2 p){return textureProj(s,p)+texture(s,p.x,0.0)+textureLod(s,p.x,0.0); }\nvoid main(){gl_FragColor=gl_Color*helper(samp,vec2(0.5,1.0))/3.0;}";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&v,NULL);compile(a);check_shader(a,get_shader,shader_log);
        source(b,1,&f,NULL);compile(b);check_shader(b,get_shader,shader_log);
        GLuint gui=create_program();attach(gui,a);attach(gui,b);link(gui);
        GLint linked;get_program(gui,GL_LINK_STATUS,&linked);assert(linked);
        LOAD(PFNGLGENTEXTURESPROC,gen_gui_texture,"glGenTextures");
        LOAD(PFNGLBINDTEXTUREPROC,bind_gui_texture,"glBindTexture");
        LOAD(PFNGLTEXPARAMETERIPROC,gui_parameter,"glTexParameteri");
        void (*image1d)(GLenum,GLint,GLint,GLsizei,GLint,GLenum,GLenum,const void*)=dlsym(library,"glTexImage1D");assert(image1d);
        GLuint tex;gen_gui_texture(1,&tex);bind_gui_texture(0x0de0,tex);
        gui_parameter(0x0de0,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        gui_parameter(0x0de0,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        unsigned char red[]={255,0,0,255};image1d(0x0de0,0,GL_RGBA8,1,0,GL_RGBA,GL_UNSIGNED_BYTE,red);
        use(gui);viewport(0,0,16,16);
        begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(0,1);end();
        unsigned char sample[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,sample);
        assert(sample[0]>240&&sample[1]<10&&sample[2]<10);
        use(0);delete_program(gui);
        LOAD(PFNGLDELETETEXTURESPROC,delete_gui_texture,"glDeleteTextures");delete_gui_texture(1,&tex);
        delete_shader(a);delete_shader(b);
    }
    {
        const char* skin="#version 150\nlayout(std140) uniform JointBlock { vec4 matrices[12]; };\nvoid main(){\nvec4 matX, matY, matZ;\nfloat joint = 0.0;\nmatX=matrices [ int ( joint + 0 ) ];\nmatY=matrices [ int ( joint + 1 ) ];\nmatZ=matrices [ int ( joint + 2 ) ];\ngl_Position=matX+matY+matZ;\n}";
        GLuint sk=create_shader(GL_VERTEX_SHADER);source(sk,1,&skin,NULL);compile(sk);check_shader(sk,get_shader,shader_log);delete_shader(sk);
    }
    {
        const char* blockVertex="#version 330\nout Data { vec4 texcoord; flat ivec2 size; } v;\nvoid main(){gl_Position=gl_Vertex;v.texcoord=vec4(0.5,0,1,0.75);v.size=ivec2(2,4);if(v.texcoord.z>=0 && abs(v.texcoord.w)>.5){v.texcoord.x+=0;}}";
        const char* blockFragment="#version 330\nin Data { vec4 texcoord; flat ivec2 size; } v;\nout vec4 color;\nvoid main(){\nvec2 size=v.size;\nfloat q=v.texcoord.x/v.size.x;\ncolor=(v.texcoord.z>=0 && abs(q-0.25)<.001 && size.y==4 && (v.size.x/v.size.y)==0 && (v.size.x & 1)==0)?vec4(0,1,0,1):vec4(1,0,0,1);\n}";
        GLuint bv=create_shader(GL_VERTEX_SHADER),bf=create_shader(GL_FRAGMENT_SHADER);
        source(bv,1,&blockVertex,NULL);compile(bv);check_shader(bv,get_shader,shader_log);
        source(bf,1,&blockFragment,NULL);compile(bf);check_shader(bf,get_shader,shader_log);
        GLuint bp=create_program();attach(bp,bv);attach(bp,bf);link(bp);
        GLint linked;get_program(bp,GL_LINK_STATUS,&linked);assert(linked);use(bp);viewport(0,0,16,16);
        begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(0,1);end();
        unsigned char result[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,result);assert(result[1]>240&&result[0]<10);
        use(0);delete_program(bp);delete_shader(bv);delete_shader(bf);
    }
    {
        const char* tv="#version 330\nvoid main(){gl_Position=gl_Vertex;}";
        const char* tf="#version 330\nuniform sampler2D bitmap_atlas;\nuniform sampler2DArray gradient_atlas;\nout vec4 color;\nvoid main(){\nvec2 texsize=textureSize(bitmap_atlas,0).xy;\nfloat q=1.0/textureSize(gradient_atlas,0).y;\nivec2 dims=textureSize(bitmap_atlas,0);\ncolor=(texsize.x==3 && texsize.y==2 && abs(q-.25)<.001 && dims.x/dims.y==1)?vec4(0,1,0,1):vec4(1,0,0,1);\n}";
        GLuint a=create_shader(GL_VERTEX_SHADER),b=create_shader(GL_FRAGMENT_SHADER);
        source(a,1,&tv,NULL);compile(a);check_shader(a,get_shader,shader_log);
        source(b,1,&tf,NULL);compile(b);check_shader(b,get_shader,shader_log);
        GLuint p=create_program();attach(p,a);attach(p,b);link(p);GLint linked;get_program(p,GL_LINK_STATUS,&linked);assert(linked);use(p);
        LOAD(PFNGLGENTEXTURESPROC,gen_size_texture,"glGenTextures");
        LOAD(PFNGLBINDTEXTUREPROC,bind_size_texture,"glBindTexture");
        LOAD(PFNGLACTIVETEXTUREPROC,size_unit,"glActiveTexture");
        LOAD(PFNGLTEXIMAGE2DPROC,size_image,"glTexImage2D");
        LOAD(PFNGLTEXIMAGE3DPROC,size_volume,"glTexImage3D");
        LOAD(PFNGLTEXPARAMETERIPROC,size_param,"glTexParameteri");
        LOAD(PFNGLGETUNIFORMLOCATIONPROC,size_location,"glGetUniformLocation");
        LOAD(PFNGLUNIFORM1IPROC,size_uniform,"glUniform1i");
        LOAD(PFNGLDELETETEXTURESPROC,delete_size_texture,"glDeleteTextures");
        GLuint tex[2];gen_size_texture(2,tex);size_unit(GL_TEXTURE0);bind_size_texture(GL_TEXTURE_2D,tex[0]);
        size_image(GL_TEXTURE_2D,0,GL_RGBA8,3,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);size_param(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,0);
        size_unit(GL_TEXTURE1);bind_size_texture(GL_TEXTURE_2D_ARRAY,tex[1]);
        size_volume(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,3,4,1,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);size_param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0);
        size_uniform(size_location(p,"bitmap_atlas"),0);size_uniform(size_location(p,"gradient_atlas"),1);
        viewport(0,0,16,16);begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(0,1);end();
        unsigned char result[4];pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,result);assert(result[1]>240&&result[0]<10);
        use(0);delete_size_texture(2,tex);size_unit(GL_TEXTURE0);delete_program(p);delete_shader(a);delete_shader(b);
    }
    GLuint vs = create_shader(GL_VERTEX_SHADER), fs = create_shader(GL_FRAGMENT_SHADER);
    const char* vparts[] = {"#version 120\nvoid main(){gl_", "Position=gl_Vertex;}\n"};
    source(vs,2,vparts,NULL); compile(vs); check_shader(vs,get_shader,shader_log);
    const char* good = "#version 120\nvoid main(){gl_FragColor=vec4(0.0,1.0,0.0,1.0);}\n";
    GLint length = strlen(good);
    char with_garbage[256]; snprintf(with_garbage,sizeof(with_garbage),"%sINVALID_GARBAGE",good);
    const char* fparts[] = {with_garbage};
    source(fs,1,fparts,&length); compile(fs); check_shader(fs,get_shader,shader_log);
    char returned[256]; GLsizei returned_length;
    get_source(fs,sizeof(returned),&returned_length,returned);
    assert(returned_length == length && !strcmp(returned,good));
    /* Source replacement is not recompilation; link uses the last compiled source. */
    const char* bad = "#version 120\nvoid main(){gl_FragColor=undefined_identifier;}\n";
    source(fs,1,&bad,NULL);
    GLuint program = create_program(); attach(program,vs); attach(program,fs);
    for (int i=0;i<2;++i) {
        link(program); GLint ok; get_program(program,GL_LINK_STATUS,&ok);
        if (!ok) { char log[2048]; program_log(program,sizeof(log),NULL,log); fprintf(stderr,"link: %s\n",log); }
        assert(ok); /* No duplicate injected declarations on relink. */
    }
    use(program); viewport(0,0,16,16);
    begin(GL_TRIANGLES); vertex(-1,-1); vertex(1,-1); vertex(0,1); end();
    unsigned char pixel[4]; pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[1] > 240 && pixel[0] < 10 && pixel[2] < 10);
    use(0);
    GDContext* shared = gd_context_create(16,16,ctx); assert(shared);
    gd_context_destroy(ctx);
    assert(gd_context_make_current(shared));
    ctx = shared;
    use(program); /* Metadata and EGL objects survive the creator context. */
    use(0);
    compile(fs); GLint ok; get_shader(fs,GL_COMPILE_STATUS,&ok); assert(!ok);
    char log[2048]; GLsizei n; shader_log(fs,sizeof(log),&n,log); assert(n > 0);
    source(fs,1,&good,NULL); compile(fs); check_shader(fs,get_shader,shader_log);
    /* A deleted shader attached to two programs must survive deleting only one. */
    GLuint second = create_program(); attach(second,fs); attach(second,vs);
    delete_shader(fs); delete_program(program);
    link(second); get_program(second,GL_LINK_STATUS,&ok); assert(ok);
    use(second);delete_program(second);get_program(second,GL_DELETE_STATUS,&ok);assert(ok);
    /* A bound deleted program is still valid until unbound. */
    begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(0,1);end();
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240);
    use(0);delete_shader(vs);
    /* Modern engines build fullscreen geometry from native integer IDs. */
    GLuint modern_vs=create_shader(GL_VERTEX_SHADER),modern_fs=create_shader(GL_FRAGMENT_SHADER);
    const char* v330="#version 330\nvoid main(){const vec2 p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_Position=vec4(p[gl_VertexID+gl_InstanceID],0,1);}\n";
    const char* f330="#version 330\nout vec4 color;\nvoid main(){color=vec4(0,0,1,1);}\n";
    source(modern_vs,1,&v330,NULL);compile(modern_vs);check_shader(modern_vs,get_shader,shader_log);
    source(modern_fs,1,&f330,NULL);compile(modern_fs);check_shader(modern_fs,get_shader,shader_log);
    GLuint modern=create_program();attach(modern,modern_vs);attach(modern,modern_fs);
    link(modern);get_program(modern,GL_LINK_STATUS,&ok);assert(ok);use(modern);
    LOAD(PFNGLDRAWARRAYSINSTANCEDPROC,draw_instanced,"glDrawArraysInstanced");
    draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[1]<10);
    use(0);
    void (*bind_frag)(GLuint,GLuint,const GLchar*)=dlsym(library,"glBindFragDataLocation");assert(bind_frag);
    LOAD(PFNGLGETFRAGDATALOCATIONPROC,frag_location,"glGetFragDataLocation");
    bind_frag(modern,1,"color");link(modern);
    get_program(modern,GL_LINK_STATUS,&ok);assert(ok&&frag_location(modern,"color")==1);
    source(modern_fs,1,&bad,NULL);compile(modern_fs);
    link(modern);get_program(modern,GL_LINK_STATUS,&ok);assert(!ok);
    delete_program(modern);delete_shader(modern_vs);delete_shader(modern_fs);
    /* Teardown uses unqualified integer volume and cube samplers in GLSL 150. */
    const char* volume_source = "#version 150\n"
        "uniform usampler3D uVolTex;\n"
        "uniform samplerCube uCubeMap;\n"
        "uniform sampler2D uBrightness;\n"
        "out vec4 color;\n"
        "void main(){ int mip=0; uint voxel=textureLod(uVolTex,vec3(0.5),mip).x;"
        "float center=textureLod(uBrightness,vec2(0.5),6).r;"
        "color=textureLod(uCubeMap,vec3(1.0,0.0,0.0),0.0)+vec4(float(voxel)+center); }\n";
    GLuint volume = create_shader(GL_FRAGMENT_SHADER);
    source(volume,1,&volume_source,NULL);compile(volume);check_shader(volume,get_shader,shader_log);
    compile(volume);check_shader(volume,get_shader,shader_log);
    delete_shader(volume);
    /* A desktop unsigned compare literal in atomicCompSwap must not wrap
       its writable storage argument in a cast. Let the native ES compiler
       validate both uint and signed overloads. */
    const char* atomic_source="#version 430 core\n"
        "layout(std430,binding=0) buffer Counters {uint latch;int signedLatch;};\n"
        "out vec4 color;\nvoid main(){uint next=2u;uint prior=atomicCompSwap(latch,16384,next);"
        "int old=atomicCompSwap(signedLatch,16384,2);color=vec4(float(prior+uint(old)));}\n";
    GLuint atomic_shader=create_shader(GL_FRAGMENT_SHADER);
    source(atomic_shader,1,&atomic_source,NULL);compile(atomic_shader);
    check_shader(atomic_shader,get_shader,shader_log);delete_shader(atomic_shader);
    /* Desktop GLSL implicit conversions must not turn masks/indices into floats. */
    const char* numeric_source = "#version 150\n"
        "uniform float uTile;\n"
        "out vec4 color;\n"
        "float choose(float v) { if (v>0) return 0; return 1; }\n"
        "float curve(float v) { return 2*0.5+3*v*v-4*v+5/(1.0+v); }\n"
        "void main(){ float f=0; f=1; float g=(1+2)/* preserve integer subexpression */*f;\n"
        "uint mask=0xFFu; uint bits=mask & (1u << 3); int i=1;\n"
        "float values[2]; values[0]=0; values[i]=1;\n"
        "ivec2 iv=ivec2(2,4); float elem=iv[1]; float inc=i++; float comma=(1,3);\n"
        "if(uTile != 0 || choose(f) != 0 || curve(f) != 2.5 || g != 3.0 ||\n"
        "(mask & (16384 - 1)) != 255u || (mask ^ 255) != 0u || (mask | 256) != 511u || (5/2) != 2 || dot(ivec2(3,4),ivec2(3,4)) != 25.0 || length(ivec2(3,4)) != 5.0 || distance(ivec2(0),ivec2(3,4)) != 5.0 || bits != 8u || values[i-1] != 1.0 || elem != 4.0 || inc != 1.0 || comma != 3.0) color=vec4(1,0,0,1);\n"
        "else color=vec4(0,1,0,1); }\n";
    /* Mixed min overloads with integer vectors and member expressions. */
    const char* min_source="#version 150\n"
        "struct Params { float bound; };\n"
        "out vec4 color;\n"
        "void main(){ Params p; p.bound=2.0; int i=3;\n"
        "float a=min(p.bound,i); vec2 b=min(vec2(2.0,4.0),ivec2(3,3));\n"
        "ivec2 c=min(ivec2(2,4),3); uvec2 d=min(uvec2(2u,4u),3u);\n"
        "color=(a==2.0 && b.y==3.0 && c.y==3 && d.y==3u)?vec4(0,1,0,1):vec4(1,0,0,1); }\n";
    /* TEIN's GLSL 130 postprocess nests float-only trigonometry inside
       mixed min/max calls. Verify all four expressions and integer pow exponent. */
    const char* nested_source="#version 130\n"
        "uniform float time;\n"
        "out vec4 color;\n"
        "vec4 filter(vec2 p) {\n"
        "vec4 c=vec4(1.0);\n"
        "c *= min(1,max(.3,sin(p.y*400-time*20)+1.8));\n"
        "c.r *= min(1,max(.8,sin(p.x*1000)+.2));\n"
        "c.g *= min(1,max(.8,sin(p.x*1000+2.094)+.2));\n"
        "c.b *= min(1,max(.8,sin(p.x*1000+4.189)+.2));\n"
        "return c;\n"
        "}\n"
        "void main(){\n"
        "vec4 c=filter(vec2(0.0));\n"
        "float q=pow(abs(c.r),2);\n"
        "color=(abs(c.r-.8)<.001 && abs(c.g-1.0)<.001 && "
        "abs(c.b-.8)<.001 && abs(q-.64)<.001)?vec4(0,1,0,1):vec4(1,0,0,1);\n"
        "}\n";
    /* Conservative depth is a desktop optimization hint; retain depth writes. */
    const char* depth_source = "#version 150\n"
        "layout(depth_greater) out float gl_FragDepth;\n"
        "out vec4 color;\n"
        "void main(){gl_FragDepth=0.5; color=vec4(0,1,0,1);}\n";
    const char* plain_depth_source="#version 150\nout float gl_FragDepth;\nout vec4 color;\nvoid main(){gl_FragDepth=0.25;color=vec4(0,1,0,1);}";
    GLuint numeric_vs=create_shader(GL_VERTEX_SHADER),numeric_fs=create_shader(GL_FRAGMENT_SHADER);
    source(numeric_vs,1,&v330,NULL);compile(numeric_vs);check_shader(numeric_vs,get_shader,shader_log);
    for(int pass=0;pass<5;pass++){
        const char* text=pass==4?plain_depth_source:pass==3?nested_source:pass==2?min_source:pass?depth_source:numeric_source;
        source(numeric_fs,1,&text,NULL);compile(numeric_fs);check_shader(numeric_fs,get_shader,shader_log);
        GLuint p=create_program();attach(p,numeric_vs);attach(p,numeric_fs);link(p);
        get_program(p,GL_LINK_STATUS,&ok);assert(ok);use(p);
        if(pass==4){
            void (*depth_clear)(double)=dlsym(library,"glClearDepth");assert(depth_clear);
            LOAD(PFNGLENABLEPROC,depth_enable,"glEnable");
            LOAD(PFNGLDEPTHFUNCPROC,depth_func,"glDepthFunc");
            LOAD(PFNGLCLEARCOLORPROC,depth_color,"glClearColor");
            LOAD(PFNGLCLEARPROC,depth_clear_buffers,"glClear");
            depth_enable(GL_DEPTH_TEST);depth_func(GL_LESS);depth_clear(0.4);
            depth_color(1,0,0,1);depth_clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        }
        draw_instanced(GL_TRIANGLES,0,3,1);
        pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        assert(pixel[1]>240&&pixel[0]<10&&pixel[2]<10);
        if(pass==4){LOAD(PFNGLDISABLEPROC,depth_disable,"glDisable");depth_disable(GL_DEPTH_TEST);}
        use(0);delete_program(p);
    }
    delete_shader(numeric_vs);delete_shader(numeric_fs);
    /* Pure programmable shaders must retain attribute zero after legacy use. */
    const char* attribute_vertex="#version 330\nlayout(location=0) in vec2 pos; uniform mat4 matrix;\n"
        "void main(){gl_Position=matrix*vec4(pos,0,1);}\n";
    const char* attribute_fragment="#version 330\nout vec4 color;\n"
        "void main(){color=vec4(0,1,0,1);}\n";
    LOAD(PFNGLGENBUFFERSPROC,gen_buffers,"glGenBuffers");
    LOAD(PFNGLBINDBUFFERPROC,bind_buffer,"glBindBuffer");
    LOAD(PFNGLBUFFERDATAPROC,buffer_data,"glBufferData");
    LOAD(PFNGLVERTEXATTRIBPOINTERPROC,attrib_pointer,"glVertexAttribPointer");
    LOAD(PFNGLENABLEVERTEXATTRIBARRAYPROC,enable_attrib,"glEnableVertexAttribArray");
    LOAD(PFNGLCLEARCOLORPROC,clear_color,"glClearColor");
    LOAD(PFNGLCLEARPROC,clear,"glClear");
    GLuint av=create_shader(GL_VERTEX_SHADER),af=create_shader(GL_FRAGMENT_SHADER);
    source(av,1,&attribute_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    source(af,1,&attribute_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    GLuint ap=create_program();attach(ap,av);attach(ap,af);link(ap);
    get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    LOAD(PFNGLGETUNIFORMLOCATIONPROC,uniform_location,"glGetUniformLocation");
    LOAD(PFNGLUNIFORMMATRIX4FVPROC,uniform_matrix,"glUniformMatrix4fv");
    GLint matrix_location=uniform_location(ap,"matrix");assert(matrix_location>=0);
    const GLfloat identity[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    uniform_matrix(matrix_location,1,GL_FALSE,identity);
    GLfloat positions[]={-1,-1,3,-1,-1,3}; GLuint ab;gen_buffers(1,&ab);
    bind_buffer(GL_ARRAY_BUFFER,ab);buffer_data(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_STATIC_DRAW);
    void (*legacy_pointer)(GLint,GLenum,GLsizei,const void*)=dlsym(library,"glVertexPointer");
    void (*legacy_enable)(GLenum)=dlsym(library,"glEnableClientState");
    assert(legacy_pointer&&legacy_enable);
    /* A stale conventional array is not an input of this GLSL program. */
    legacy_pointer(2,GL_FLOAT,0,0);legacy_enable(0x8074);
    attrib_pointer(0,2,GL_FLOAT,GL_FALSE,0,0);enable_attrib(0);
    clear_color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[1]>240&&pixel[0]<10&&pixel[2]<10);
        pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[1]>240&&pixel[0]<10&&pixel[2]<10);
    const GLfloat row_translation[]={1,0,0,4,0,1,0,0,0,0,1,0,0,0,0,1};
    uniform_matrix(matrix_location,1,GL_TRUE,row_translation);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    fprintf(stderr, "DEBUG px=(%u,%u,%u,%u)\n", pixel[0], pixel[1], pixel[2], pixel[3]);
        LOAD(PFNGLGETERRORPROC,dbg_err,"glGetError");
    fprintf(stderr, "DEBUG px=(%u,%u,%u,%u) err=0x%x\n", pixel[0], pixel[1], pixel[2], pixel[3], dbg_err());
    assert(pixel[0]>240&&pixel[1]<10);
    uniform_matrix(matrix_location,1,GL_TRUE,identity);draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);
    LOAD(PFNGLENABLEPROC,enable_restart,"glEnable");
    LOAD(PFNGLDISABLEPROC,disable_restart,"glDisable");
    LOAD(PFNGLDRAWELEMENTSPROC,draw_restart,"glDrawElements");
    LOAD(PFNGLGETERRORPROC,get_error,"glGetError");
    void (*restart_index)(GLuint)=dlsym(library,"glPrimitiveRestartIndex");assert(restart_index);
    const GLushort restart_indices[]={0,1,2,65535,0,1,2};GLuint ib;gen_buffers(1,&ib);
    bind_buffer(GL_ELEMENT_ARRAY_BUFFER,ib);buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof(restart_indices),restart_indices,GL_STATIC_DRAW);
    restart_index(65535);enable_restart(0x8f9d);clear(GL_COLOR_BUFFER_BIT);
    draw_restart(GL_TRIANGLES,7,GL_UNSIGNED_SHORT,0);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);
    disable_restart(0x8f9d);assert(!get_error());
    /* Relinking must update which array family supplies the shader inputs. */
    const char* conventional_vertex="#version 120\nvoid main(){gl_Position=gl_Vertex;}\n";
    source(av,1,&conventional_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    source(av,1,&attribute_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    matrix_location=uniform_location(ap,"matrix");uniform_matrix(matrix_location,1,GL_FALSE,identity);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(GL_TRIANGLES,0,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    /* Noncommuting projection/modelview transforms must compose P*MV. */
    const char* projected_vertex="#version 120\nvoid main(){gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;}\n";
    const char* projected_fragment="#version 120\nvoid main(){gl_FragColor=vec4(0,1,0,1);}\n";
    source(av,1,&projected_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    source(af,1,&projected_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    void (*matrix_mode)(GLenum)=dlsym(library,"glMatrixMode");
    void (*load_matrix)(const GLfloat*)=dlsym(library,"glLoadMatrixf");assert(matrix_mode&&load_matrix);
    const GLfloat projection[]={.5,0,0,0,0,.5,0,0,0,0,1,0,0,0,0,1};
    const GLfloat modelview[]={1,0,0,0,0,1,0,0,0,0,1,0,1,0,0,1};
    matrix_mode(0x1701);load_matrix(projection);matrix_mode(0x1700);load_matrix(modelview);
    const GLfloat quad[]={-1,-1,1,-1,1,1,-1,1};
    bind_buffer(GL_ARRAY_BUFFER,ab);buffer_data(GL_ARRAY_BUFFER,sizeof(quad),quad,GL_STATIC_DRAW);
    legacy_pointer(2,GL_FLOAT,0,0);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    fprintf(stderr, "DEBUG2 px=(%u,%u,%u,%u)\n", pixel[0], pixel[1], pixel[2], pixel[3]);
    assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    pixels(2,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[1]<10);
    /* ftransform uses exactly the same noncommuting P*MV and conventional input. */
    const char* transformed_vertex="#version 120\nvoid main(){gl_Position=ftransform ();}\n";
    source(av,1,&transformed_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);
    pixels(2,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[1]<10);
    /* Fragment-stage legacy lighting uniforms update after glLight/glMaterial.
       Use a nonzero light index while it is disabled: shader builtins are not
       the compact list of lights enabled for fixed-function rendering. */
    void (*lightfv)(GLenum,GLenum,const GLfloat*)=dlsym(library,"glLightfv");
    void (*materialfv)(GLenum,GLenum,const GLfloat*)=dlsym(library,"glMaterialfv");
    assert(lightfv&&materialfv);
    const char* lit_fragment="#version 120\nvoid main(){gl_FragColor=gl_LightSource[3].diffuse*gl_FrontMaterial.diffuse;}\n";
    source(af,1,&lit_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    GLfloat light_color[]={.5f,1,0,.5f},mat_color[]={1,.25f,1,.5f};
    lightfv(0x4003,0x1201,light_color);materialfv(0x0404,0x1201,mat_color);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]>=126&&pixel[0]<=129&&pixel[1]>=62&&pixel[1]<=66&&pixel[2]==0&&pixel[3]>=62&&pixel[3]<=66);
    light_color[0]=0;light_color[2]=1;lightfv(0x4003,0x1201,light_color);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==0&&pixel[2]>250);assert(!get_error());
    source(af,1,&projected_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    /* GLSL version alone must not exclude compatible conventional arrays. */
    /* NormalMatrix is the inverse transpose, including nonuniform scaling. */
    const char* normal_vertex="#version 120\nvarying vec3 n;void main(){gl_Position=ftransform();n=gl_NormalMatrix*vec3(1.0);}\n";
    const char* normal_fragment="#version 120\nvarying vec3 n;void main(){gl_FragColor=vec4(n,1.0);}\n";
    const GLfloat scaled_modelview[]={2,0,0,0,0,4,0,0,0,0,1,0,1,0,0,1};
    load_matrix(scaled_modelview);
    source(av,1,&normal_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    source(af,1,&normal_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]>=126&&pixel[0]<=129&&pixel[1]>=62&&pixel[1]<=66&&pixel[2]>250);assert(!get_error());
    load_matrix(modelview);
    source(av,1,&transformed_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    /* A GLSL 120 loop shares a source line with float assignments in MX Bikes.
       Never cast its int declaration or integer indices into float lvalues. */
    const char* loop_fragment="#version 120\nvoid main(){float scale=0;float sum=0;for(int i=0;i<15;i++){sum+=float(i)*.01;}gl_FragColor=abs(sum-1.05)<.001?vec4(0,1,0,1):vec4(1,0,0,1); }\n";
    source(af,1,&loop_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    const char* conservative_fragment="#version 130\nout vec4 color;void main(){color=vec4(0,1,0,1);}\n";
    source(af,1,&conservative_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(0x0007,0,4,1);
    pixels(10,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);
    pixels(2,8,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[1]<10);assert(!get_error());
    /* Mixed conventional/generic arrays with an original GPU index buffer. */
    const char* mixed_vertex="#version 120\nattribute vec4 tint;varying vec4 vTint;void main(){gl_Position=gl_Vertex;vTint=tint;}\n";
    const char* mixed_fragment="#version 120\nvarying vec4 vTint;void main(){gl_FragColor=vTint;}\n";
    source(av,1,&mixed_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    source(af,1,&mixed_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    LOAD(PFNGLGETATTRIBLOCATIONPROC,mixed_location,"glGetAttribLocation");
    LOAD(PFNGLDRAWRANGEELEMENTSPROC,draw_range,"glDrawRangeElements");
    LOAD(PFNGLDISABLEVERTEXATTRIBARRAYPROC,disable_generic,"glDisableVertexAttribArray");
    GLint tint=mixed_location(ap,"tint");assert(tint>=0);
    const GLfloat indexed_positions[]={0,0,-1,-1,3,-1,-1,3};
    GLfloat tints[]={0,0,0,1,0,1,0,1,0,1,0,1,0,1,0,1};
    const GLushort original_indices[]={0,1,2,3};
    bind_buffer(GL_ARRAY_BUFFER,ab);buffer_data(GL_ARRAY_BUFFER,sizeof(indexed_positions),indexed_positions,GL_STATIC_DRAW);
    legacy_pointer(2,GL_FLOAT,0,0);
    bind_buffer(GL_ARRAY_BUFFER,0);attrib_pointer(tint,4,GL_FLOAT,GL_FALSE,0,tints);enable_attrib(tint);
    bind_buffer(GL_ELEMENT_ARRAY_BUFFER,ib);buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof(original_indices),original_indices,GL_STATIC_DRAW);
    clear(GL_COLOR_BUFFER_BIT);draw_range(GL_TRIANGLES,1,3,3,GL_UNSIGNED_SHORT,(const void*)sizeof(GLushort));
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    for(int i=1;i<4;i++){tints[i*4+1]=0;tints[i*4+2]=1;}
    clear(GL_COLOR_BUFFER_BIT);draw_restart(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,(const void*)sizeof(GLushort));
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[0]<10);assert(!get_error());
    /* A sparse but valid range must never require reading a GPU-only EBO.
       Its immutable storage intentionally omits MAP_READ. */
    LOAD(PFNGLBUFFERSTORAGEEXTPROC,storage,"glBufferStorage");
    const GLfloat wide_positions[64]={0,0,-1,-1,3,-1,-1,3};
    GLfloat wide_tints[128]={0};
    for(int i=0;i<32;i++) {wide_tints[i*4+1]=1;wide_tints[i*4+3]=1;}
    bind_buffer(GL_ARRAY_BUFFER,ab);buffer_data(GL_ARRAY_BUFFER,sizeof(wide_positions),wide_positions,GL_STATIC_DRAW);
    legacy_pointer(2,GL_FLOAT,0,0);
    bind_buffer(GL_ARRAY_BUFFER,0);attrib_pointer(tint,4,GL_FLOAT,GL_FALSE,0,wide_tints);
    GLuint immutable_indices;gen_buffers(1,&immutable_indices);
    bind_buffer(GL_ELEMENT_ARRAY_BUFFER,immutable_indices);
    storage(GL_ELEMENT_ARRAY_BUFFER,sizeof(original_indices),original_indices,0);assert(!get_error());
    clear(GL_COLOR_BUFFER_BIT);draw_range(GL_TRIANGLES,0,31,3,GL_UNSIGNED_SHORT,(const void*)sizeof(GLushort));
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&pixel[0]<10);assert(!get_error());
    disable_generic(tint);
    /* Generic-only interleaved attributes share one packed upload without
       borrowing a stale conventional vertex array or converting integer colors. */
    const char* packed_vertex="#version 330\nlayout(location=0) in vec2 pos;\nlayout(location=3) in uvec4 rgba;\nout vec4 c;\nvoid main(){gl_Position=vec4(pos,0,1);c=vec4(rgba)/255.0;}\n";
    const char* packed_fragment="#version 330\nin vec4 c;\nout vec4 color;\nvoid main(){color=c;}\n";
    source(av,1,&packed_vertex,NULL);compile(av);check_shader(av,get_shader,shader_log);
    source(af,1,&packed_fragment,NULL);compile(af);check_shader(af,get_shader,shader_log);
    link(ap);get_program(ap,GL_LINK_STATUS,&ok);assert(ok);use(ap);
    LOAD(PFNGLVERTEXATTRIBIPOINTERPROC,integer_pointer,"glVertexAttribIPointer");
    LOAD(PFNGLVERTEXATTRIBI4UIPROC,integer_constant,"glVertexAttribI4ui");
    struct PackedInput {GLfloat pos[2];GLubyte color[4];} packed[16]={
        {{0,0},{0,0,0,255}},{{-1,-1},{64,128,255,255}},
        {{3,-1},{64,128,255,255}},{{-1,3},{64,128,255,255}}
    };
    bind_buffer(GL_ARRAY_BUFFER,0);bind_buffer(GL_ELEMENT_ARRAY_BUFFER,0);
    attrib_pointer(0,2,GL_FLOAT,GL_FALSE,sizeof(packed[0]),packed[0].pos);enable_attrib(0);
    integer_pointer(3,4,GL_UNSIGNED_BYTE,sizeof(packed[0]),packed[0].color);enable_attrib(3);
    clear(GL_COLOR_BUFFER_BIT);draw_instanced(GL_TRIANGLES,1,3,1);
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]>=63&&pixel[0]<=65&&pixel[1]>=127&&pixel[1]<=129&&pixel[2]==255);assert(!get_error());
    for(int i=1;i<4;i++){packed[i].color[0]=0;packed[i].color[1]=255;packed[i].color[2]=0;}
    bind_buffer(GL_ELEMENT_ARRAY_BUFFER,immutable_indices);
    clear(GL_COLOR_BUFFER_BIT);draw_range(GL_TRIANGLES,0,15,3,GL_UNSIGNED_SHORT,(const void*)sizeof(GLushort));
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>250&&pixel[0]==0&&pixel[2]==0);assert(!get_error());
    disable_generic(3);integer_constant(3,255,0,255,255);
    clear(GL_COLOR_BUFFER_BIT);draw_range(GL_TRIANGLES,0,15,3,GL_UNSIGNED_SHORT,(const void*)sizeof(GLushort));
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]==255&&pixel[1]==0&&pixel[2]==255);assert(!get_error());
    use(0);delete_program(ap);delete_shader(av);delete_shader(af);
    gd_context_destroy(ctx); assert(gd_context_release());
    assert(gd_runtime_shutdown());
    return 0;
}
