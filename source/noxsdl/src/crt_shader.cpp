// (noxcore-arkos) CrtShader (crt_shader.hpp): a RetroArch GLSL preset on SDL's OpenGL ES 2 renderer.
#include "crt_shader.hpp"

#include <SDL3/SDL_opengles2.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace noxsdl {

namespace {

// The GL ES 2 entry points used, from SDL_GL_GetProcAddress (SDL loaded the library for its renderer).
#define NOX_CRT_GL(X)                                                                                                   \
    X(void, ActiveTexture, (GLenum))                                                                                    \
    X(void, AttachShader, (GLuint, GLuint))                                                                             \
    X(void, BindAttribLocation, (GLuint, GLuint, const GLchar*))                                                        \
    X(void, BindBuffer, (GLenum, GLuint))                                                                               \
    X(void, BindFramebuffer, (GLenum, GLuint))                                                                          \
    X(void, BindTexture, (GLenum, GLuint))                                                                              \
    X(void, BufferData, (GLenum, GLsizeiptr, const void*, GLenum))                                                      \
    X(GLenum, CheckFramebufferStatus, (GLenum))                                                                         \
    X(void, Clear, (GLbitfield))                                                                                        \
    X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                                           \
    X(void, CompileShader, (GLuint))                                                                                    \
    X(GLuint, CreateProgram, (void))                                                                                    \
    X(GLuint, CreateShader, (GLenum))                                                                                   \
    X(void, DeleteBuffers, (GLsizei, const GLuint*))                                                                    \
    X(void, DeleteFramebuffers, (GLsizei, const GLuint*))                                                               \
    X(void, DeleteProgram, (GLuint))                                                                                    \
    X(void, DeleteShader, (GLuint))                                                                                     \
    X(void, DeleteTextures, (GLsizei, const GLuint*))                                                                   \
    X(void, Disable, (GLenum))                                                                                          \
    X(void, DisableVertexAttribArray, (GLuint))                                                                         \
    X(void, DrawArrays, (GLenum, GLint, GLsizei))                                                                       \
    X(void, Enable, (GLenum))                                                                                           \
    X(void, EnableVertexAttribArray, (GLuint))                                                                          \
    X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                              \
    X(void, GenBuffers, (GLsizei, GLuint*))                                                                             \
    X(void, GenFramebuffers, (GLsizei, GLuint*))                                                                        \
    X(void, GenTextures, (GLsizei, GLuint*))                                                                            \
    X(void, GetActiveUniform, (GLuint, GLuint, GLsizei, GLsizei*, GLint*, GLenum*, GLchar*))                            \
    X(void, GetIntegerv, (GLenum, GLint*))                                                                              \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                                    \
    X(void, GetProgramiv, (GLuint, GLenum, GLint*))                                                                     \
    X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                                     \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*))                                                                      \
    X(void, GetTexParameteriv, (GLenum, GLenum, GLint*))                                                                \
    X(GLint, GetUniformLocation, (GLuint, const GLchar*))                                                               \
    X(void, GetVertexAttribiv, (GLuint, GLenum, GLint*))                                                                \
    X(GLboolean, IsEnabled, (GLenum))                                                                                   \
    X(void, LinkProgram, (GLuint))                                                                                      \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*))                                        \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*))                   \
    X(void, TexParameteri, (GLenum, GLenum, GLint))                                                                     \
    X(void, Uniform1f, (GLint, GLfloat))                                                                                \
    X(void, Uniform1i, (GLint, GLint))                                                                                  \
    X(void, Uniform2f, (GLint, GLfloat, GLfloat))                                                                       \
    X(void, UniformMatrix4fv, (GLint, GLsizei, GLboolean, const GLfloat*))                                              \
    X(void, UseProgram, (GLuint))                                                                                       \
    X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*))                              \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))

struct Gl {
#define NOX_CRT_DECLARE(ret, name, args) ret(GL_APIENTRY* name) args = nullptr;
    NOX_CRT_GL(NOX_CRT_DECLARE)
#undef NOX_CRT_DECLARE

    bool load()
    {
        bool ok = true;
#define NOX_CRT_LOAD(ret, name, args)                                                                                   \
    name = reinterpret_cast<ret(GL_APIENTRY*) args>(SDL_GL_GetProcAddress("gl" #name));                                 \
    if (!name) {                                                                                                        \
        SDL_Log("crt: gl" #name " not found");                                                                          \
        ok = false;                                                                                                     \
    }
        NOX_CRT_GL(NOX_CRT_LOAD)
#undef NOX_CRT_LOAD
        return ok;
    }
};

// Attribute slots (bound before linking).
constexpr GLuint kVertexCoord = 0, kColor = 1, kTexCoord = 2;
constexpr int kSavedAttribs = 4;

std::string trim(std::string_view s)
{
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) {
        ++a;
    }
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) {
        --b;
    }
    return std::string(s.substr(a, b - a));
}

std::optional<std::string> readFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

/// A .glslp's `key = "value"` lines (comments after #, quotes dropped).
std::map<std::string, std::string> readPreset(const std::string& text)
{
    std::map<std::string, std::string> kv;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (const auto hash = line.find('#'); hash != std::string::npos) {
            line.erase(hash);
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = trim(std::string_view(line).substr(0, eq));
        std::string value = trim(std::string_view(line).substr(eq + 1));
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
            value = value.substr(1, value.size() - 2);
        }
        if (!key.empty()) {
            kv[key] = value;
        }
    }
    return kv;
}

enum class ScaleType { Source, Viewport, Absolute };

struct Uniform {
    GLint location = -1;
    GLenum type = 0;
};

struct Pass {
    fs::path file;
    bool linear = false;
    ScaleType typeX = ScaleType::Source, typeY = ScaleType::Source;
    float scaleX = 1, scaleY = 1;
    GLuint program = 0;
    std::map<std::string, Uniform> uniforms;
    std::vector<std::pair<std::string, float>> parameters; // the shader's #pragma parameter names and values
    GLuint fbo = 0, texture = 0;
    int width = 0, height = 0;
};

} // namespace

struct CrtShader::Impl {
    Gl gl;
    std::string name;
    std::vector<Pass> passes;
    GLuint vbo = 0;
    unsigned frameCount = 0;
    bool drawLogged = false;
    float strength = 1.0f;
    bool failLogged = false;
    int refreshEvery = 1; ///< (setRefreshEvery)

    ~Impl()
    {
        // (The renderer's context is still there: the App lets this go before the renderer.)
        for (auto& p : passes) {
            if (p.fbo) {
                gl.DeleteFramebuffers(1, &p.fbo);
            }
            if (p.texture) {
                gl.DeleteTextures(1, &p.texture);
            }
            if (p.program) {
                gl.DeleteProgram(p.program);
            }
        }
        if (vbo) {
            gl.DeleteBuffers(1, &vbo);
        }
    }

    GLuint compile(GLenum type, const std::string& source, const fs::path& file)
    {
        const GLuint s = gl.CreateShader(type);
        const GLchar* text = source.c_str();
        gl.ShaderSource(s, 1, &text, nullptr);
        gl.CompileShader(s);
        GLint ok = 0;
        gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            std::array<GLchar, 2048> log{};
            gl.GetShaderInfoLog(s, static_cast<GLsizei>(log.size()), nullptr, log.data());
            SDL_Log("crt: %s's %s shader: %s", file.filename().string().c_str(), type == GL_VERTEX_SHADER ? "vertex" : "fragment",
                    log.data());
            gl.DeleteShader(s);
            return 0;
        }
        return s;
    }

    bool build(Pass& p, const std::map<std::string, std::string>& overrides)
    {
        const auto text = readFile(p.file);
        if (!text) {
            SDL_Log("crt: can't read %s", p.file.string().c_str());
            return false;
        }
        // #version lines out (GLSL ES 1.00's is put first), #pragma parameter lines read and blanked.
        std::string body;
        std::istringstream in(*text);
        std::string line;
        while (std::getline(in, line)) {
            const std::string t = trim(line);
            if (t.starts_with("#version")) {
                body += '\n';
                continue;
            }
            if (t.starts_with("#pragma") && t.find("parameter") != std::string::npos) {
                std::istringstream ps(t);
                std::string pragma, parameter, name;
                ps >> pragma >> parameter >> name;
                const auto q1 = t.find('"');
                const auto q2 = q1 == std::string::npos ? q1 : t.find('"', q1 + 1);
                if (!name.empty() && q2 != std::string::npos) {
                    std::istringstream rest(t.substr(q2 + 1));
                    float value = 0;
                    rest >> value;
                    if (const auto o = overrides.find(name); o != overrides.end()) {
                        value = std::strtof(o->second.c_str(), nullptr);
                    }
                    p.parameters.emplace_back(name, value);
                }
                body += '\n';
                continue;
            }
            body += line;
            body += '\n';
        }
        const std::string head = "#version 100\n#define PARAMETER_UNIFORM\n";
        const GLuint vs = compile(GL_VERTEX_SHADER, head + "#define VERTEX\n" + body, p.file);
        const GLuint fs = compile(GL_FRAGMENT_SHADER,
                                  head + "#define FRAGMENT\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\n"
                                         "precision mediump float;\n#endif\n" + body,
                                  p.file);
        if (!vs || !fs) {
            if (vs) {
                gl.DeleteShader(vs);
            }
            if (fs) {
                gl.DeleteShader(fs);
            }
            return false;
        }
        p.program = gl.CreateProgram();
        gl.AttachShader(p.program, vs);
        gl.AttachShader(p.program, fs);
        gl.BindAttribLocation(p.program, kVertexCoord, "VertexCoord");
        gl.BindAttribLocation(p.program, kColor, "COLOR");
        gl.BindAttribLocation(p.program, kTexCoord, "TexCoord");
        gl.LinkProgram(p.program);
        gl.DeleteShader(vs);
        gl.DeleteShader(fs);
        GLint ok = 0;
        gl.GetProgramiv(p.program, GL_LINK_STATUS, &ok);
        if (!ok) {
            std::array<GLchar, 2048> log{};
            gl.GetProgramInfoLog(p.program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            SDL_Log("crt: %s doesn't link: %s", p.file.filename().string().c_str(), log.data());
            return false;
        }
        GLint count = 0;
        gl.GetProgramiv(p.program, GL_ACTIVE_UNIFORMS, &count);
        for (GLint i = 0; i < count; ++i) {
            std::array<GLchar, 256> name{};
            GLsizei length = 0;
            GLint size = 0;
            GLenum type = 0;
            gl.GetActiveUniform(p.program, static_cast<GLuint>(i), static_cast<GLsizei>(name.size()), &length, &size, &type, name.data());
            std::string n(name.data(), static_cast<std::size_t>(length));
            if (const auto bracket = n.find('['); bracket != std::string::npos) {
                n.erase(bracket);
            }
            p.uniforms[n] = {gl.GetUniformLocation(p.program, n.c_str()), type};
        }
        return true;
    }

    void set(const Pass& p, const std::string& name, float x, float y = 0)
    {
        const auto it = p.uniforms.find(name);
        if (it == p.uniforms.end() || it->second.location < 0) {
            return;
        }
        switch (it->second.type) {
        case GL_FLOAT: gl.Uniform1f(it->second.location, x); break;
        case GL_FLOAT_VEC2: gl.Uniform2f(it->second.location, x, y); break;
        case GL_INT:
        case GL_BOOL:
        case GL_SAMPLER_2D: gl.Uniform1i(it->second.location, static_cast<GLint>(x)); break;
        default: break;
        }
    }

    bool target(Pass& p, int w, int h)
    {
        if (p.fbo && p.width == w && p.height == h) {
            return true;
        }
        if (!p.texture) {
            gl.GenTextures(1, &p.texture);
        }
        gl.BindTexture(GL_TEXTURE_2D, p.texture);
        gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        if (!p.fbo) {
            gl.GenFramebuffers(1, &p.fbo);
        }
        gl.BindFramebuffer(GL_FRAMEBUFFER, p.fbo);
        gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, p.texture, 0);
        if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            SDL_Log("crt: a %dx%d pass target isn't complete", w, h);
            return false;
        }
        p.width = w;
        p.height = h;
        return true;
    }
};

std::unique_ptr<CrtShader> CrtShader::load(SDL_Renderer* renderer, const fs::path& preset)
{
    const char* rendererName = renderer ? SDL_GetRendererName(renderer) : nullptr;
    if (!rendererName || std::string_view(rendererName) != "opengles2") {
        return nullptr;
    }
    auto impl = std::make_unique<Impl>();
    impl->name = preset.filename().string();
    if (!impl->gl.load()) {
        return nullptr;
    }
    std::map<std::string, std::string> kv;
    std::string ext = preset.extension().string();
    std::ranges::transform(ext, ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext == ".glslp") {
        const auto text = readFile(preset);
        if (!text) {
            SDL_Log("crt: can't read %s", preset.string().c_str());
            return nullptr;
        }
        kv = readPreset(*text);
        const int count = std::atoi(kv["shaders"].c_str());
        if (count <= 0 || count > 16) {
            SDL_Log("crt: %s: no passes", impl->name.c_str());
            return nullptr;
        }
        const auto scaleType = [](const std::string& s, ScaleType otherwise) {
            return s == "viewport" ? ScaleType::Viewport : s == "absolute" ? ScaleType::Absolute : s == "source" ? ScaleType::Source : otherwise;
        };
        for (int i = 0; i < count; ++i) {
            const std::string n = std::to_string(i);
            Pass p;
            p.file = preset.parent_path() / kv["shader" + n];
            p.linear = kv["filter_linear" + n] == "true";
            const bool last = i == count - 1;
            const bool typed = kv.contains("scale_type" + n) || kv.contains("scale_type_x" + n) || kv.contains("scale_type_y" + n);
            // Unset: the last pass fills the viewport, the others keep their input's size.
            const ScaleType byDefault = !typed && last ? ScaleType::Viewport : ScaleType::Source;
            const ScaleType both = scaleType(kv["scale_type" + n], byDefault);
            p.typeX = scaleType(kv["scale_type_x" + n], both);
            p.typeY = scaleType(kv["scale_type_y" + n], both);
            const auto num = [&](const std::string& key, float otherwise) {
                const auto it = kv.find(key);
                return it == kv.end() || it->second.empty() ? otherwise : std::strtof(it->second.c_str(), nullptr);
            };
            const float s = num("scale" + n, 1.0f);
            p.scaleX = num("scale_x" + n, s);
            p.scaleY = num("scale_y" + n, s);
            impl->passes.push_back(std::move(p));
        }
    } else {
        Pass p;
        p.file = preset;
        p.typeX = p.typeY = ScaleType::Viewport;
        impl->passes.push_back(std::move(p));
    }
    for (auto& p : impl->passes) {
        if (!impl->build(p, kv)) {
            return nullptr;
        }
    }
    impl->gl.GenBuffers(1, &impl->vbo);
    SDL_Log("crt: %s loaded, %zu passes", impl->name.c_str(), impl->passes.size());
    return std::unique_ptr<CrtShader>(new CrtShader(std::move(impl)));
}

CrtShader::CrtShader(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
CrtShader::~CrtShader() = default;

const std::string& CrtShader::name() const
{
    return impl_->name;
}

void CrtShader::setStrength(float s)
{
    impl_->strength = std::max(0.0f, s);
}

void CrtShader::setRefreshEvery(int frames)
{
    impl_->refreshEvery = std::max(1, frames);
}

bool CrtShader::draw(SDL_Texture* source, const SDL_Rect& viewport, [[maybe_unused]] int outputW, int outputH, bool toTexture,
                     Passes which)
{
    Impl& d = *impl_;
    Gl& gl = d.gl;
    const auto sourceTexture = static_cast<GLuint>(
        SDL_GetNumberProperty(SDL_GetTextureProperties(source), SDL_PROP_TEXTURE_OPENGLES2_TEXTURE_NUMBER, 0));
    float sw = 0, sh = 0;
    if (!sourceTexture || !SDL_GetTextureSize(source, &sw, &sh) || viewport.w <= 0 || viewport.h <= 0) {
        if (!std::exchange(d.failLogged, true)) {
            SDL_Log("crt: not drawn (texture %u, %.0fx%.0f, viewport %dx%d)", sourceTexture, sw, sh, viewport.w, viewport.h);
        }
        return false;
    }

    // What SDL's renderer keeps (SDL_render_gles2.c caches it): saved, put back at the end.
    GLint program = 0, framebuffer = 0, arrayBuffer = 0, activeTexture = 0, texture0 = 0, texture1 = 0;
    std::array<GLint, 4> savedViewport{};
    gl.GetIntegerv(GL_CURRENT_PROGRAM, &program);
    gl.GetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
    gl.GetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer);
    gl.GetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
    gl.GetIntegerv(GL_VIEWPORT, savedViewport.data());
    gl.ActiveTexture(GL_TEXTURE1);
    gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &texture1);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &texture0);
    const GLboolean blend = gl.IsEnabled(GL_BLEND), scissor = gl.IsEnabled(GL_SCISSOR_TEST);
    std::array<GLint, kSavedAttribs> attribs{};
    for (int i = 0; i < kSavedAttribs; ++i) {
        gl.GetVertexAttribiv(static_cast<GLuint>(i), GL_VERTEX_ATTRIB_ARRAY_ENABLED, &attribs[static_cast<std::size_t>(i)]);
    }
    // The source's filtering and wrapping (SDL's per-texture cache).
    std::array<GLint, 4> sourceParams{};
    gl.BindTexture(GL_TEXTURE_2D, sourceTexture);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &sourceParams[0]);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &sourceParams[1]);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, &sourceParams[2]);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, &sourceParams[3]);

    gl.Disable(GL_BLEND);
    gl.Disable(GL_SCISSOR_TEST);
    gl.BindBuffer(GL_ARRAY_BUFFER, d.vbo);
    for (int i = 0; i < kSavedAttribs; ++i) {
        gl.DisableVertexAttribArray(static_cast<GLuint>(i));
    }
    gl.EnableVertexAttribArray(kVertexCoord);
    gl.EnableVertexAttribArray(kColor);
    gl.EnableVertexAttribArray(kTexCoord);

    // 0..1 to clip space.
    static constexpr std::array<GLfloat, 16> kMvp{2, 0, 0, 0, 0, 2, 0, 0, 0, 0, -1, 0, -1, -1, 0, 1};

    bool ok = true;
    GLuint input = sourceTexture;
    float inW = sw, inH = sh;
    bool inputIsSource = true; // SDL's targets hold the picture's top row first: v 0 is its top
    const bool refresh = d.refreshEvery <= 1 || d.frameCount % static_cast<unsigned>(d.refreshEvery) == 0;
    for (std::size_t i = 0; i < d.passes.size() && ok; ++i) {
        Pass& p = d.passes[i];
        const bool last = i + 1 == d.passes.size();
        const auto size = [&](ScaleType t, float scale, float in, int view) {
            const float v = t == ScaleType::Viewport ? static_cast<float>(view) * scale : t == ScaleType::Absolute ? scale : in * scale;
            return std::max(1, static_cast<int>(std::lround(v)));
        };
        const int w = last ? viewport.w : size(p.typeX, p.scaleX, inW, viewport.w);
        const int h = last ? viewport.h : size(p.typeY, p.scaleY, inH, viewport.h);
        if (last && which == Passes::Early) {
            break; // (Early: the last pass comes with Passes::Last)
        }
        if (!last && (which == Passes::Last || (!refresh && p.width == w && p.height == h))) {
            // (setRefreshEvery, Passes::Last) Not this draw: what it made last time is the next pass's input.
            if (!p.fbo) {
                ok = false; // (nothing made yet)
                break;
            }
            input = p.texture;
            inW = static_cast<float>(p.width);
            inH = static_cast<float>(p.height);
            inputIsSource = false;
            continue;
        }
        if (last) {
            gl.BindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(framebuffer));
            gl.Viewport(viewport.x, outputH - viewport.y - viewport.h, viewport.w, viewport.h);
        } else {
            if (!d.target(p, w, h)) {
                ok = false;
                break;
            }
            gl.BindFramebuffer(GL_FRAMEBUFFER, p.fbo);
            gl.Viewport(0, 0, w, h);
            gl.ClearColor(0, 0, 0, 1);
            gl.Clear(GL_COLOR_BUFFER_BIT);
        }
        gl.UseProgram(p.program);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.BindTexture(GL_TEXTURE_2D, input);
        const GLint filter = p.linear ? GL_LINEAR : GL_NEAREST;
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (p.uniforms.contains("OrigTexture")) {
            gl.ActiveTexture(GL_TEXTURE1);
            gl.BindTexture(GL_TEXTURE_2D, sourceTexture);
            gl.ActiveTexture(GL_TEXTURE0);
        }
        if (const auto it = p.uniforms.find("MVPMatrix"); it != p.uniforms.end()) {
            gl.UniformMatrix4fv(it->second.location, 1, GL_FALSE, kMvp.data());
        }
        d.set(p, "Texture", 0);
        d.set(p, "OrigTexture", 1);
        d.set(p, "InputSize", inW, inH);
        d.set(p, "TextureSize", inW, inH);
        d.set(p, "OutputSize", static_cast<float>(w), static_cast<float>(h));
        d.set(p, "OrigInputSize", sw, sh);
        d.set(p, "OrigTextureSize", sw, sh);
        d.set(p, "FrameCount", static_cast<float>(d.frameCount));
        d.set(p, "FrameDirection", 1);
        for (const auto& [name, value] : p.parameters) {
            float v = value;
            if (name == "SCANLINES" || name == "MASK_DARK" || name == "HIGHSCANAMOUNT1" || name == "HIGHSCANAMOUNT2") {
                v = std::min(1.0f, value * d.strength);
            } else if (name == "BRIGHTNESS") {
                v = 1.0f + (value - 1.0f) * d.strength;
            }
            d.set(p, name, v);
        }
        // A strip of 4: VertexCoord (x y 0 1), COLOR (1 1 1 1), TexCoord (u v 0 0); y 1 the top.
        float top = inputIsSource ? 0.0f : 1.0f, bottom = 1.0f - top;
        if (last && toTexture) {
            std::swap(top, bottom); // (into an SDL texture: its top row first)
        }
        const std::array<GLfloat, 48> v{
            0, 0, 0, 1, 1, 1, 1, 1, 0, bottom, 0, 0, //
            1, 0, 0, 1, 1, 1, 1, 1, 1, bottom, 0, 0, //
            0, 1, 0, 1, 1, 1, 1, 1, 0, top, 0, 0,    //
            1, 1, 0, 1, 1, 1, 1, 1, 1, top, 0, 0,
        };
        gl.BufferData(GL_ARRAY_BUFFER, sizeof(v), v.data(), GL_STREAM_DRAW);
        constexpr GLsizei stride = 12 * sizeof(GLfloat);
        gl.VertexAttribPointer(kVertexCoord, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(0));
        gl.VertexAttribPointer(kColor, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(4 * sizeof(GLfloat)));
        gl.VertexAttribPointer(kTexCoord, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(8 * sizeof(GLfloat)));
        gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        input = p.texture;
        inW = static_cast<float>(w);
        inH = static_cast<float>(h);
        inputIsSource = false;
    }
    if (which != Passes::Last) {
        ++d.frameCount;
    }
    if (!std::exchange(d.drawLogged, true)) {
        SDL_Log("crt: drawing %.0fx%.0f through %zu passes into %dx%d at %d,%d (%s)", sw, sh, d.passes.size(), viewport.w,
                viewport.h, viewport.x, viewport.y, ok ? "ok" : "a pass failed");
    }

    // Everything back as SDL left it.
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, sourceTexture);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, sourceParams[0]);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sourceParams[1]);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, sourceParams[2]);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, sourceParams[3]);
    for (int i = 0; i < kSavedAttribs; ++i) {
        if (attribs[static_cast<std::size_t>(i)]) {
            gl.EnableVertexAttribArray(static_cast<GLuint>(i));
        } else {
            gl.DisableVertexAttribArray(static_cast<GLuint>(i));
        }
    }
    gl.ActiveTexture(GL_TEXTURE1);
    gl.BindTexture(GL_TEXTURE_2D, static_cast<GLuint>(texture1));
    gl.ActiveTexture(GL_TEXTURE0);
    gl.BindTexture(GL_TEXTURE_2D, static_cast<GLuint>(texture0));
    gl.ActiveTexture(static_cast<GLenum>(activeTexture));
    gl.UseProgram(static_cast<GLuint>(program));
    gl.BindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(arrayBuffer));
    gl.BindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(framebuffer));
    gl.Viewport(savedViewport[0], savedViewport[1], savedViewport[2], savedViewport[3]);
    if (blend) {
        gl.Enable(GL_BLEND);
    }
    if (scissor) {
        gl.Enable(GL_SCISSOR_TEST);
    }
    return ok;
}

} // namespace noxsdl
