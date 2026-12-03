#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <string>

namespace {
GLuint program = 0;
GLuint vao = 0;
GLint timeLocation = -1;
GLint resolutionLocation = -1;
float elapsed = 0.0f;

constexpr const char* kVertexShader = R"(
#version 300 es
precision highp float;
out vec2 uv;
const vec2 positions[3] = vec2[3](
    vec2(-1.0, -1.0),
    vec2( 3.0, -1.0),
    vec2(-1.0,  3.0)
);
void main() {
    vec2 p = positions[gl_VertexID];
    uv = p * 0.5 + 0.5;
    gl_Position = vec4(p, 0.0, 1.0);
}
)";

constexpr const char* kFragmentShader = R"(
#version 300 es
precision highp float;
in vec2 uv;
out vec4 fragColor;
uniform float uTime;
uniform vec2 uResolution;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
void main() {
    vec2 p = uv;
    float vignette = smoothstep(1.15, 0.18, length((p - 0.5) * vec2(1.0, 0.78)));
    float grain = hash(floor(p * uResolution * 0.7) + floor(uTime * 18.0)) - 0.5;
    float scan = 0.985 + 0.015 * sin(p.y * uResolution.y * 1.35);
    vec3 top = vec3(0.13, 0.105, 0.12);
    vec3 bottom = vec3(0.025, 0.035, 0.055);
    vec3 color = mix(bottom, top, smoothstep(0.0, 1.0, p.y));
    color += grain * 0.018;
    color *= vignette * scan;
    fragColor = vec4(color, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(length > 1 ? length : 1), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        __android_log_print(ANDROID_LOG_ERROR, "0333", "Shader compile failed: %s", log.c_str());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void createPipeline() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!vs || !fs) return;
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(length > 1 ? length : 1), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        __android_log_print(ANDROID_LOG_ERROR, "0333", "Program link failed: %s", log.c_str());
        glDeleteProgram(program);
        program = 0;
        return;
    }
    timeLocation = glGetUniformLocation(program, "uTime");
    resolutionLocation = glGetUniformLocation(program, "uResolution");
    glGenVertexArrays(1, &vao);
}

} // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_desttry_game_MainActivity_nativeSurfaceCreated(JNIEnv*, jclass) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    createPipeline();
}

extern "C" JNIEXPORT void JNICALL
Java_com_desttry_game_MainActivity_nativeSurfaceChanged(JNIEnv*, jclass, jint width, jint height) {
    glViewport(0, 0, width, height);
}

extern "C" JNIEXPORT void JNICALL
Java_com_desttry_game_MainActivity_nativeRenderFrame(JNIEnv*, jclass) {
    if (!program) {
        glClearColor(0.025f, 0.035f, 0.055f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }
    elapsed += 1.0f / 60.0f;
    glUseProgram(program);
    glUniform1f(timeLocation, elapsed);
    GLint viewport[4] = {0, 0, 1, 1};
    glGetIntegerv(GL_VIEWPORT, viewport);
    glUniform2f(resolutionLocation, static_cast<float>(viewport[2]), static_cast<float>(viewport[3]));
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
