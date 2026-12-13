#include "WebPlatform.hpp"

#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Exception.hpp>
#include <SFML/System/InputStream.hpp>

#include <GLES3/gl3.h>

#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    // the browser only understands GLSL ES, SFML's legacy desktop GLSL gets rewritten onto these names
    constexpr const char* DEFAULT_VERTEX_SHADER = R"(#version 100
attribute vec2 sf_a_position;
attribute vec4 sf_a_color;
attribute vec2 sf_a_texCoord;
uniform mat4 sf_u_viewMatrix;
varying vec4 sf_v_color;
varying vec2 sf_v_texCoord;
void main()
{
    gl_Position = sf_u_viewMatrix * vec4(sf_a_position, 0.0, 1.0);
    sf_v_color = sf_a_color;
    sf_v_texCoord = sf_a_texCoord;
}
)";

    constexpr const char* DEFAULT_FRAGMENT_SHADER = R"(#version 100
precision mediump float;
uniform sampler2D sf_u_texture;
varying vec4 sf_v_color;
varying vec2 sf_v_texCoord;
void main()
{
    gl_FragColor = texture2D(sf_u_texture, sf_v_texCoord) * sf_v_color;
}
)";

    void ReplaceAll(std::string& text, const std::string_view from, const std::string_view to)
    {
        std::size_t position = 0;
        while ((position = text.find(from, position)) != std::string::npos)
        {
            text.replace(position, from.size(), to);
            position += to.size();
        }
    }

    std::string StripVersionLine(const std::string_view source)
    {
        std::istringstream input{ std::string(source) };
        std::string result;
        std::string line;
        while (std::getline(input, line))
        {
            if (line.find("#version") != std::string::npos)
                continue;

            result += line;
            result += '\n';
        }
        return result;
    }

    std::string TranslateVertexShader(const std::string_view source)
    {
        std::string body = StripVersionLine(source);
        ReplaceAll(body, "gl_ModelViewProjectionMatrix", "sf_u_viewMatrix");
        ReplaceAll(body, "gl_Vertex", "vec4(sf_a_position, 0.0, 1.0)");
        ReplaceAll(body, "gl_TextureMatrix[0]", "mat4(1.0)");
        ReplaceAll(body, "gl_MultiTexCoord0", "vec4(sf_a_texCoord, 0.0, 1.0)");
        ReplaceAll(body, "gl_TexCoord[0]", "sf_texCoord4");
        ReplaceAll(body, "gl_FrontColor", "sf_v_color");
        ReplaceAll(body, "gl_Color", "sf_a_color");
        ReplaceAll(body, "void main()", "void sf_user_main()");

        return std::string(R"(#version 100
attribute vec2 sf_a_position;
attribute vec4 sf_a_color;
attribute vec2 sf_a_texCoord;
uniform mat4 sf_u_viewMatrix;
varying vec4 sf_v_color;
varying vec2 sf_v_texCoord;
vec4 sf_texCoord4;
)") + body + R"(
void main()
{
    sf_v_color = sf_a_color;
    sf_texCoord4 = vec4(sf_a_texCoord, 0.0, 1.0);
    sf_user_main();
    sf_v_texCoord = sf_texCoord4.xy;
}
)";
    }

    std::string TranslateFragmentShader(const std::string_view source)
    {
        std::string body = StripVersionLine(source);
        ReplaceAll(body, "gl_TexCoord[0]", "vec4(sf_v_texCoord, 0.0, 1.0)");
        ReplaceAll(body, "gl_Color", "sf_v_color");

        return std::string(R"(#version 100
precision mediump float;
varying vec4 sf_v_color;
varying vec2 sf_v_texCoord;
)") + body;
    }

    GLuint CompileStage(const GLenum type, const std::string& source)
    {
        const GLuint shader = glCreateShader(type);
        const char* code = source.c_str();
        glShaderSource(shader, 1, &code, nullptr);
        glCompileShader(shader);

        GLint success = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (success == GL_FALSE)
        {
            char log[1024];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            std::cerr << "Failed to compile " << (type == GL_VERTEX_SHADER ? "vertex" : "fragment") << " shader:\n" << log << '\n';
            glDeleteShader(shader);
            return 0;
        }
        return shader;
    }

    GLuint CreateProgram(const std::string& vertexSource, const std::string& fragmentSource)
    {
        const GLuint vertexShader = CompileStage(GL_VERTEX_SHADER, vertexSource);
        const GLuint fragmentShader = CompileStage(GL_FRAGMENT_SHADER, fragmentSource);
        if (vertexShader == 0 || fragmentShader == 0)
        {
            glDeleteShader(vertexShader);
            glDeleteShader(fragmentShader);
            return 0;
        }

        const GLuint program = glCreateProgram();
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glBindAttribLocation(program, 0, "sf_a_position");
        glBindAttribLocation(program, 1, "sf_a_color");
        glBindAttribLocation(program, 2, "sf_a_texCoord");
        glLinkProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        GLint success = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (success == GL_FALSE)
        {
            char log[1024];
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            std::cerr << "Failed to link shader:\n" << log << '\n';
            glDeleteProgram(program);
            return 0;
        }
        return program;
    }

    std::optional<std::string> ReadFile(const std::filesystem::path& filename)
    {
        std::ifstream file(filename, std::ios::binary);
        if (file.is_open() == false)
        {
            std::cerr << "Failed to open shader file " << filename << '\n';
            return std::nullopt;
        }
        return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    }

    std::optional<std::string> ReadStream(sf::InputStream& stream)
    {
        const std::optional<std::size_t> size = stream.getSize();
        if (size.has_value() == false || stream.seek(0).has_value() == false)
            return std::nullopt;

        std::string content(*size, '\0');
        if (stream.read(content.data(), *size) != *size)
            return std::nullopt;

        return content;
    }

    template <typename TSetter>
    void SetUniformValue(const GLuint program, const int location, TSetter setter)
    {
        if (program == 0 || location == -1)
            return;

        sf::web::FlushBatch();
        glUseProgram(program);
        setter(location);
    }
}

unsigned int sf::web::GetDefaultProgram()
{
    static GLuint program = 0;
    if (program == 0)
    {
        program = CreateProgram(DEFAULT_VERTEX_SHADER, DEFAULT_FRAGMENT_SHADER);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "sf_u_texture"), 0);
    }
    return program;
}

sf::Shader::~Shader()
{
    if (m_shaderProgram != 0)
    {
        web::FlushBatch();
        glDeleteProgram(m_shaderProgram);
    }
}

sf::Shader::Shader(Shader&& source) noexcept
    : m_shaderProgram{ std::exchange(source.m_shaderProgram, 0) }
    , m_currentTexture{ std::exchange(source.m_currentTexture, -1) }
    , m_textures{ std::move(source.m_textures) }
    , m_uniforms{ std::move(source.m_uniforms) }
{
}

sf::Shader& sf::Shader::operator=(Shader&& right) noexcept
{
    Shader temp(std::move(right));
    std::swap(m_shaderProgram, temp.m_shaderProgram);
    std::swap(m_currentTexture, temp.m_currentTexture);
    std::swap(m_textures, temp.m_textures);
    std::swap(m_uniforms, temp.m_uniforms);
    return *this;
}

sf::Shader::Shader(const std::filesystem::path& filename, const Type type)
{
    if (loadFromFile(filename, type) == false)
        throw Exception("Failed to load shader from file");
}

sf::Shader::Shader(const std::filesystem::path& vertexShaderFilename, const std::filesystem::path& fragmentShaderFilename)
{
    if (loadFromFile(vertexShaderFilename, fragmentShaderFilename) == false)
        throw Exception("Failed to load shader from files");
}

sf::Shader::Shader(const std::filesystem::path&, const std::filesystem::path&, const std::filesystem::path&)
{
    throw Exception("Geometry shaders are not supported in the browser");
}

sf::Shader::Shader(const std::string_view shader, const Type type)
{
    if (loadFromMemory(shader, type) == false)
        throw Exception("Failed to load shader from memory");
}

sf::Shader::Shader(const std::string_view vertexShader, const std::string_view fragmentShader)
{
    if (loadFromMemory(vertexShader, fragmentShader) == false)
        throw Exception("Failed to load shader from memory");
}

sf::Shader::Shader(std::string_view, std::string_view, std::string_view)
{
    throw Exception("Geometry shaders are not supported in the browser");
}

sf::Shader::Shader(InputStream& stream, const Type type)
{
    if (loadFromStream(stream, type) == false)
        throw Exception("Failed to load shader from stream");
}

sf::Shader::Shader(InputStream& vertexShaderStream, InputStream& fragmentShaderStream)
{
    if (loadFromStream(vertexShaderStream, fragmentShaderStream) == false)
        throw Exception("Failed to load shader from streams");
}

sf::Shader::Shader(InputStream&, InputStream&, InputStream&)
{
    throw Exception("Geometry shaders are not supported in the browser");
}

bool sf::Shader::loadFromFile(const std::filesystem::path& filename, const Type type)
{
    const auto source = ReadFile(filename);
    return source.has_value() && loadFromMemory(*source, type);
}

bool sf::Shader::loadFromFile(const std::filesystem::path& vertexShaderFilename, const std::filesystem::path& fragmentShaderFilename)
{
    const auto vertexSource = ReadFile(vertexShaderFilename);
    const auto fragmentSource = ReadFile(fragmentShaderFilename);
    return vertexSource.has_value() && fragmentSource.has_value() && compile(*vertexSource, {}, *fragmentSource);
}

bool sf::Shader::loadFromFile(const std::filesystem::path&, const std::filesystem::path&, const std::filesystem::path&)
{
    std::cerr << "Geometry shaders are not supported in the browser\n";
    return false;
}

bool sf::Shader::loadFromMemory(const std::string_view shader, const Type type)
{
    switch (type)
    {
    case Type::Vertex: return compile(shader, {}, {});
    case Type::Fragment: return compile({}, {}, shader);
    default:
        std::cerr << "Geometry shaders are not supported in the browser\n";
        return false;
    }
}

bool sf::Shader::loadFromMemory(const std::string_view vertexShader, const std::string_view fragmentShader)
{
    return compile(vertexShader, {}, fragmentShader);
}

bool sf::Shader::loadFromMemory(std::string_view, std::string_view, std::string_view)
{
    std::cerr << "Geometry shaders are not supported in the browser\n";
    return false;
}

bool sf::Shader::loadFromStream(InputStream& stream, const Type type)
{
    const auto source = ReadStream(stream);
    return source.has_value() && loadFromMemory(*source, type);
}

bool sf::Shader::loadFromStream(InputStream& vertexShaderStream, InputStream& fragmentShaderStream)
{
    const auto vertexSource = ReadStream(vertexShaderStream);
    const auto fragmentSource = ReadStream(fragmentShaderStream);
    return vertexSource.has_value() && fragmentSource.has_value() && compile(*vertexSource, {}, *fragmentSource);
}

bool sf::Shader::loadFromStream(InputStream&, InputStream&, InputStream&)
{
    std::cerr << "Geometry shaders are not supported in the browser\n";
    return false;
}

bool sf::Shader::compile(const std::string_view vertexShaderCode, const std::string_view geometryShaderCode, const std::string_view fragmentShaderCode)
{
    if (geometryShaderCode.empty() == false)
    {
        std::cerr << "Geometry shaders are not supported in the browser\n";
        return false;
    }

    web::FlushBatch();
    if (m_shaderProgram != 0)
        glDeleteProgram(m_shaderProgram);

    m_shaderProgram = 0;
    m_currentTexture = -1;
    m_textures.clear();
    m_uniforms.clear();

    const std::string vertexSource = vertexShaderCode.empty() ? std::string(DEFAULT_VERTEX_SHADER) : TranslateVertexShader(vertexShaderCode);
    const std::string fragmentSource = fragmentShaderCode.empty() ? std::string(DEFAULT_FRAGMENT_SHADER) : TranslateFragmentShader(fragmentShaderCode);

    m_shaderProgram = CreateProgram(vertexSource, fragmentSource);
    return m_shaderProgram != 0;
}

int sf::Shader::getUniformLocation(const std::string& name)
{
    if (const auto it = m_uniforms.find(name); it != m_uniforms.end())
        return it->second;

    const int location = glGetUniformLocation(m_shaderProgram, name.c_str());
    m_uniforms.emplace(name, location);
    if (location == -1)
        std::cerr << "Uniform \"" << name << "\" not found in shader\n";

    return location;
}

void sf::Shader::setUniform(const std::string& name, const float x)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform1f(location, x); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Vec2 vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform2f(location, vector.x, vector.y); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Vec3& vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform3f(location, vector.x, vector.y, vector.z); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Vec4& vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform4f(location, vector.x, vector.y, vector.z, vector.w); });
}

void sf::Shader::setUniform(const std::string& name, const int x)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform1i(location, x); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Ivec2 vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform2i(location, vector.x, vector.y); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Ivec3& vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform3i(location, vector.x, vector.y, vector.z); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Ivec4& vector)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform4i(location, vector.x, vector.y, vector.z, vector.w); });
}

void sf::Shader::setUniform(const std::string& name, const bool x)
{
    setUniform(name, static_cast<int>(x));
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Bvec2 vector)
{
    setUniform(name, Glsl::Ivec2(vector));
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Bvec3& vector)
{
    setUniform(name, Glsl::Ivec3(vector));
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Bvec4& vector)
{
    setUniform(name, Glsl::Ivec4(vector));
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Mat3& matrix)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniformMatrix3fv(location, 1, GL_FALSE, matrix.array.data()); });
}

void sf::Shader::setUniform(const std::string& name, const Glsl::Mat4& matrix)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniformMatrix4fv(location, 1, GL_FALSE, matrix.array.data()); });
}

void sf::Shader::setUniform(const std::string& name, const Texture& texture)
{
    if (m_shaderProgram == 0)
        return;

    if (const int location = getUniformLocation(name); location != -1)
    {
        web::FlushBatch();
        m_textures[location] = &texture;
    }
}

void sf::Shader::setUniform(const std::string& name, CurrentTextureType)
{
    if (m_shaderProgram == 0)
        return;

    web::FlushBatch();
    m_currentTexture = getUniformLocation(name);
}

void sf::Shader::setUniformArray(const std::string& name, const float* scalarArray, const std::size_t length)
{
    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform1fv(location, static_cast<GLsizei>(length), scalarArray); });
}

void sf::Shader::setUniformArray(const std::string& name, const Glsl::Vec2* vectorArray, const std::size_t length)
{
    std::vector<float> values;
    for (std::size_t i = 0; i < length; ++i)
        values.insert(values.end(), { vectorArray[i].x, vectorArray[i].y });

    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform2fv(location, static_cast<GLsizei>(length), values.data()); });
}

void sf::Shader::setUniformArray(const std::string& name, const Glsl::Vec3* vectorArray, const std::size_t length)
{
    std::vector<float> values;
    for (std::size_t i = 0; i < length; ++i)
        values.insert(values.end(), { vectorArray[i].x, vectorArray[i].y, vectorArray[i].z });

    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform3fv(location, static_cast<GLsizei>(length), values.data()); });
}

void sf::Shader::setUniformArray(const std::string& name, const Glsl::Vec4* vectorArray, const std::size_t length)
{
    std::vector<float> values;
    for (std::size_t i = 0; i < length; ++i)
        values.insert(values.end(), { vectorArray[i].x, vectorArray[i].y, vectorArray[i].z, vectorArray[i].w });

    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniform4fv(location, static_cast<GLsizei>(length), values.data()); });
}

void sf::Shader::setUniformArray(const std::string& name, const Glsl::Mat3* matrixArray, const std::size_t length)
{
    std::vector<float> values;
    for (std::size_t i = 0; i < length; ++i)
        values.insert(values.end(), matrixArray[i].array.begin(), matrixArray[i].array.end());

    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniformMatrix3fv(location, static_cast<GLsizei>(length), GL_FALSE, values.data()); });
}

void sf::Shader::setUniformArray(const std::string& name, const Glsl::Mat4* matrixArray, const std::size_t length)
{
    std::vector<float> values;
    for (std::size_t i = 0; i < length; ++i)
        values.insert(values.end(), matrixArray[i].array.begin(), matrixArray[i].array.end());

    SetUniformValue(m_shaderProgram, getUniformLocation(name), [&](const int location) { glUniformMatrix4fv(location, static_cast<GLsizei>(length), GL_FALSE, values.data()); });
}

unsigned int sf::Shader::getNativeHandle() const
{
    return m_shaderProgram;
}

void sf::Shader::bind(const Shader* shader)
{
    if (shader == nullptr || shader->m_shaderProgram == 0)
    {
        glUseProgram(0);
        return;
    }

    glUseProgram(shader->m_shaderProgram);
    shader->bindTextures();
    if (shader->m_currentTexture != -1)
        glUniform1i(shader->m_currentTexture, 0);
}

void sf::Shader::bindTextures() const
{
    GLint unit = 1;
    for (const auto& [location, texture] : m_textures)
    {
        glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
        glBindTexture(GL_TEXTURE_2D, texture->getNativeHandle());
        glUniform1i(location, unit);
        ++unit;
    }
    glActiveTexture(GL_TEXTURE0);
}

bool sf::Shader::isAvailable()
{
    return true;
}

bool sf::Shader::isGeometryAvailable()
{
    return false;
}
