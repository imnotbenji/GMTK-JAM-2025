#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tini_gfx.h"

#include "impl/renderer_impl_opengl.h"

typedef void          GLvoid;
typedef ptrdiff_t     GLintptr;
typedef ptrdiff_t     GLsizeiptr;
typedef unsigned int  GLenum;
typedef unsigned int  GLbitfield;
typedef unsigned char GLubyte;
typedef unsigned char GLboolean;
typedef char          GLchar;
typedef int           GLint;
typedef unsigned int  GLuint;
typedef int           GLsizei;
typedef float         GLfloat;
typedef double        GLdouble;

#define GL_TRUE                          1
#define GL_FALSE                         0
#define GL_NONE                          0
#define GL_ZERO                          0x0000
#define GL_ONE                           0x0001
#define GL_RED                           0x1903
#define GL_BYTE                          0x1400
#define GL_UNSIGNED_BYTE                 0x1401
#define GL_SHORT                         0x1402
#define GL_UNSIGNED_SHORT                0x1403
#define GL_INT                           0x1404
#define GL_UNSIGNED_INT                  0x1405
#define GL_FLOAT                         0x1406
#define GL_BOOL                          0x8B56
#define GL_COMPILE_STATUS                0x8B81
#define GL_LINK_STATUS                   0x8B82
#define GL_VALIDATE_STATUS               0x8B83
#define GL_INFO_LOG_LENGTH               0x8B84
#define GL_COLOR_BUFFER_BIT              0x4000
#define GL_DEPTH_BUFFER_BIT              0x0100
#define GL_STENCIL_BUFFER_BIT            0x0400
#define GL_TEXTURE0                      0x84C0
#define GL_TEXTURE_2D                    0x0DE1
#define GL_TEXTURE_CUBE_MAP              0x8513
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X   0x8515
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_X   0x8516
#define GL_TEXTURE_CUBE_MAP_POSITIVE_Y   0x8517
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Y   0x8518
#define GL_TEXTURE_CUBE_MAP_POSITIVE_Z   0x8519
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Z   0x851A
#define GL_TEXTURE_WRAP_S                0x2802
#define GL_TEXTURE_WRAP_T                0x2803
#define GL_TEXTURE_WRAP_R                0x8072
#define GL_TEXTURE_MAG_FILTER            0x2800
#define GL_TEXTURE_MIN_FILTER            0x2801
#define GL_NEAREST                       0x2600
#define GL_LINEAR                        0x2601
#define GL_NEAREST_MIPMAP_NEAREST        0x2700
#define GL_LINEAR_MIPMAP_NEAREST         0x2701
#define GL_NEAREST_MIPMAP_LINEAR         0x2702
#define GL_LINEAR_MIPMAP_LINEAR          0x2703
#define GL_R8                            0x8229
#define GL_RGB                           0x1907
#define GL_RGBA                          0x1908
#define GL_RGBA8                         0x8058
#define GL_RGBA16F                       0x881A
#define GL_RGBA32F                       0x8814
#define GL_REPEAT                        0x2901
#define GL_CLAMP_TO_EDGE                 0x812F
#define GL_CLAMP_TO_BORDER               0x812D
#define GL_MIRRORED_REPEAT               0x8370
#define GL_FRONT_AND_BACK                0x0408
#define GL_LINE                          0x1B01
#define GL_FILL                          0x1B02
#define GL_POINTS                        0x0000
#define GL_LINES                         0x0001
#define GL_TRIANGLES                     0x0004
#define GL_TRIANGLE_STRIP                0x0005
#define GL_QUADS                         0x0007
#define GL_FRAGMENT_SHADER               0x8B30
#define GL_VERTEX_SHADER                 0x8B31
#define GL_ARRAY_BUFFER                  0x8892
#define GL_ELEMENT_ARRAY_BUFFER          0x8893
#define GL_TEXTURE_BUFFER                0x8C2A
#define GL_DYNAMIC_DRAW                  0x88E8
#define GL_STATIC_DRAW                   0x88E4
#define GL_FRAMEBUFFER                   0x8D40
#define GL_FRAMEBUFFER_BINDING           0x8CA6
#define GL_FRAMEBUFFER_COMPLETE          0x8CD5
#define GL_READ_FRAMEBUFFER              0x8CA8
#define GL_DRAW_FRAMEBUFFER              0x8CA9
#define GL_COLOR_ATTACHMENT0             0x8CE0
#define GL_DEPTH_ATTACHMENT              0x8D00
#define GL_DEPTH_COMPONENT               0x1902
#define GL_DEPTH_COMPONENT16             0x81A5
#define GL_DEPTH_COMPONENT24             0x81A6
#define GL_DEPTH_COMPONENT32             0x81A7
#define GL_DEPTH_COMPONENT32F            0x8CAC
#define GL_STENCIL_ATTACHMENT            0x8D20
#define GL_DEPTH_STENCIL                 0x84F9
#define GL_STENCIL_INDEX                 0x1901
#define GL_STENCIL_INDEX8                0x8D48
#define GL_UNSIGNED_INT_24_8             0x84FA
#define GL_DEPTH24_STENCIL8              0x88F0
#define GL_DEPTH_STENCIL_ATTACHMENT      0x821A
#define GL_TEXTURE_COMPARE_MODE          0x884C
#define GL_COMPARE_REF_TO_TEXTURE        0x884E
#define GL_TEXTURE_BORDER_COLOR          0x1004
#define GL_SCISSOR_TEST                  0x0C11
#define GL_CULL_FACE                     0x0B44
#define GL_FRONT                         0x0404
#define GL_BACK                          0x0405
#define GL_BLEND                         0x0BE2
#define GL_FUNC_ADD                      0x8006
#define GL_FUNC_REVERSE_SUBTRACT         0x800B
#define GL_SRC_ALPHA                     0x0302
#define GL_ONE_MINUS_SRC_ALPHA           0x0303
#define GL_DEPTH_TEST                    0x0B71
#define GL_NEVER                         0x0200
#define GL_LESS                          0x0201
#define GL_EQUAL                         0x0202
#define GL_LEQUAL                        0x0203
#define GL_GREATER                       0x0204
#define GL_NOTEQUAL                      0x0205
#define GL_GEQUAL                        0x0206
#define GL_ALWAYS                        0x0207
#define GL_NO_ERROR                      0x0000
#define GL_INVALID_ENUM                  0x0500
#define GL_INVALID_VALUE                 0x0501
#define GL_INVALID_OPERATION             0x0502
#define GL_STACK_OVERFLOW                0x0503
#define GL_STACK_UNDERFLOW               0x0504
#define GL_OUT_OF_MEMORY                 0x0505
#define GL_INVALID_FRAMEBUFFER_OPERATION 0x0506
#define GL_VENDOR                        0x1F00
#define GL_RENDERER                      0x1F01
#define GL_VERSION                       0x1F02
#define GL_SHADING_LANGUAGE_VERSION      0x8B8C

typedef void *(*GLLoadFunc)(const char *name);
typedef const GLenum (*GLGETERRORPROC)(void);
typedef const GLubyte *(*GLGETSTRINGPROC)(GLenum name);
typedef void (*GLGETSHADERINFOLOGPROC)(GLuint shader, GLsizei maxLength, GLsizei *length, GLchar *infoLog);
typedef void (*GLGETPROGRAMINFOLOGPROC)(GLuint program, GLsizei maxLength, GLsizei *length, GLchar *infoLog);
typedef void (*GLENABLEPROC)(GLenum mode);
typedef void (*GLDISABLEPROC)(GLenum mode);
typedef void (*GLCLEARPROC)(GLenum mask);
typedef void (*GLCLEARCOLORPROC)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void (*GLCLEARDEPTHPROC)(GLdouble depth);
typedef void (*GLVIEWPORTPROC)(GLint x, GLint y, GLint width, GLint height);
typedef void (*GLSCISSORPROC)(GLint x, GLint y, GLsizei width, GLsizei height);
typedef void (*GLDRAWELEMENTSPROC)(GLenum mode, GLint count, GLenum type, void *indices);
typedef void (*GLDRAWELEMENTSINSTANCEDPROC)(GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount);
typedef void (*GLDRAWARRAYSPROC)(GLenum mode, GLint first, GLsizei count);
typedef void (*GLDRAWARRAYSINSTANCEDPROC)(GLenum mode, GLint first, GLsizei count, GLsizei instancecount);
typedef void (*GLGENVERTEXARRAYSPROC)(GLint n, GLuint *arrays);
typedef void (*GLBINDVERTEXARRAYPROC)(GLuint id);
typedef void (*GLGENBUFFERSPROC)(GLint n, GLuint *arrays);
typedef void (*GLBINDBUFFERPROC)(GLenum target, GLuint buffer);
typedef void (*GLBUFFERDATAPROC)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
typedef void (*GLTEXBUFFERPROC)(GLenum target, GLenum internalformat, GLuint buffer);
typedef void (*GLBUFFERSUBDATAPROC)(GLenum target, GLintptr offset, GLsizeiptr size, const void *data);
typedef void (*GLDELETEBUFFERSPROC)(GLint n, GLuint *buffers);
typedef void (*GLDELETEVERTEXARRAYSPROC)(GLint n, GLuint *arrays);
typedef void (*GLENABLEVERTEXATTRIBARRAYPROC)(GLuint location);
typedef void (*GLVERTEXATTRIBPOINTERPROC)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLint stride, const void *pointer);
typedef void (*GLVERTEXATTRIBIPOINTERPROC)(GLuint index, GLint size, GLenum type, GLsizei stride, const void *pointer);
typedef void (*GLVERTEXATTRIBDIVISORPROC)(GLuint index, GLuint divisor);
typedef void (*GLGENTEXTURESPROC)(GLint n, void *textures);
typedef void (*GLGENERATEMIPMAPPROC)(GLenum target);
typedef void (*GLTEXIMAGE2DPROC)(GLenum target, GLint level, GLenum internalFormat, GLint width, GLint height, GLint border, GLenum format, GLenum type, const void *pixels);
typedef void (*GLTEXPARAMETERIPROC)(GLenum target, GLenum name, GLint param);
typedef void (*GLTEXPARAMETERFVPROC)(GLenum target, GLenum name, GLfloat *param);
typedef void (*GLACTIVETEXTUREPROC)(GLuint id);
typedef void (*GLBINDTEXTUREPROC)(GLenum target, GLuint id);
typedef void (*GLDELETETEXTURESPROC)(GLint n, GLuint *textures);
typedef GLuint (*GLCREATESHADERPROC)(GLenum type);
typedef void (*GLATTACHSHADERPROC)(GLuint program, GLuint shader);
typedef void (*GLDELETESHADERPROC)(GLuint shader);
typedef void (*GLSHADERSOURCEPROC)(GLuint shader, GLsizei count, const GLchar **string, const GLint *length);
typedef void (*GLCOMPILESHADERPROC)(GLuint shader);
typedef void (*GLGETSHADERIVPROC)(GLuint shader, GLenum pname, GLint *result);
typedef GLuint (*GLCREATEPROGRAMPROC)();
typedef void (*GLDELETEPROGRAMPROC)(GLuint program);
typedef void (*GLLINKPROGRAMPROC)(GLuint program);
typedef void (*GLVALIDATEPROGRAMPROC)(GLuint pipeline);
typedef void (*GLUSEPROGRAMPROC)(GLuint program);
typedef void (*GLGETPROGRAMIVPROC)(GLuint program, GLenum pname, GLint *params);
typedef GLint (*GLGETUNIFORMLOCATIONPROC)(GLuint program, const GLchar *name);
typedef void (*GLUNIFORM1IPROC)(GLint location, GLint v0);
typedef void (*GLUNIFORM1FPROC)(GLint location, GLfloat v0);
typedef void (*GLUNIFORM2FPROC)(GLint location, GLfloat v0, GLfloat v1);
typedef void (*GLUNIFORM3FPROC)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void (*GLUNIFORM4FPROC)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void (*GLUNIFORM1IVPROC)(GLint location, GLsizei count, const GLint *value);
typedef void (*GLUNIFORM1FVPROC)(GLint location, GLsizei count, const GLfloat *value);
typedef void (*GLUNIFORM2FVPROC)(GLint location, GLsizei count, const GLfloat *value);
typedef void (*GLUNIFORM3FVPROC)(GLint location, GLsizei count, const GLfloat *value);
typedef void (*GLUNIFORM4FVPROC)(GLint location, GLsizei count, const GLfloat *value);
typedef void (*GLUNIFORMMATRIX4FVPROC)(GLint location, GLint count, GLboolean transpose, const GLfloat *value);
typedef void (*GLCULLFACEPROC)(GLenum mode);
typedef void (*GLBLENDFUNCSEPARATEPROC)(GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
typedef void (*GLBLENDEQUATIONSEPARATEPROC)(GLenum modeRGB, GLenum modeAlpha);
typedef void (*GLDEPTHMASKPROC)(GLboolean enabled);
typedef void (*GLDEPTHFUNCPROC)(GLenum func);
typedef void (*GLPOLYGONMODE)(GLenum face, GLenum mode);
typedef void (*GLCOLORMASKPROC)(GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
typedef void (*GLPOLYGONMODEPROC)(GLenum face, GLenum mode);
typedef void (*GLGENFRAMEBUFFERSPROC)(GLint n, void *textures);
typedef void (*GLFRAMEBUFFERTEXTURE2DPROC)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef const GLenum (*GLCHECKFRAMEBUFFERSTATUSPROC)(GLenum target);
typedef void (*GLBINDFRAMEBUFFERPROC)(GLenum target, GLuint id);
typedef void (*GLDELETEFRAMEBUFFERSPROC)(GLint n, GLuint *textures);
typedef void (*GLDRAWBUFFERPROC)(GLenum buf);
typedef void (*GLREADBUFFERPROC)(GLenum mode);
typedef void (*GLDRAWBUFFERSPROC)(GLsizei n, const GLenum *bufs);
typedef void (*GLBLITFRAMEBUFFERPROC)(GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
typedef GLuint (*GLGETUNIFORMBLOCKINDEXPROC)(GLuint program, const GLchar *uniformBlockName);
typedef void (*GLUNIFORMBLOCKBINDINGPROC)(GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding);
typedef void (*GLBINDBUFFERRANGEPROC)(GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size);

static GLGETERRORPROC                gl_glGetError;
static GLGETSHADERINFOLOGPROC        gl_glGetShaderInfoLog;
static GLGETPROGRAMINFOLOGPROC       gl_glGetProgramInfoLog;
static GLENABLEPROC                  gl_glEnable;
static GLDISABLEPROC                 gl_glDisable;
static GLCLEARPROC                   gl_glClear;
static GLCLEARCOLORPROC              gl_glClearColor;
static GLCLEARDEPTHPROC              gl_glClearDepth;
static GLVIEWPORTPROC                gl_glViewport;
static GLSCISSORPROC                 gl_glScissor;
static GLDRAWELEMENTSPROC            gl_glDrawElements;
static GLDRAWELEMENTSINSTANCEDPROC   gl_glDrawElementsInstanced;
static GLDRAWARRAYSPROC              gl_glDrawArrays;
static GLDRAWARRAYSINSTANCEDPROC     gl_glDrawArraysInstanced;
static GLGENVERTEXARRAYSPROC         gl_glGenVertexArrays;
static GLBINDVERTEXARRAYPROC         gl_glBindVertexArray;
static GLGENBUFFERSPROC              gl_glGenBuffers;
static GLBINDBUFFERPROC              gl_glBindBuffer;
static GLBUFFERDATAPROC              gl_glBufferData;
static GLTEXBUFFERPROC               gl_glTexBuffer;
static GLBUFFERSUBDATAPROC           gl_glBufferSubData;
static GLDELETEBUFFERSPROC           gl_glDeleteBuffers;
static GLDELETEVERTEXARRAYSPROC      gl_glDeleteVertexArrays;
static GLENABLEVERTEXATTRIBARRAYPROC gl_glEnableVertexAttribArray;
static GLVERTEXATTRIBPOINTERPROC     gl_glVertexAttribPointer;
static GLVERTEXATTRIBIPOINTERPROC    gl_glVertexAttribIPointer;
static GLVERTEXATTRIBDIVISORPROC     gl_glVertexAttribDivisor;
static GLGENTEXTURESPROC             gl_glGenTextures;
static GLGENERATEMIPMAPPROC          gl_glGenerateMipmap;
static GLTEXIMAGE2DPROC              gl_glTexImage2D;
static GLTEXPARAMETERIPROC           gl_glTexParameteri;
static GLTEXPARAMETERFVPROC          gl_glTexParameterfv;
static GLACTIVETEXTUREPROC           gl_glActiveTexture;
static GLBINDTEXTUREPROC             gl_glBindTexture;
static GLDELETETEXTURESPROC          gl_glDeleteTextures;
static GLCREATESHADERPROC            gl_glCreateShader;
static GLATTACHSHADERPROC            gl_glAttachShader;
static GLDELETESHADERPROC            gl_glDeleteShader;
static GLSHADERSOURCEPROC            gl_glShaderSource;
static GLCOMPILESHADERPROC           gl_glCompileShader;
static GLGETSHADERIVPROC             gl_glGetShaderiv;
static GLCREATEPROGRAMPROC           gl_glCreateProgram;
static GLDELETEPROGRAMPROC           gl_glDeleteProgram;
static GLLINKPROGRAMPROC             gl_glLinkProgram;
static GLVALIDATEPROGRAMPROC         gl_glValidateProgram;
static GLUSEPROGRAMPROC              gl_glUseProgram;
static GLGETPROGRAMIVPROC            gl_glGetProgramiv;
static GLGETUNIFORMLOCATIONPROC      gl_glGetUniformLocation;
static GLUNIFORM1IPROC               gl_glUniform1i;
static GLUNIFORM1FPROC               gl_glUniform1f;
static GLUNIFORM2FPROC               gl_glUniform2f;
static GLUNIFORM3FPROC               gl_glUniform3f;
static GLUNIFORM4FPROC               gl_glUniform4f;
static GLUNIFORM1IVPROC              gl_glUniform1iv;
static GLUNIFORM1FVPROC              gl_glUniform1fv;
static GLUNIFORM2FVPROC              gl_glUniform2fv;
static GLUNIFORM3FVPROC              gl_glUniform3fv;
static GLUNIFORM4FVPROC              gl_glUniform4fv;
static GLUNIFORMMATRIX4FVPROC        gl_glUniformMatrix4fv;
static GLCULLFACEPROC                gl_glCullFace;
static GLBLENDFUNCSEPARATEPROC       gl_glBlendFuncSeparate;
static GLBLENDEQUATIONSEPARATEPROC   gl_glBlendEquationSeparate;
static GLDEPTHMASKPROC               gl_glDepthMask;
static GLDEPTHFUNCPROC               gl_glDepthFunc;
static GLPOLYGONMODE                 gl_glPolygonMode;
static GLGENFRAMEBUFFERSPROC         gl_glGenFramebuffers;
static GLFRAMEBUFFERTEXTURE2DPROC    gl_glFramebufferTexture2D;
static GLCHECKFRAMEBUFFERSTATUSPROC  gl_glCheckFramebufferStatus;
static GLBINDFRAMEBUFFERPROC         gl_glBindFramebuffer;
static GLDELETEFRAMEBUFFERSPROC      gl_glDeleteFramebuffers;
static GLDRAWBUFFERPROC              gl_glDrawBuffer;
static GLREADBUFFERPROC              gl_glReadBuffer;
static GLDRAWBUFFERSPROC             gl_glDrawBuffers;
static GLBLITFRAMEBUFFERPROC         gl_glBlitFramebuffer;
static GLGETUNIFORMBLOCKINDEXPROC    gl_glGetUniformBlockIndex;
static GLUNIFORMBLOCKBINDINGPROC     gl_glUniformBlockBinding;
static GLBINDBUFFERRANGEPROC         gl_glBindBufferRange;

#ifdef DEBUG
#define GL_CALL(fn)                  \
    do {                             \
        errors_clear();              \
        fn;                          \
        errors_check(#fn, __LINE__); \
    } while (0)

#define GL_CALL_RETURN(fn) (errors_clear(), errors_check(#fn, __LINE__), fn)
#else
#define GL_CALL(x)        x;
#define GL_CALL_RETURN(x) (x);
#endif

#define glGetError                     gl_glGetError
#define glGetShaderInfoLog(...)        GL_CALL(gl_glGetShaderInfoLog(__VA_ARGS__))
#define glGetProgramInfoLog(...)       GL_CALL(gl_glGetProgramInfoLog(__VA_ARGS__))
#define glEnable(...)                  GL_CALL(gl_glEnable(__VA_ARGS__))
#define glDisable(...)                 GL_CALL(gl_glDisable(__VA_ARGS__))
#define glClear(...)                   GL_CALL(gl_glClear(__VA_ARGS__))
#define glClearColor(...)              GL_CALL(gl_glClearColor(__VA_ARGS__))
#define glClearDepth(...)              GL_CALL(gl_glClearDepth(__VA_ARGS__))
#define glViewport(...)                GL_CALL(gl_glViewport(__VA_ARGS__))
#define glScissor(...)                 GL_CALL(gl_glScissor(__VA_ARGS__))
#define glDrawElements(...)            GL_CALL(gl_glDrawElements(__VA_ARGS__))
#define glDrawElementsInstanced(...)   GL_CALL(gl_glDrawElementsInstanced(__VA_ARGS__))
#define glDrawArrays(...)              GL_CALL(gl_glDrawArrays(__VA_ARGS__))
#define glDrawArraysInstanced(...)     GL_CALL(gl_glDrawArraysInstanced(__VA_ARGS__))
#define glGenVertexArrays(...)         GL_CALL(gl_glGenVertexArrays(__VA_ARGS__))
#define glBindVertexArray(...)         GL_CALL(gl_glBindVertexArray(__VA_ARGS__))
#define glGenBuffers(...)              GL_CALL(gl_glGenBuffers(__VA_ARGS__))
#define glBindBuffer(...)              GL_CALL(gl_glBindBuffer(__VA_ARGS__))
#define glBufferData(...)              GL_CALL(gl_glBufferData(__VA_ARGS__))
#define glTexBuffer(...)               GL_CALL(gl_glTexBuffer(__VA_ARGS__))
#define glBufferSubData(...)           GL_CALL(gl_glBufferSubData(__VA_ARGS__))
#define glDeleteBuffers(...)           GL_CALL(gl_glDeleteBuffers(__VA_ARGS__))
#define glDeleteVertexArrays(...)      GL_CALL(gl_glDeleteVertexArrays(__VA_ARGS__))
#define glEnableVertexAttribArray(...) GL_CALL(gl_glEnableVertexAttribArray(__VA_ARGS__))
#define glVertexAttribPointer(...)     GL_CALL(gl_glVertexAttribPointer(__VA_ARGS__))
#define glVertexAttribIPointer(...)    GL_CALL(gl_glVertexAttribIPointer(__VA_ARGS__))
#define glVertexAttribDivisor(...)     GL_CALL(gl_glVertexAttribDivisor(__VA_ARGS__))
#define glCreateShader(...)            GL_CALL_RETURN(gl_glCreateShader(__VA_ARGS__))
#define glGenTextures(...)             GL_CALL(gl_glGenTextures(__VA_ARGS__))
#define glGenerateMipmap(...)          GL_CALL(gl_glGenerateMipmap(__VA_ARGS__))
#define glTexImage2D(...)              GL_CALL(gl_glTexImage2D(__VA_ARGS__))
#define glTexParameteri(...)           GL_CALL(gl_glTexParameteri(__VA_ARGS__))
#define glTexParameterfv(...)          GL_CALL(gl_glTexParameterfv(__VA_ARGS__))
#define glActiveTexture(...)           GL_CALL(gl_glActiveTexture(__VA_ARGS__))
#define glBindTexture(...)             GL_CALL(gl_glBindTexture(__VA_ARGS__))
#define glDeleteTextures(...)          GL_CALL(gl_glDeleteTextures(__VA_ARGS__))
#define glAttachShader(...)            GL_CALL(gl_glAttachShader(__VA_ARGS__))
#define glDeleteShader(...)            GL_CALL(gl_glDeleteShader(__VA_ARGS__))
#define glShaderSource(...)            GL_CALL(gl_glShaderSource(__VA_ARGS__))
#define glCompileShader(...)           GL_CALL(gl_glCompileShader(__VA_ARGS__))
#define glGetShaderiv(...)             GL_CALL(gl_glGetShaderiv(__VA_ARGS__))
#define glCreateProgram(...)           GL_CALL_RETURN(gl_glCreateProgram(__VA_ARGS__))
#define glDeleteProgram(...)           GL_CALL(gl_glDeleteProgram(__VA_ARGS__))
#define glLinkProgram(...)             GL_CALL(gl_glLinkProgram(__VA_ARGS__))
#define glValidateProgram(...)         GL_CALL(gl_glValidateProgram(__VA_ARGS__))
#define glUseProgram(...)              GL_CALL(gl_glUseProgram(__VA_ARGS__))
#define glGetProgramiv(...)            GL_CALL(gl_glGetProgramiv(__VA_ARGS__))
#define glGetUniformLocation(...)      GL_CALL_RETURN(gl_glGetUniformLocation(__VA_ARGS__))
#define glUniform1i(...)               GL_CALL(gl_glUniform1i(__VA_ARGS__))
#define glUniform1f(...)               GL_CALL(gl_glUniform1f(__VA_ARGS__))
#define glUniform2f(...)               GL_CALL(gl_glUniform2f(__VA_ARGS__))
#define glUniform3f(...)               GL_CALL(gl_glUniform3f(__VA_ARGS__))
#define glUniform4f(...)               GL_CALL(gl_glUniform4f(__VA_ARGS__))
#define glUniform1iv(...)              GL_CALL(gl_glUniform1iv(__VA_ARGS__))
#define glUniform1fv(...)              GL_CALL(gl_glUniform1fv(__VA_ARGS__))
#define glUniform2fv(...)              GL_CALL(gl_glUniform2fv(__VA_ARGS__))
#define glUniform3fv(...)              GL_CALL(gl_glUniform3fv(__VA_ARGS__))
#define glUniform4fv(...)              GL_CALL(gl_glUniform4fv(__VA_ARGS__))
#define glUniformMatrix4fv(...)        GL_CALL(gl_glUniformMatrix4fv(__VA_ARGS__))
#define glCullFace(...)                GL_CALL(gl_glCullFace(__VA_ARGS__))
#define glBlendFuncSeparate(...)       GL_CALL(gl_glBlendFuncSeparate(__VA_ARGS__))
#define glBlendEquationSeparate(...)   GL_CALL(gl_glBlendEquationSeparate(__VA_ARGS__))
#define glDepthMask(...)               GL_CALL(gl_glDepthMask(__VA_ARGS__))
#define glDepthFunc(...)               GL_CALL(gl_glDepthFunc(__VA_ARGS__))
#define glPolygonMode(...)             GL_CALL(gl_glPolygonMode(__VA_ARGS__))
#define glGenFramebuffers(...)         GL_CALL(gl_glGenFramebuffers(__VA_ARGS__))
#define glFramebufferTexture2D(...)    GL_CALL(gl_glFramebufferTexture2D(__VA_ARGS__))
#define glCheckFramebufferStatus(...)  GL_CALL(gl_glCheckFramebufferStatus(__VA_ARGS__))
#define glBindFramebuffer(...)         GL_CALL(gl_glBindFramebuffer(__VA_ARGS__))
#define glDeleteFramebuffers(...)      GL_CALL(gl_glDeleteFramebuffers(__VA_ARGS__))
#define glDrawBuffer(...)              GL_CALL(gl_glDrawBuffer(__VA_ARGS__))
#define glReadBuffer(...)              GL_CALL(gl_glReadBuffer(__VA_ARGS__))
#define glDrawBuffers(...)             GL_CALL(gl_glDrawBuffers(__VA_ARGS__))
#define glBlitFramebuffer(...)         GL_CALL(gl_glBlitFramebuffer(__VA_ARGS__))
#define glGetUniformBlockIndex(...)    GL_CALL_RETURN(gl_glGetUniformBlockIndex(__VA_ARGS__))
#define glUniformBlockBinding(...)     GL_CALL(gl_glUniformBlockBinding(__VA_ARGS__))
#define glBindBufferRange(...)         GL_CALL(gl_glBindBufferRange(__VA_ARGS__))

typedef struct gl_state_t
{
    float clear_r;
    float clear_g;
    float clear_b;
    float clear_a;

    bool scissor_enabled;
    int  scissor_x;
    int  scissor_y;
    int  scissor_width;
    int  scissor_height;
    int  viewport_x;
    int  viewport_y;
    int  viewport_width;
    int  viewport_height;

    bool      cull_enabled;
    GLenum    cull_face;
    bool      blend_enabled;
    GLenum    blend_color_equation;
    GLenum    blend_alpha_equation;
    GLenum    blend_color_src;
    GLenum    blend_color_dst;
    GLenum    blend_alpha_src;
    GLenum    blend_alpha_dst;
    bool      depth_enabled;
    GLenum    depth_func;
    GLboolean depth_mask;
    GLenum    polygon_mode;

    tini_gfx_shader_t        program;
    tini_gfx_vertex_layout_t vertex_array;
    tini_gfx_index_buffer_t  index_buffer;
    tini_gfx_vertex_buffer_t vertex_buffer;
    tini_gfx_frame_buffer_t  frame_buffer;

    GLint              active_texture;
    tini_gfx_texture_t textures[16];
} gl_state_t;

static gl_state_t     gl_state   = {0};
static tini_gfx_ctx_t gl_gfx_ctx = {0};

static void errors_clear(void) { while (glGetError() != GL_NO_ERROR); }

static const char *errors_get_string(GLenum error)
{
    switch (error)
    {
        case GL_NO_ERROR: return "GL_NO_ERROR";
        case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
        case GL_STACK_OVERFLOW: return "GL_STACK_OVERFLOW";
        case GL_STACK_UNDERFLOW: return "GL_STACK_UNDERFLOW";
        case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
        default: return "INVALID ERROR CODE";
    }
}

static bool errors_check(const char *fn, uint32_t line)
{
    GLenum error = GL_NO_ERROR;

    while ((error = glGetError()) != GL_NO_ERROR)
    {
        printf("%s, %s, %d\n", errors_get_string(error), fn, (int)line);
        return false;
    }

    return true;
}

static void renderer_impl_opengl_clear(tini_gfx_clear_t clear, float r, float g, float b, float a);
static void renderer_impl_opengl_scissor(int x, int y, int width, int height);
static void renderer_impl_opengl_viewport(int x, int y, int width, int height);
static void renderer_impl_opengl_cull(tini_gfx_cull_t cull);
static void renderer_impl_opengl_blend(tini_gfx_blend_t blend);
static void renderer_impl_opengl_depth(tini_gfx_depth_t depth, bool write);
static void renderer_impl_opengl_polygon(tini_gfx_polygon_t polygon);

static tini_gfx_shader_t        renderer_impl_opengl_shader_new(const tini_gfx_shader_desc_t *desc);
static tini_gfx_uniform_t       renderer_impl_opengl_uniform_new(const tini_gfx_uniform_desc_t *desc);
static tini_gfx_texture_t       renderer_impl_opengl_texture_new(const tini_gfx_texture_desc_t *desc);
static tini_gfx_cubemap_t       renderer_impl_opengl_cubemap_new(const tini_gfx_cubemap_desc_t *desc);
static tini_gfx_index_buffer_t  renderer_impl_opengl_index_buffer_new(const tini_gfx_index_buffer_desc_t *desc);
static tini_gfx_vertex_buffer_t renderer_impl_opengl_vertex_buffer_new(const tini_gfx_vertex_buffer_desc_t *desc);
static tini_gfx_vertex_layout_t renderer_impl_opengl_vertex_layout_new(const tini_gfx_vertex_layout_desc_t *desc);
static tini_gfx_frame_buffer_t  renderer_impl_opengl_frame_buffer_new(const tini_gfx_frame_buffer_desc_t *desc);

static void renderer_impl_opengl_shader_free(tini_gfx_shader_t shader);
static void renderer_impl_opengl_texture_free(tini_gfx_texture_t texture);
static void renderer_impl_opengl_index_buffer_free(tini_gfx_index_buffer_t index_buffer);
static void renderer_impl_opengl_vertex_buffer_free(tini_gfx_vertex_buffer_t vertex_buffer);
static void renderer_impl_opengl_vertex_layout_free(tini_gfx_vertex_layout_t vertex_layout);
static void renderer_impl_opengl_frame_buffer_free(tini_gfx_frame_buffer_t frame_buffer);

static void renderer_impl_opengl_shader_bind(tini_gfx_shader_t shader);
static void renderer_impl_opengl_texture_bind(tini_gfx_texture_t texture, GLuint slot);
static void renderer_impl_opengl_cubemap_bind(tini_gfx_cubemap_t cubemap, GLuint slot);
static void renderer_impl_opengl_index_buffer_bind(tini_gfx_index_buffer_t index_buffer);
static void renderer_impl_opengl_vertex_buffer_bind(tini_gfx_vertex_buffer_t vertex_buffer);
static void renderer_impl_opengl_vertex_layout_bind(tini_gfx_vertex_layout_t vertex_layout);
static void renderer_impl_opengl_frame_buffer_bind(tini_gfx_frame_buffer_t frame_buffer);
static void renderer_impl_opengl_render_target_bind(const tini_gfx_render_target_t *render_target);

static void renderer_impl_opengl_uniform_update(tini_gfx_uniform_t uniform, tini_gfx_uniform_type_t type, size_t count, const void *data);
static void renderer_impl_opengl_index_buffer_update(tini_gfx_index_buffer_t index_buffer, ptrdiff_t offset, size_t size, const void *data);
static void renderer_impl_opengl_vertex_buffer_update(tini_gfx_vertex_buffer_t vertex_buffer, ptrdiff_t offset, size_t size, const void *data);

static void renderer_impl_opengl_frame_buffer_copy(tini_gfx_frame_buffer_t from, tini_gfx_frame_buffer_t to, int src[4], int dst[4], tini_gfx_attachment_type_t attachments);

static void renderer_impl_opengl_draw_arrays(const tini_gfx_draw_arrays_t *draw);
static void renderer_impl_opengl_draw_indexed(const tini_gfx_draw_indexed_t *indexed);
static void renderer_impl_opengl_draw_indirect(const tini_gfx_draw_indirect_t *indirect);

tini_gfx_ctx_t *renderer_impl_opengl_new(void *user_data)
{
    void *(*fn)(const char *) = user_data;

    gl_glGetError                = (GLGETERRORPROC)fn("glGetError");
    gl_glGetShaderInfoLog        = (GLGETSHADERINFOLOGPROC)fn("glGetShaderInfoLog");
    gl_glGetProgramInfoLog       = (GLGETPROGRAMINFOLOGPROC)fn("glGetProgramInfoLog");
    gl_glEnable                  = (GLENABLEPROC)fn("glEnable");
    gl_glDisable                 = (GLDISABLEPROC)fn("glDisable");
    gl_glClear                   = (GLCLEARPROC)fn("glClear");
    gl_glClearColor              = (GLCLEARCOLORPROC)fn("glClearColor");
    gl_glClearDepth              = (GLCLEARDEPTHPROC)fn("glClearDepth");
    gl_glViewport                = (GLVIEWPORTPROC)fn("glViewport");
    gl_glScissor                 = (GLSCISSORPROC)fn("glScissor");
    gl_glDrawElements            = (GLDRAWELEMENTSPROC)fn("glDrawElements");
    gl_glDrawElementsInstanced   = (GLDRAWELEMENTSINSTANCEDPROC)fn("glDrawElementsInstanced");
    gl_glDrawArrays              = (GLDRAWARRAYSPROC)fn("glDrawArrays");
    gl_glDrawArraysInstanced     = (GLDRAWARRAYSINSTANCEDPROC)fn("glDrawArraysInstanced");
    gl_glGenVertexArrays         = (GLGENVERTEXARRAYSPROC)fn("glGenVertexArrays");
    gl_glBindVertexArray         = (GLBINDVERTEXARRAYPROC)fn("glBindVertexArray");
    gl_glGenBuffers              = (GLGENBUFFERSPROC)fn("glGenBuffers");
    gl_glBindBuffer              = (GLBINDBUFFERPROC)fn("glBindBuffer");
    gl_glBufferData              = (GLBUFFERDATAPROC)fn("glBufferData");
    gl_glTexBuffer               = (GLTEXBUFFERPROC)fn("glTexBuffer");
    gl_glBufferSubData           = (GLBUFFERSUBDATAPROC)fn("glBufferSubData");
    gl_glDeleteBuffers           = (GLDELETEBUFFERSPROC)fn("glDeleteBuffers");
    gl_glDeleteVertexArrays      = (GLDELETEVERTEXARRAYSPROC)fn("glDeleteVertexArrays");
    gl_glEnableVertexAttribArray = (GLENABLEVERTEXATTRIBARRAYPROC)fn("glEnableVertexAttribArray");
    gl_glVertexAttribPointer     = (GLVERTEXATTRIBPOINTERPROC)fn("glVertexAttribPointer");
    gl_glVertexAttribIPointer    = (GLVERTEXATTRIBIPOINTERPROC)fn("glVertexAttribIPointer");
    gl_glVertexAttribDivisor     = (GLVERTEXATTRIBDIVISORPROC)fn("glVertexAttribDivisor");
    gl_glGenTextures             = (GLGENTEXTURESPROC)fn("glGenTextures");
    gl_glGenerateMipmap          = (GLGENERATEMIPMAPPROC)fn("glGenerateMipmap");
    gl_glTexImage2D              = (GLTEXIMAGE2DPROC)fn("glTexImage2D");
    gl_glTexParameteri           = (GLTEXPARAMETERIPROC)fn("glTexParameteri");
    gl_glTexParameterfv          = (GLTEXPARAMETERFVPROC)fn("glTexParameterfv");
    gl_glActiveTexture           = (GLACTIVETEXTUREPROC)fn("glActiveTexture");
    gl_glBindTexture             = (GLBINDTEXTUREPROC)fn("glBindTexture");
    gl_glDeleteTextures          = (GLDELETETEXTURESPROC)fn("glDeleteTextures");
    gl_glCreateShader            = (GLCREATESHADERPROC)fn("glCreateShader");
    gl_glAttachShader            = (GLATTACHSHADERPROC)fn("glAttachShader");
    gl_glDeleteShader            = (GLDELETESHADERPROC)fn("glDeleteShader");
    gl_glShaderSource            = (GLSHADERSOURCEPROC)fn("glShaderSource");
    gl_glCompileShader           = (GLCOMPILESHADERPROC)fn("glCompileShader");
    gl_glGetShaderiv             = (GLGETSHADERIVPROC)fn("glGetShaderiv");
    gl_glCreateProgram           = (GLCREATEPROGRAMPROC)fn("glCreateProgram");
    gl_glDeleteProgram           = (GLDELETEPROGRAMPROC)fn("glDeleteProgram");
    gl_glLinkProgram             = (GLLINKPROGRAMPROC)fn("glLinkProgram");
    gl_glValidateProgram         = (GLVALIDATEPROGRAMPROC)fn("glValidateProgram");
    gl_glUseProgram              = (GLUSEPROGRAMPROC)fn("glUseProgram");
    gl_glGetProgramiv            = (GLGETPROGRAMIVPROC)fn("glGetProgramiv");
    gl_glGetUniformLocation      = (GLGETUNIFORMLOCATIONPROC)fn("glGetUniformLocation");
    gl_glUniform1i               = (GLUNIFORM1IPROC)fn("glUniform1i");
    gl_glUniform1f               = (GLUNIFORM1FPROC)fn("glUniform1f");
    gl_glUniform2f               = (GLUNIFORM2FPROC)fn("glUniform2f");
    gl_glUniform3f               = (GLUNIFORM3FPROC)fn("glUniform3f");
    gl_glUniform4f               = (GLUNIFORM4FPROC)fn("glUniform4f");
    gl_glUniform1iv              = (GLUNIFORM1IVPROC)fn("glUniform1iv");
    gl_glUniform1fv              = (GLUNIFORM1FVPROC)fn("glUniform1fv");
    gl_glUniform2fv              = (GLUNIFORM2FVPROC)fn("glUniform2fv");
    gl_glUniform3fv              = (GLUNIFORM3FVPROC)fn("glUniform3fv");
    gl_glUniform4fv              = (GLUNIFORM4FVPROC)fn("glUniform4fv");
    gl_glUniformMatrix4fv        = (GLUNIFORMMATRIX4FVPROC)fn("glUniformMatrix4fv");
    gl_glCullFace                = (GLCULLFACEPROC)fn("glCullFace");
    gl_glBlendFuncSeparate       = (GLBLENDFUNCSEPARATEPROC)fn("glBlendFuncSeparate");
    gl_glBlendEquationSeparate   = (GLBLENDEQUATIONSEPARATEPROC)fn("glBlendEquationSeparate");
    gl_glDepthMask               = (GLDEPTHMASKPROC)fn("glDepthMask");
    gl_glDepthFunc               = (GLDEPTHFUNCPROC)fn("glDepthFunc");
#ifndef __EMSCRIPTEN__
    gl_glPolygonMode = (GLPOLYGONMODE)fn("glPolygonMode");
#endif
    gl_glGenFramebuffers        = (GLGENFRAMEBUFFERSPROC)fn("glGenFramebuffers");
    gl_glFramebufferTexture2D   = (GLFRAMEBUFFERTEXTURE2DPROC)fn("glFramebufferTexture2D");
    gl_glCheckFramebufferStatus = (GLCHECKFRAMEBUFFERSTATUSPROC)fn("glCheckFramebufferStatus");
    gl_glBindFramebuffer        = (GLBINDFRAMEBUFFERPROC)fn("glBindFramebuffer");
    gl_glDeleteFramebuffers     = (GLDELETEFRAMEBUFFERSPROC)fn("glDeleteFramebuffers");
    gl_glDrawBuffer             = (GLDRAWBUFFERPROC)fn("glDrawBuffer");
    gl_glReadBuffer             = (GLREADBUFFERPROC)fn("glReadBuffer");
    gl_glDrawBuffers            = (GLDRAWBUFFERSPROC)fn("glDrawBuffers");
    gl_glBlitFramebuffer        = (GLBLITFRAMEBUFFERPROC)fn("glBlitFramebuffer");
    gl_glGetUniformBlockIndex   = (GLGETUNIFORMBLOCKINDEXPROC)fn("glGetUniformBlockIndex");
    gl_glUniformBlockBinding    = (GLUNIFORMBLOCKBINDINGPROC)fn("glUniformBlockBinding");
    gl_glBindBufferRange        = (GLBINDBUFFERRANGEPROC)fn("glBindBufferRange");

    gl_gfx_ctx = (tini_gfx_ctx_t){
        .clear                = renderer_impl_opengl_clear,
        .scissor              = renderer_impl_opengl_scissor,
        .viewport             = renderer_impl_opengl_viewport,
        .cull                 = renderer_impl_opengl_cull,
        .blend                = renderer_impl_opengl_blend,
        .depth                = renderer_impl_opengl_depth,
        .polygon              = renderer_impl_opengl_polygon,
        .shader_new           = renderer_impl_opengl_shader_new,
        .uniform_new          = renderer_impl_opengl_uniform_new,
        .texture_new          = renderer_impl_opengl_texture_new,
        .cubemap_new          = renderer_impl_opengl_cubemap_new,
        .index_buffer_new     = renderer_impl_opengl_index_buffer_new,
        .vertex_buffer_new    = renderer_impl_opengl_vertex_buffer_new,
        .vertex_layout_new    = renderer_impl_opengl_vertex_layout_new,
        .frame_buffer_new     = renderer_impl_opengl_frame_buffer_new,
        .shader_free          = renderer_impl_opengl_shader_free,
        .texture_free         = renderer_impl_opengl_texture_free,
        .index_buffer_free    = renderer_impl_opengl_index_buffer_free,
        .vertex_buffer_free   = renderer_impl_opengl_vertex_buffer_free,
        .vertex_layout_free   = renderer_impl_opengl_vertex_layout_free,
        .frame_buffer_free    = renderer_impl_opengl_frame_buffer_free,
        .shader_bind          = renderer_impl_opengl_shader_bind,
        .texture_bind         = renderer_impl_opengl_texture_bind,
        .cubemap_bind         = renderer_impl_opengl_cubemap_bind,
        .index_buffer_bind    = renderer_impl_opengl_index_buffer_bind,
        .vertex_buffer_bind   = renderer_impl_opengl_vertex_buffer_bind,
        .vertex_layout_bind   = renderer_impl_opengl_vertex_layout_bind,
        .frame_buffer_bind    = renderer_impl_opengl_frame_buffer_bind,
        .render_target_bind   = renderer_impl_opengl_render_target_bind,
        .uniform_update       = renderer_impl_opengl_uniform_update,
        .index_buffer_update  = renderer_impl_opengl_index_buffer_update,
        .vertex_buffer_update = renderer_impl_opengl_vertex_buffer_update,
        .frame_buffer_copy    = renderer_impl_opengl_frame_buffer_copy,
        .draw_arrays          = renderer_impl_opengl_draw_arrays,
        .draw_indexed         = renderer_impl_opengl_draw_indexed,
        .draw_indirect        = renderer_impl_opengl_draw_indirect,
    };

    GLGETSTRINGPROC glGetString = (GLGETSTRINGPROC)fn("glGetString");

    assert(glGetString);

    const GLubyte *name     = glGetString(GL_RENDERER);
    const GLubyte *vendor   = glGetString(GL_VENDOR);
    const GLubyte *version  = glGetString(GL_VERSION);
    const GLubyte *language = glGetString(GL_SHADING_LANGUAGE_VERSION);

    size_t name_len     = strlen((char *)name) + 1;
    size_t vendor_len   = strlen((char *)vendor) + 1;
    size_t version_len  = strlen((char *)version) + 1;
    size_t language_len = strlen((char *)language) + 1;

    gl_gfx_ctx.info.name     = malloc(name_len);
    gl_gfx_ctx.info.vendor   = malloc(vendor_len);
    gl_gfx_ctx.info.version  = malloc(version_len);
    gl_gfx_ctx.info.language = malloc(language_len);

    assert(gl_gfx_ctx.info.name);
    assert(gl_gfx_ctx.info.vendor);
    assert(gl_gfx_ctx.info.version);
    assert(gl_gfx_ctx.info.language);

    memcpy((char *)gl_gfx_ctx.info.name, name, name_len);
    memcpy((char *)gl_gfx_ctx.info.vendor, vendor, vendor_len);
    memcpy((char *)gl_gfx_ctx.info.version, version, version_len);
    memcpy((char *)gl_gfx_ctx.info.language, language, language_len);

    gl_gfx_ctx.user_data = user_data;

    return &gl_gfx_ctx;
}

void renderer_impl_opengl_free(tini_gfx_ctx_t *ctx)
{
    if (!ctx)
    {
        return;
    }

    free((char *)ctx->info.name);
    free((char *)ctx->info.vendor);
    free((char *)ctx->info.version);
    free((char *)ctx->info.language);

    ctx->info.name     = NULL;
    ctx->info.vendor   = NULL;
    ctx->info.version  = NULL;
    ctx->info.language = NULL;
}

static void renderer_impl_opengl_clear(tini_gfx_clear_t clear, float r, float g, float b, float a)
{
    if (clear == TINI_GFX_CLEAR_NONE)
    {
        return;
    }

    GLenum mask = GL_ZERO;

    switch (clear)
    {
        case TINI_GFX_CLEAR_COLOR: mask |= GL_COLOR_BUFFER_BIT; break;
        case TINI_GFX_CLEAR_DEPTH: mask |= GL_DEPTH_BUFFER_BIT; break;
        case TINI_GFX_CLEAR_STENCIL: mask |= GL_STENCIL_BUFFER_BIT; break;
        case TINI_GFX_CLEAR_ALL: mask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT; break;
        default:
        case TINI_GFX_CLEAR_NONE: assert(false); break;
    }

    if (r != gl_state.clear_r || g != gl_state.clear_g || b != gl_state.clear_b || a != gl_state.clear_a)
    {
        glClearColor(r, g, b, a);

        gl_state.clear_r = r;
        gl_state.clear_g = g;
        gl_state.clear_b = b;
        gl_state.clear_a = a;
    }

    glClear(mask);
}

static void renderer_impl_opengl_scissor(int x, int y, int width, int height)
{
    if (!gl_state.scissor_enabled)
    {
        glEnable(GL_SCISSOR_TEST);

        gl_state.scissor_enabled = true;
    }

    if (x != gl_state.scissor_x || y != gl_state.scissor_y || width != gl_state.scissor_width || height != gl_state.scissor_height)
    {
        glScissor(x, y, width, height);

        gl_state.scissor_x      = x;
        gl_state.scissor_y      = y;
        gl_state.scissor_width  = width;
        gl_state.scissor_height = height;
    }
}

static void renderer_impl_opengl_viewport(int x, int y, int width, int height)
{
    if (x != gl_state.viewport_x || y != gl_state.viewport_y || width != gl_state.viewport_width || height != gl_state.viewport_height)
    {
        glViewport(x, y, width, height);

        gl_state.viewport_x      = x;
        gl_state.viewport_y      = y;
        gl_state.viewport_width  = width;
        gl_state.viewport_height = height;
    }
}

static void renderer_impl_opengl_cull(tini_gfx_cull_t cull)
{
    if (cull == TINI_GFX_CULL_NONE)
    {
        if (gl_state.cull_enabled)
        {
            glDisable(GL_CULL_FACE);

            gl_state.cull_enabled = false;
        }
    }
    else
    {
        GLenum face = GL_FRONT;

        switch (cull)
        {
            default:
            case TINI_GFX_CULL_FRONT: face = GL_FRONT; break;
            case TINI_GFX_CULL_BACK: face = GL_BACK; break;
            case TINI_GFX_CULL_FRONT_BACK: assert(false); break;
        }

        if (!gl_state.cull_enabled)
        {
            glEnable(GL_CULL_FACE);

            gl_state.cull_enabled = true;
        }

        if (face != gl_state.cull_face)
        {
            glCullFace(face);

            gl_state.cull_face = face;
        }
    }
}

static void renderer_impl_opengl_blend(tini_gfx_blend_t blend)
{
    if (blend == TINI_GFX_BLEND_MODE_NONE)
    {
        if (gl_state.blend_enabled)
        {
            glDisable(GL_BLEND);

            gl_state.blend_enabled = false;
        }

        return;
    }

    GLenum color_equation = GL_ZERO;
    GLenum color_src      = GL_ZERO;
    GLenum color_dst      = GL_ZERO;
    GLenum alpha_equation = GL_ZERO;
    GLenum alpha_src      = GL_ZERO;
    GLenum alpha_dst      = GL_ZERO;

    switch (blend)
    {
        case TINI_GFX_BLEND_MODE_NORMAL:
            color_equation = GL_FUNC_ADD;
            color_src      = GL_ONE;
            color_dst      = GL_ONE_MINUS_SRC_ALPHA;
            alpha_equation = GL_FUNC_ADD;
            alpha_src      = GL_ONE;
            alpha_dst      = GL_ONE_MINUS_SRC_ALPHA;
            break;

        case TINI_GFX_BLEND_MODE_NON_PREMULTIPLIED:
            color_equation = GL_FUNC_ADD;
            color_src      = GL_SRC_ALPHA;
            color_dst      = GL_ONE_MINUS_SRC_ALPHA;
            alpha_equation = GL_FUNC_ADD;
            alpha_src      = GL_ONE;
            alpha_dst      = GL_ONE_MINUS_SRC_ALPHA;
            break;

        case TINI_GFX_BLEND_MODE_SUBTRACT:
            color_equation = GL_FUNC_REVERSE_SUBTRACT;
            color_src      = GL_ONE;
            color_dst      = GL_ONE;
            alpha_equation = GL_FUNC_ADD;
            alpha_src      = GL_ONE;
            alpha_dst      = GL_ONE;
            break;

        case TINI_GFX_BLEND_MODE_ADDITIVE:
            color_equation = GL_FUNC_ADD;
            color_src      = GL_SRC_ALPHA;
            color_dst      = GL_ONE;
            alpha_equation = GL_FUNC_ADD;
            alpha_src      = GL_SRC_ALPHA;
            alpha_dst      = GL_ONE;
            break;

        default:
        case TINI_GFX_BLEND_MODE_NONE: assert(false); break;
    }

    if (!gl_state.blend_enabled)
    {
        glEnable(GL_BLEND);

        gl_state.blend_enabled = true;
    }

    if (color_equation != gl_state.blend_color_equation || alpha_equation != gl_state.blend_alpha_equation)
    {
        glBlendEquationSeparate(color_equation, alpha_equation);

        gl_state.blend_color_equation = color_equation;
        gl_state.blend_alpha_equation = alpha_equation;
    }

    if (color_src != gl_state.blend_color_src || color_dst != gl_state.blend_color_dst || alpha_src != gl_state.blend_alpha_src || alpha_dst != gl_state.blend_alpha_dst)
    {
        glBlendFuncSeparate(color_src, color_dst, alpha_src, alpha_dst);

        gl_state.blend_color_src = color_src;
        gl_state.blend_color_dst = color_dst;
        gl_state.blend_alpha_src = alpha_src;
        gl_state.blend_alpha_dst = alpha_dst;
    }
}

static void renderer_impl_opengl_depth(tini_gfx_depth_t depth, bool write)
{
    if (depth == TINI_GFX_DEPTH_NONE)
    {
        if (gl_state.depth_enabled)
        {
            glDisable(GL_DEPTH_TEST);

            gl_state.depth_enabled = false;
        }

        return;
    }

    GLenum func = GL_ZERO;

    switch (depth)
    {
        case TINI_GFX_DEPTH_NEVER: func = GL_NEVER; break;
        case TINI_GFX_DEPTH_ALWAYS: func = GL_ALWAYS; break;
        case TINI_GFX_DEPTH_LESS: func = GL_LESS; break;
        case TINI_GFX_DEPTH_GREATER: func = GL_GREATER; break;
        case TINI_GFX_DEPTH_EQUAL: func = GL_EQUAL; break;
        case TINI_GFX_DEPTH_NOT_EQUAL: func = GL_NOTEQUAL; break;
        case TINI_GFX_DEPTH_LESS_EQUAL: func = GL_LEQUAL; break;
        case TINI_GFX_DEPTH_GREATER_EQUAL: func = GL_GEQUAL; break;
        default:
        case TINI_GFX_DEPTH_NONE: assert(false); break;
    }

    if (!gl_state.depth_enabled)
    {
        glEnable(GL_DEPTH_TEST);

        gl_state.depth_enabled = true;
    }

    if (func != gl_state.depth_func)
    {
        glDepthFunc(func);

        gl_state.depth_func = func;
    }

    GLboolean m = write ? GL_TRUE : GL_FALSE;

    if (m != gl_state.depth_mask)
    {
        glDepthMask(m);

        gl_state.depth_mask = m;
    }
}

static void renderer_impl_opengl_polygon(tini_gfx_polygon_t polygon)
{
#ifndef __EMSCRIPTEN__
    GLenum mode = GL_ZERO;

    switch (polygon)
    {
        case TINI_GFX_POLYGON_MODE_NONE:
        case TINI_GFX_POLYGON_MODE_FILL: mode = GL_FILL; break;
        case TINI_GFX_POLYGON_MODE_LINE: mode = GL_LINE; break;
        case TINI_GFX_POLYGON_MODE_POINT: mode = GL_POINTS; break;
        default: assert(false); break;
    }

    if (mode != gl_state.polygon_mode)
    {
        glPolygonMode(GL_FRONT_AND_BACK, mode);

        gl_state.polygon_mode = mode;
    }
#endif
}

static GLuint shader_compile_source(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint compiled;

    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

#ifdef DEBUG
    if (compiled != GL_TRUE)
    {
        GLsizei len = 0;
        GLchar *msg = NULL;

        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);

        msg = malloc(len);

        glGetShaderInfoLog(shader, len, &len, msg);
        glDeleteShader(shader);

        puts(msg);
        free(msg);
    }
#endif

    assert(compiled == GL_TRUE);

    return shader;
}

static tini_gfx_shader_t renderer_impl_opengl_shader_new(const tini_gfx_shader_desc_t *desc)
{
    const char *vertex_shader_source   = desc->sources[TINI_GFX_SHADER_STAGE_VERTEX];
    const char *fragment_shader_source = desc->sources[TINI_GFX_SHADER_STAGE_FRAGMENT];

    tini_gfx_shader_t shader = TINI_GFX_INVALID_HANDLE;

    GLuint vertex_shader   = shader_compile_source(GL_VERTEX_SHADER, vertex_shader_source);
    GLuint fragment_shader = shader_compile_source(GL_FRAGMENT_SHADER, fragment_shader_source);

    GLint vertex_compiled;
    GLint fragment_compiled;

    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &vertex_compiled);
    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &fragment_compiled);

    assert(vertex_compiled == GL_TRUE);
    assert(fragment_compiled == GL_TRUE);

    shader = glCreateProgram();

    assert(shader != TINI_GFX_INVALID_HANDLE);

    glAttachShader(shader, vertex_shader);
    glAttachShader(shader, fragment_shader);
    glLinkProgram(shader);
    glValidateProgram(shader);

    GLint linked;
    GLint validated = GL_TRUE;

    glGetProgramiv(shader, GL_LINK_STATUS, &linked);

#ifdef DEBUG
    if (linked != GL_TRUE || validated != GL_TRUE)
    {
        GLsizei len = 0;
        GLchar *msg = NULL;

        glGetProgramiv(shader, GL_INFO_LOG_LENGTH, &len);

        msg = malloc(len);

        glGetProgramInfoLog(shader, len, &len, msg);
        glDeleteProgram(shader);

        puts(msg);
        free(msg);
    }
#endif

    assert(linked == GL_TRUE);
    assert(validated == GL_TRUE);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    return shader;
}

static tini_gfx_uniform_t renderer_impl_opengl_uniform_new(const tini_gfx_uniform_desc_t *desc)
{
    tini_gfx_uniform_t uniform = glGetUniformLocation(desc->shader, desc->name);

    return uniform;
}

static tini_gfx_texture_t renderer_impl_opengl_texture_new(const tini_gfx_texture_desc_t *desc)
{
    int width  = desc->width;
    int height = desc->height;

    const void *pixels = desc->pixels;

    tini_gfx_texture_t texture = TINI_GFX_INVALID_HANDLE;

    bool has_mips = desc->mips_count > 0;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    switch (desc->format)
    {
        case TINI_GFX_TEXTURE_FORMAT_R8_UBYTE: glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels); break;
        case TINI_GFX_TEXTURE_FORMAT_RGBA8_UBYTE: glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels); break;
        case TINI_GFX_TEXTURE_FORMAT_RGBA16_FLOAT: glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, pixels); break;
        case TINI_GFX_TEXTURE_FORMAT_RGBA32_FLOAT: glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, pixels); break;
        case TINI_GFX_TEXTURE_FORMAT_DEPTH32_FLOAT: glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL); break;
        case TINI_GFX_TEXTURE_FORMAT_DEPTH16_UBYTE: glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, NULL); break;
        case TINI_GFX_TEXTURE_FORMAT_STENCIL: glTexImage2D(GL_TEXTURE_2D, 0, GL_STENCIL_INDEX8, width, height, 0, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, NULL); break;
        case TINI_GFX_TEXTURE_FORMAT_DEPTH_STENCIL: glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, width, height, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, NULL); break;
        default:
        case TINI_GFX_TEXTURE_FORMAT_NONE: assert(false); break;
    }

    if (has_mips)
    {
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    switch (desc->wrap)
    {
        case TINI_GFX_TEXTURE_WRAP_CLAMP:
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            break;

        case TINI_GFX_TEXTURE_WRAP_REPEAT:
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            break;

        case TINI_GFX_TEXTURE_WRAP_MIRROR:
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
            break;

        case TINI_GFX_TEXTURE_WRAP_BORDER:
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
            break;
    }

    if (has_mips)
    {
        switch (desc->min_filter)
        {
            case TINI_GFX_TEXTURE_FILTER_NEAREST: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST); break;
            case TINI_GFX_TEXTURE_FILTER_LINEAR: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); break;
        }
    }
    else
    {
        switch (desc->min_filter)
        {
            case TINI_GFX_TEXTURE_FILTER_NEAREST: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); break;
            case TINI_GFX_TEXTURE_FILTER_LINEAR: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); break;
        }
    }

    switch (desc->mag_filter)
    {
        case TINI_GFX_TEXTURE_FILTER_NEAREST: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); break;
        case TINI_GFX_TEXTURE_FILTER_LINEAR: glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); break;
    }

    return texture;
}

static tini_gfx_cubemap_t renderer_impl_opengl_cubemap_new(const tini_gfx_cubemap_desc_t *desc)
{
    tini_gfx_cubemap_t cubemap = TINI_GFX_INVALID_HANDLE;

    glGenTextures(1, &cubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);

    for (tini_gfx_cubemap_face_t i = TINI_GFX_CUBEMAP_FACE_NONE + 1; i < TINI_GFX_CUBEMAP_FACE_COUNT; ++i)
    {
        int width  = desc->textures[i].width;
        int height = desc->textures[i].height;

        const void *pixels = desc->textures[i].pixels;

        GLenum face = TINI_GFX_INVALID_HANDLE;

        switch (i)
        {
            case TINI_GFX_CUBEMAP_FACE_RIGHT: face = GL_TEXTURE_CUBE_MAP_POSITIVE_X; break;
            case TINI_GFX_CUBEMAP_FACE_LEFT: face = GL_TEXTURE_CUBE_MAP_NEGATIVE_X; break;
            case TINI_GFX_CUBEMAP_FACE_TOP: face = GL_TEXTURE_CUBE_MAP_POSITIVE_Y; break;
            case TINI_GFX_CUBEMAP_FACE_BOTTOM: face = GL_TEXTURE_CUBE_MAP_NEGATIVE_Y; break;
            case TINI_GFX_CUBEMAP_FACE_FRONT: face = GL_TEXTURE_CUBE_MAP_POSITIVE_Z; break;
            case TINI_GFX_CUBEMAP_FACE_BACK: face = GL_TEXTURE_CUBE_MAP_NEGATIVE_Z; break;
            default:
            case TINI_GFX_CUBEMAP_FACE_NONE:
            case TINI_GFX_CUBEMAP_FACE_COUNT: assert(false); break;
        }

        glTexImage2D(face, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    switch (desc->min_filter)
    {
        case TINI_GFX_TEXTURE_FILTER_NEAREST: glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST); break;
        case TINI_GFX_TEXTURE_FILTER_LINEAR: glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR); break;
    }

    switch (desc->mag_filter)
    {
        case TINI_GFX_TEXTURE_FILTER_NEAREST: glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST); break;
        case TINI_GFX_TEXTURE_FILTER_LINEAR: glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR); break;
    }

    return cubemap;
}

static tini_gfx_index_buffer_t renderer_impl_opengl_index_buffer_new(const tini_gfx_index_buffer_desc_t *desc)
{
    size_t size = desc->count * desc->stride;

    tini_gfx_index_buffer_t index_buffer = TINI_GFX_INVALID_HANDLE;

    glGenBuffers(1, &index_buffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);

    switch (desc->type)
    {
        case TINI_GFX_BUFFER_TYPE_STATIC: glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, desc->data, GL_STATIC_DRAW); break;
        case TINI_GFX_BUFFER_TYPE_DYNAMIC: glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, NULL, GL_DYNAMIC_DRAW); break;
        default:
        case TINI_GFX_BUFFER_TYPE_NONE: assert(false); break;
    }

    assert(index_buffer != TINI_GFX_INVALID_HANDLE);

    return index_buffer;
}

static tini_gfx_vertex_buffer_t renderer_impl_opengl_vertex_buffer_new(const tini_gfx_vertex_buffer_desc_t *desc)
{
    size_t size = desc->count * desc->stride;

    tini_gfx_vertex_buffer_t vertex_buffer = TINI_GFX_INVALID_HANDLE;

    glGenBuffers(1, &vertex_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);

    switch (desc->type)
    {
        case TINI_GFX_BUFFER_TYPE_STATIC: glBufferData(GL_ARRAY_BUFFER, size, desc->data, GL_STATIC_DRAW); break;
        case TINI_GFX_BUFFER_TYPE_DYNAMIC: glBufferData(GL_ARRAY_BUFFER, size, NULL, GL_DYNAMIC_DRAW); break;
        default:
        case TINI_GFX_BUFFER_TYPE_NONE: assert(false); break;
    }

    assert(vertex_buffer != TINI_GFX_INVALID_HANDLE);

    return vertex_buffer;
}

static size_t attribute_type_get_size(tini_gfx_vertex_attribute_t type)
{
    switch (type)
    {
        case TINI_GFX_VERTEX_ATTRIBUTE_BYTE: return 1;
        case TINI_GFX_VERTEX_ATTRIBUTE_BOOL:
        case TINI_GFX_VERTEX_ATTRIBUTE_INT:
        case TINI_GFX_VERTEX_ATTRIBUTE_UINT:
        case TINI_GFX_VERTEX_ATTRIBUTE_FLOAT: return 4;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC2: return 4 * 2;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC3: return 4 * 3;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC4:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC4:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC4: return 4 * 4;
        case TINI_GFX_VERTEX_ATTRIBUTE_MAT4: return 4 * 4 * 4;
    }

    return 0;
}

static size_t attribute_type_get_count(tini_gfx_vertex_attribute_t type)
{
    switch (type)
    {
        case TINI_GFX_VERTEX_ATTRIBUTE_BYTE:
        case TINI_GFX_VERTEX_ATTRIBUTE_BOOL:
        case TINI_GFX_VERTEX_ATTRIBUTE_INT:
        case TINI_GFX_VERTEX_ATTRIBUTE_UINT:
        case TINI_GFX_VERTEX_ATTRIBUTE_FLOAT: return 1;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC2: return 2;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC3: return 3;
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC4:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC4:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC4: return 4;
        case TINI_GFX_VERTEX_ATTRIBUTE_MAT4: return 4 * 4;
    }

    return 0;
}

static GLenum attribute_type_get_gl_enum(tini_gfx_vertex_attribute_t type)
{
    switch (type)
    {
        case TINI_GFX_VERTEX_ATTRIBUTE_BYTE:
        case TINI_GFX_VERTEX_ATTRIBUTE_BOOL: return GL_UNSIGNED_BYTE;
        case TINI_GFX_VERTEX_ATTRIBUTE_FLOAT:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_VEC4:
        case TINI_GFX_VERTEX_ATTRIBUTE_MAT4: return GL_FLOAT;
        case TINI_GFX_VERTEX_ATTRIBUTE_INT:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_IVEC4: return GL_INT;
        case TINI_GFX_VERTEX_ATTRIBUTE_UINT:
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC2:
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC3:
        case TINI_GFX_VERTEX_ATTRIBUTE_UVEC4: return GL_UNSIGNED_INT;
    }

    return 0;
}

static size_t buffer_layout_get_stride(const tini_gfx_vertex_format_t *format)
{
    size_t stride = 0;

    for (int i = 0; i < format->count; ++i)
    {
        tini_gfx_vertex_attribute_t attribute = format->attributes[i];

        stride += attribute_type_get_size(attribute);
    }

    return stride;
}

static tini_gfx_vertex_layout_t renderer_impl_opengl_vertex_layout_new(const tini_gfx_vertex_layout_desc_t *desc)
{
    tini_gfx_vertex_layout_t vertex_layout = TINI_GFX_INVALID_HANDLE;

    glGenVertexArrays(1, &vertex_layout);

    assert(vertex_layout != TINI_GFX_INVALID_HANDLE);

    glBindVertexArray(vertex_layout);
    glBindBuffer(GL_ARRAY_BUFFER, desc->vertex_buffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, desc->index_buffer);

    size_t    stride = buffer_layout_get_stride(&desc->vertex_format);
    uintptr_t offset = 0x00;

    size_t index = 0;

    for (int i = 0; i < desc->vertex_format.count; ++i)
    {
        tini_gfx_vertex_attribute_t attribute = desc->vertex_format.attributes[i];

        bool is_integer = attribute_type_get_gl_enum(attribute) != GL_FLOAT;

        if (attribute == TINI_GFX_VERTEX_ATTRIBUTE_MAT4)
        {
            for (int j = 0; j < 4; ++j)
            {
                glEnableVertexAttribArray(index);

                if (is_integer)
                {
                    glVertexAttribIPointer(index, 4, attribute_type_get_gl_enum(attribute), stride, (const void *)offset);
                }
                else
                {
                    glVertexAttribPointer(index, 4, attribute_type_get_gl_enum(attribute), GL_FALSE, stride, (const void *)offset);
                }

                glVertexAttribDivisor(index, 0);

                offset += sizeof(float) * 4;
                ++index;
            }
        }
        else
        {
            glEnableVertexAttribArray(index);

            if (is_integer)
            {
                glVertexAttribIPointer(index, attribute_type_get_count(attribute), attribute_type_get_gl_enum(attribute), stride, (const void *)offset);
            }
            else
            {
                glVertexAttribPointer(index, attribute_type_get_count(attribute), attribute_type_get_gl_enum(attribute), GL_FALSE, stride, (const void *)offset);
            }

            glVertexAttribDivisor(index, 0);

            offset += attribute_type_get_size(attribute);
            ++index;
        }
    }

    if (desc->instance_buffer != TINI_GFX_INVALID_HANDLE && desc->instance_format.count > 0)
    {
        glBindBuffer(GL_ARRAY_BUFFER, desc->instance_buffer);

        size_t    stride = buffer_layout_get_stride(&desc->instance_format);
        uintptr_t offset = 0x00;

        for (int i = 0; i < desc->instance_format.count; ++i)
        {
            tini_gfx_vertex_attribute_t attribute = desc->instance_format.attributes[i];

            bool is_integer = attribute_type_get_gl_enum(attribute) != GL_FLOAT;

            if (attribute == TINI_GFX_VERTEX_ATTRIBUTE_MAT4)
            {
                for (int j = 0; j < 4; ++j)
                {
                    glEnableVertexAttribArray(index);

                    if (is_integer)
                    {
                        glVertexAttribIPointer(index, 4, attribute_type_get_gl_enum(attribute), stride, (const void *)offset);
                    }
                    else
                    {
                        glVertexAttribPointer(index, 4, attribute_type_get_gl_enum(attribute), GL_FALSE, stride, (const void *)offset);
                    }

                    glVertexAttribDivisor(index, 1);

                    offset += sizeof(float) * 4;
                    ++index;
                }
            }
            else
            {
                glEnableVertexAttribArray(index);

                if (is_integer)
                {
                    glVertexAttribIPointer(index, attribute_type_get_count(attribute), attribute_type_get_gl_enum(attribute), stride, (const void *)offset);
                }
                else
                {
                    glVertexAttribPointer(index, attribute_type_get_count(attribute), attribute_type_get_gl_enum(attribute), GL_FALSE, stride, (const void *)offset);
                }

                glVertexAttribDivisor(index, 1);

                offset += attribute_type_get_size(attribute);
                ++index;
            }
        }
    }

    glBindVertexArray(TINI_GFX_INVALID_HANDLE);

    return vertex_layout;
}

static tini_gfx_frame_buffer_t renderer_impl_opengl_frame_buffer_new(const tini_gfx_frame_buffer_desc_t *desc)
{
    tini_gfx_frame_buffer_t frame_buffer = TINI_GFX_INVALID_HANDLE;

    glGenFramebuffers(1, &frame_buffer);

    assert(frame_buffer != TINI_GFX_INVALID_HANDLE);

    return frame_buffer;
}

static void renderer_impl_opengl_shader_free(tini_gfx_shader_t shader) { glDeleteProgram(shader); }

static void renderer_impl_opengl_texture_free(tini_gfx_texture_t texture) { glDeleteTextures(1, &texture); }

static void renderer_impl_opengl_index_buffer_free(tini_gfx_index_buffer_t index_buffer) { glDeleteBuffers(1, &index_buffer); }

static void renderer_impl_opengl_vertex_buffer_free(tini_gfx_vertex_buffer_t vertex_buffer) { glDeleteBuffers(1, &vertex_buffer); }

static void renderer_impl_opengl_vertex_layout_free(tini_gfx_vertex_layout_t vertex_layout) { glDeleteVertexArrays(1, &vertex_layout); }

static void renderer_impl_opengl_frame_buffer_free(tini_gfx_frame_buffer_t frame_buffer) { glDeleteFramebuffers(1, &frame_buffer); }

static void renderer_impl_opengl_shader_bind(tini_gfx_shader_t shader)
{
    if (shader != gl_state.program)
    {
        glUseProgram(shader);

        gl_state.program = shader;
    }
}

static void renderer_impl_opengl_texture_bind(tini_gfx_texture_t texture, GLuint slot)
{
    if ((GLint)slot != gl_state.active_texture)
    {
        glActiveTexture(GL_TEXTURE0 + slot);

        gl_state.active_texture = slot;
    }

    if (texture != gl_state.textures[slot])
    {
        glBindTexture(GL_TEXTURE_2D, texture);

        gl_state.textures[slot] = texture;
    }
}

static void renderer_impl_opengl_cubemap_bind(tini_gfx_cubemap_t cubemap, GLuint slot)
{
    if ((GLint)slot != gl_state.active_texture)
    {
        glActiveTexture(GL_TEXTURE0 + slot);

        gl_state.active_texture = slot;
    }

    if (cubemap != gl_state.textures[slot])
    {
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);

        gl_state.textures[slot] = cubemap;
    }
}

static void renderer_impl_opengl_index_buffer_bind(tini_gfx_index_buffer_t index_buffer)
{
    if (index_buffer != gl_state.index_buffer)
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, index_buffer);

        gl_state.index_buffer = index_buffer;
    }
}

static void renderer_impl_opengl_vertex_buffer_bind(tini_gfx_vertex_buffer_t vertex_buffer)
{
    if (vertex_buffer != gl_state.vertex_buffer)
    {
        glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);

        gl_state.vertex_buffer = vertex_buffer;
    }
}

static void renderer_impl_opengl_vertex_layout_bind(tini_gfx_vertex_layout_t vertex_layout)
{
    if (vertex_layout != gl_state.vertex_array)
    {
        glBindVertexArray(vertex_layout);

        gl_state.vertex_array = vertex_layout;
    }
}

static void renderer_impl_opengl_frame_buffer_bind(tini_gfx_frame_buffer_t frame_buffer)
{
    if (frame_buffer != gl_state.frame_buffer)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);

        gl_state.frame_buffer = frame_buffer;
    }
}

static void renderer_impl_opengl_attachment_bind(tini_gfx_attachment_type_t type, tini_gfx_texture_t texture, GLuint slot)
{
    GLenum attachment = GL_ZERO;

    switch (type)
    {
        case TINI_GFX_ATTACHMENT_TYPE_COLOR: attachment = GL_COLOR_ATTACHMENT0 + slot; break;
        case TINI_GFX_ATTACHMENT_TYPE_DEPTH: attachment = GL_DEPTH_ATTACHMENT; break;
        case TINI_GFX_ATTACHMENT_TYPE_STENCIL: attachment = GL_STENCIL_ATTACHMENT; break;
        case TINI_GFX_ATTACHMENT_TYPE_DEPTH_STENCIL: attachment = GL_DEPTH_STENCIL_ATTACHMENT; break;
        default:
        case TINI_GFX_ATTACHMENT_TYPE_NONE: assert(false); break;
    }

    assert(attachment != GL_ZERO);

    glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, texture, 0);
}

static void renderer_impl_opengl_render_target_bind(const tini_gfx_render_target_t *render_target)
{
    if (render_target->frame_buffer != gl_state.frame_buffer)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, render_target->frame_buffer);

        gl_state.frame_buffer = render_target->frame_buffer;
    }

    bool has_depth   = render_target->has_depth;
    bool has_stencil = render_target->has_stencil;

    if (has_depth || has_stencil)
    {
        tini_gfx_attachment_type_t type = TINI_GFX_ATTACHMENT_TYPE_NONE;

        if (has_depth && has_stencil)
        {
            type = TINI_GFX_ATTACHMENT_TYPE_DEPTH_STENCIL;
        }
        else if (has_depth)
        {
            type = TINI_GFX_ATTACHMENT_TYPE_DEPTH;
        }
        else if (has_stencil)
        {
            type = TINI_GFX_ATTACHMENT_TYPE_STENCIL;
        }

        renderer_impl_opengl_attachment_bind(type, render_target->depth_stencil_texture, TINI_GFX_INVALID_HANDLE);
    }

    for (int i = 0; i < render_target->color_attachments_count; ++i)
    {
        renderer_impl_opengl_attachment_bind(TINI_GFX_ATTACHMENT_TYPE_COLOR, render_target->color_attachments_textures[i], i);
    }

    if (render_target->color_attachments_count < 1)
    {
#ifdef __EMSCRIPTEN__
        glDrawBuffers(1, (const GLenum *)&(GLenum[1]){GL_NONE});
#else
        glDrawBuffer(GL_NONE);
#endif
        glReadBuffer(GL_NONE);
    }
    else
    {
        glDrawBuffers(
            render_target->color_attachments_count,
            (const GLenum *)&(GLenum[16]){
                GL_COLOR_ATTACHMENT0 + 0,
                GL_COLOR_ATTACHMENT0 + 1,
                GL_COLOR_ATTACHMENT0 + 2,
                GL_COLOR_ATTACHMENT0 + 3,
                GL_COLOR_ATTACHMENT0 + 4,
                GL_COLOR_ATTACHMENT0 + 5,
                GL_COLOR_ATTACHMENT0 + 6,
                GL_COLOR_ATTACHMENT0 + 7,
                GL_COLOR_ATTACHMENT0 + 8,
                GL_COLOR_ATTACHMENT0 + 9,
                GL_COLOR_ATTACHMENT0 + 10,
                GL_COLOR_ATTACHMENT0 + 11,
                GL_COLOR_ATTACHMENT0 + 12,
                GL_COLOR_ATTACHMENT0 + 13,
                GL_COLOR_ATTACHMENT0 + 14,
                GL_COLOR_ATTACHMENT0 + 15,
            }
        );
    }
}

static void renderer_impl_opengl_uniform_update(tini_gfx_uniform_t uniform, tini_gfx_uniform_type_t type, size_t count, const void *data)
{
    if (count <= 1)
    {
        switch (type)
        {
            case TINI_GFX_UNIFORM_TYPE_BOOL:
            case TINI_GFX_UNIFORM_TYPE_INT:
            case TINI_GFX_UNIFORM_TYPE_SAMPLER2D:
            case TINI_GFX_UNIFORM_TYPE_SAMPLERCUBE:
            {
                const int *value = (const int *)data;

                glUniform1i(uniform, *value);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_FLOAT:
            {
                const float *value = (const float *)data;

                glUniform1f(uniform, *value);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC2:
            {
                const float *value = (const float *)data;

                glUniform2f(uniform, value[0], value[1]);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC3:
            {
                const float *value = (const float *)data;

                glUniform3f(uniform, value[0], value[1], value[2]);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC4:
            {
                const float *value = (const float *)data;

                glUniform4f(uniform, value[0], value[1], value[2], value[3]);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_MAT4:
            {
                const float *value = (const float *)data;

                glUniformMatrix4fv(uniform, 1, GL_FALSE, value);
            }
            break;

            default:
            case TINI_GFX_UNIFORM_TYPE_IVEC2:
            case TINI_GFX_UNIFORM_TYPE_IVEC3:
            case TINI_GFX_UNIFORM_TYPE_IVEC4:
            case TINI_GFX_UNIFORM_TYPE_NONE: assert(false); break;
        }
    }
    else
    {
        switch (type)
        {
            case TINI_GFX_UNIFORM_TYPE_BOOL:
            case TINI_GFX_UNIFORM_TYPE_INT:
            case TINI_GFX_UNIFORM_TYPE_SAMPLER2D:
            case TINI_GFX_UNIFORM_TYPE_SAMPLERCUBE:
            {
                const int *values = (const int *)data;

                glUniform1iv(uniform, count, values);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_FLOAT:
            {
                const float *values = (const float *)data;

                glUniform1fv(uniform, count, values);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC2:
            {
                const float *values = (const float *)data;

                glUniform2fv(uniform, count, values);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC3:
            {
                const float *values = (const float *)data;

                glUniform3fv(uniform, count, values);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_VEC4:
            {
                const float *values = (const float *)data;

                glUniform4fv(uniform, count, values);
            }
            break;

            case TINI_GFX_UNIFORM_TYPE_MAT4:
            {
                const float *values = (const float *)data;

                glUniformMatrix4fv(uniform, count, GL_FALSE, values);
            }
            break;

            default:
            case TINI_GFX_UNIFORM_TYPE_IVEC2:
            case TINI_GFX_UNIFORM_TYPE_IVEC3:
            case TINI_GFX_UNIFORM_TYPE_IVEC4:
            case TINI_GFX_UNIFORM_TYPE_NONE: assert(false); break;
        }
    }
}

static void renderer_impl_opengl_index_buffer_update(tini_gfx_index_buffer_t index_buffer, ptrdiff_t offset, size_t size, const void *data)
{
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, offset, size, data);
}

static void renderer_impl_opengl_vertex_buffer_update(tini_gfx_vertex_buffer_t vertex_buffer, ptrdiff_t offset, size_t size, const void *data) { glBufferSubData(GL_ARRAY_BUFFER, offset, size, data); }

static void renderer_impl_opengl_frame_buffer_copy(tini_gfx_frame_buffer_t from, tini_gfx_frame_buffer_t to, int src[4], int dst[4], tini_gfx_attachment_type_t attachments)
{
    if (attachments == TINI_GFX_ATTACHMENT_TYPE_NONE)
    {
        return;
    }

    GLenum type = GL_ZERO;

    bool has_color   = attachments & (TINI_GFX_ATTACHMENT_TYPE_COLOR);
    bool has_depth   = attachments & (TINI_GFX_ATTACHMENT_TYPE_DEPTH | TINI_GFX_ATTACHMENT_TYPE_DEPTH_STENCIL);
    bool has_stencil = attachments & (TINI_GFX_ATTACHMENT_TYPE_STENCIL | TINI_GFX_ATTACHMENT_TYPE_DEPTH_STENCIL);

    if (has_color) type |= GL_COLOR_BUFFER_BIT;
    if (has_depth) type |= GL_DEPTH_BUFFER_BIT;
    if (has_stencil) type |= GL_STENCIL_BUFFER_BIT;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, from);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, to);
    glBlitFramebuffer(src[0], src[1], src[2], src[3], dst[0], dst[1], dst[2], dst[3], type, GL_NEAREST);
}

static void renderer_impl_opengl_draw_arrays(const tini_gfx_draw_arrays_t *draw)
{
    GLenum mode = GL_ZERO;

    switch (draw->primitive)
    {
        case TINI_GFX_DRAW_PRIMITIVE_LINE_STRIP: mode = GL_LINES; break;
        case TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_LIST: mode = GL_TRIANGLES; break;
        case TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP: mode = GL_TRIANGLE_STRIP; break;
        default:
        case TINI_GFX_DRAW_PRIMITIVE_NONE:
        case TINI_GFX_DRAW_PRIMITIVE_LINE_LIST:
        case TINI_GFX_DRAW_PRIMITIVE_POINT_LIST: assert(false); break;
    }

    if (draw->instanced || draw->instance_count > 1)
    {
        glDrawArraysInstanced(mode, 0, draw->vertex_count, draw->instance_count);
    }
    else
    {
        glDrawArrays(mode, 0, draw->vertex_count);
    }
}

static void renderer_impl_opengl_draw_indexed(const tini_gfx_draw_indexed_t *draw)
{
    GLenum mode = GL_ZERO;
    GLenum size = GL_ZERO;

    switch (draw->primitive)
    {
        case TINI_GFX_DRAW_PRIMITIVE_LINE_STRIP: mode = GL_LINES; break;
        case TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_LIST: mode = GL_TRIANGLES; break;
        case TINI_GFX_DRAW_PRIMITIVE_TRIANGLE_STRIP: mode = GL_TRIANGLE_STRIP; break;
        default:
        case TINI_GFX_DRAW_PRIMITIVE_NONE:
        case TINI_GFX_DRAW_PRIMITIVE_LINE_LIST:
        case TINI_GFX_DRAW_PRIMITIVE_POINT_LIST: assert(false); break;
    }

    switch (draw->index_stride)
    {
        case sizeof(uint8_t): size = GL_UNSIGNED_BYTE; break;
        case sizeof(uint16_t): size = GL_UNSIGNED_SHORT; break;
        case sizeof(uint32_t): size = GL_UNSIGNED_INT; break;
        default: assert(false); break;
    }

    if (draw->instanced || draw->instance_count > 1)
    {
        glDrawElementsInstanced(mode, draw->index_count, size, NULL, draw->instance_count);
    }
    else
    {
        glDrawElements(mode, draw->index_count, size, NULL);
    }
}

static void renderer_impl_opengl_draw_indirect(const tini_gfx_draw_indirect_t *draw) { assert(false); }
