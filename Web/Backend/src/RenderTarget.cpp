#include "WebPlatform.hpp"

#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <GLES3/gl3.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace
{
    struct GpuVertex
    {
        float x;
        float y;
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
        float u;
        float v;
    };

    struct GlRect
    {
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;

        bool operator==(const GlRect&) const = default;
    };

    struct Batch
    {
        std::vector<GpuVertex> vertices;
        GLenum primitive = GL_TRIANGLES;
        GLuint texture = 0;
        const sf::Shader* shader = nullptr;
        sf::BlendMode blendMode;
        std::array<float, 16> viewMatrix{};
        GlRect viewport;
        GlRect scissor;
        bool scissorEnabled = false;
    };

    Batch g_Batch;
    GLuint g_VertexArray = 0;
    GLuint g_VertexBuffer = 0;
    std::unordered_map<GLuint, GLint> g_ViewMatrixLocations;

    void InitGl()
    {
        if (g_VertexArray != 0)
            return;

        glGenVertexArrays(1, &g_VertexArray);
        glGenBuffers(1, &g_VertexBuffer);
        glBindVertexArray(g_VertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, g_VertexBuffer);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), reinterpret_cast<const void*>(offsetof(GpuVertex, x)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GpuVertex), reinterpret_cast<const void*>(offsetof(GpuVertex, r)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), reinterpret_cast<const void*>(offsetof(GpuVertex, u)));

        glEnable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
    }

    GLenum ToGlFactor(const sf::BlendMode::Factor factor)
    {
        switch (factor)
        {
        case sf::BlendMode::Factor::Zero: return GL_ZERO;
        case sf::BlendMode::Factor::One: return GL_ONE;
        case sf::BlendMode::Factor::SrcColor: return GL_SRC_COLOR;
        case sf::BlendMode::Factor::OneMinusSrcColor: return GL_ONE_MINUS_SRC_COLOR;
        case sf::BlendMode::Factor::DstColor: return GL_DST_COLOR;
        case sf::BlendMode::Factor::OneMinusDstColor: return GL_ONE_MINUS_DST_COLOR;
        case sf::BlendMode::Factor::SrcAlpha: return GL_SRC_ALPHA;
        case sf::BlendMode::Factor::OneMinusSrcAlpha: return GL_ONE_MINUS_SRC_ALPHA;
        case sf::BlendMode::Factor::DstAlpha: return GL_DST_ALPHA;
        case sf::BlendMode::Factor::OneMinusDstAlpha: return GL_ONE_MINUS_DST_ALPHA;
        }
        return GL_ONE;
    }

    GLenum ToGlEquation(const sf::BlendMode::Equation equation)
    {
        switch (equation)
        {
        case sf::BlendMode::Equation::Add: return GL_FUNC_ADD;
        case sf::BlendMode::Equation::Subtract: return GL_FUNC_SUBTRACT;
        case sf::BlendMode::Equation::ReverseSubtract: return GL_FUNC_REVERSE_SUBTRACT;
        case sf::BlendMode::Equation::Min: return GL_MIN;
        case sf::BlendMode::Equation::Max: return GL_MAX;
        }
        return GL_FUNC_ADD;
    }

    GLenum ToGlPrimitive(const sf::PrimitiveType type)
    {
        switch (type)
        {
        case sf::PrimitiveType::Points: return GL_POINTS;
        case sf::PrimitiveType::Lines:
        case sf::PrimitiveType::LineStrip: return GL_LINES;
        default: return GL_TRIANGLES;
        }
    }

    GLint GetViewMatrixLocation(const GLuint program)
    {
        if (const auto it = g_ViewMatrixLocations.find(program); it != g_ViewMatrixLocations.end())
            return it->second;

        const GLint location = glGetUniformLocation(program, "sf_u_viewMatrix");
        g_ViewMatrixLocations.emplace(program, location);
        return location;
    }

    GlRect ToGlRect(const sf::IntRect& rect, const unsigned int targetHeight)
    {
        return GlRect{ .x = rect.position.x, .y = static_cast<int>(targetHeight) - (rect.position.y + rect.size.y), .width = rect.size.x, .height = rect.size.y };
    }
}

void sf::web::FlushBatch()
{
    if (g_Batch.vertices.empty())
        return;

    InitGl();
    glBindVertexArray(g_VertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, g_VertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(g_Batch.vertices.size() * sizeof(GpuVertex)), g_Batch.vertices.data(), GL_STREAM_DRAW);

    glViewport(g_Batch.viewport.x, g_Batch.viewport.y, g_Batch.viewport.width, g_Batch.viewport.height);
    if (g_Batch.scissorEnabled)
    {
        glEnable(GL_SCISSOR_TEST);
        glScissor(g_Batch.scissor.x, g_Batch.scissor.y, g_Batch.scissor.width, g_Batch.scissor.height);
    }
    else
    {
        glDisable(GL_SCISSOR_TEST);
    }

    const BlendMode& blend = g_Batch.blendMode;
    glBlendFuncSeparate(ToGlFactor(blend.colorSrcFactor), ToGlFactor(blend.colorDstFactor), ToGlFactor(blend.alphaSrcFactor), ToGlFactor(blend.alphaDstFactor));
    glBlendEquationSeparate(ToGlEquation(blend.colorEquation), ToGlEquation(blend.alphaEquation));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_Batch.texture);

    GLuint program = 0;
    if (g_Batch.shader != nullptr && g_Batch.shader->getNativeHandle() != 0)
    {
        Shader::bind(g_Batch.shader);
        program = g_Batch.shader->getNativeHandle();
    }
    else
    {
        program = GetDefaultProgram();
        glUseProgram(program);
    }

    if (const GLint location = GetViewMatrixLocation(program); location != -1)
        glUniformMatrix4fv(location, 1, GL_FALSE, g_Batch.viewMatrix.data());

    glDrawArrays(g_Batch.primitive, 0, static_cast<GLsizei>(g_Batch.vertices.size()));
    g_Batch.vertices.clear();
}

// ---------------------------------------------------------------- RenderTarget

void sf::RenderTarget::initialize()
{
    InitGl();
    m_defaultView = View(FloatRect({ 0.0f, 0.0f }, Vector2f(getSize())));
    m_view = m_defaultView;
}

void sf::RenderTarget::clear(const Color color)
{
    web::FlushBatch();
    glDisable(GL_SCISSOR_TEST);
    glClearColor(static_cast<float>(color.r) / 255.0f, static_cast<float>(color.g) / 255.0f, static_cast<float>(color.b) / 255.0f, static_cast<float>(color.a) / 255.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void sf::RenderTarget::clearStencil(StencilValue)
{
}

void sf::RenderTarget::clear(const Color color, StencilValue)
{
    clear(color);
}

void sf::RenderTarget::setView(const View& view)
{
    m_view = view;
}

const sf::View& sf::RenderTarget::getView() const
{
    return m_view;
}

const sf::View& sf::RenderTarget::getDefaultView() const
{
    return m_defaultView;
}

sf::IntRect sf::RenderTarget::getViewport(const View& view) const
{
    const Vector2f size(getSize());
    const FloatRect& viewport = view.getViewport();
    return IntRect({ static_cast<int>(std::lround(size.x * viewport.position.x)), static_cast<int>(std::lround(size.y * viewport.position.y)) },
                   { static_cast<int>(std::lround(size.x * viewport.size.x)), static_cast<int>(std::lround(size.y * viewport.size.y)) });
}

sf::IntRect sf::RenderTarget::getScissor(const View& view) const
{
    const Vector2f size(getSize());
    const FloatRect& scissor = view.getScissor();
    return IntRect({ static_cast<int>(std::lround(size.x * scissor.position.x)), static_cast<int>(std::lround(size.y * scissor.position.y)) },
                   { static_cast<int>(std::lround(size.x * scissor.size.x)), static_cast<int>(std::lround(size.y * scissor.size.y)) });
}

sf::Vector2f sf::RenderTarget::mapPixelToCoords(const Vector2i point) const
{
    return mapPixelToCoords(point, getView());
}

sf::Vector2f sf::RenderTarget::mapPixelToCoords(const Vector2i point, const View& view) const
{
    const FloatRect viewport = FloatRect(getViewport(view));
    const Vector2f normalized
    {
        -1.0f + 2.0f * (static_cast<float>(point.x) - viewport.position.x) / viewport.size.x,
        1.0f - 2.0f * (static_cast<float>(point.y) - viewport.position.y) / viewport.size.y
    };
    return view.getInverseTransform().transformPoint(normalized);
}

sf::Vector2i sf::RenderTarget::mapCoordsToPixel(const Vector2f point) const
{
    return mapCoordsToPixel(point, getView());
}

sf::Vector2i sf::RenderTarget::mapCoordsToPixel(const Vector2f point, const View& view) const
{
    const Vector2f normalized = view.getTransform().transformPoint(point);
    const FloatRect viewport = FloatRect(getViewport(view));
    return Vector2i
    {
        static_cast<int>((normalized.x + 1.0f) / 2.0f * viewport.size.x + viewport.position.x),
        static_cast<int>((-normalized.y + 1.0f) / 2.0f * viewport.size.y + viewport.position.y)
    };
}

void sf::RenderTarget::draw(const Drawable& drawable, const RenderStates& states)
{
    drawable.draw(*this, states);
}

void sf::RenderTarget::draw(const Vertex* vertices, const std::size_t vertexCount, const PrimitiveType type, const RenderStates& states)
{
    if (vertices == nullptr || vertexCount == 0)
        return;

    const GLenum primitive = ToGlPrimitive(type);
    const GLuint texture = states.texture != nullptr ? states.texture->getNativeHandle() : web::GetWhiteTexture();

    Vector2f texCoordScale{ 1.0f, 1.0f };
    if (states.texture != nullptr && states.coordinateType == CoordinateType::Pixels)
    {
        const Vector2u textureSize = states.texture->getSize();
        texCoordScale = { 1.0f / static_cast<float>(textureSize.x), 1.0f / static_cast<float>(textureSize.y) };
    }

    std::array<float, 16> viewMatrix{};
    std::memcpy(viewMatrix.data(), m_view.getTransform().getMatrix(), sizeof(float) * 16);

    const unsigned int targetHeight = getSize().y;
    const GlRect viewport = ToGlRect(getViewport(m_view), targetHeight);
    const bool scissorEnabled = m_view.getScissor() != FloatRect({ 0.0f, 0.0f }, { 1.0f, 1.0f });
    const GlRect scissor = scissorEnabled ? ToGlRect(getScissor(m_view), targetHeight) : GlRect{};

    const bool sameState = g_Batch.primitive == primitive && g_Batch.texture == texture && g_Batch.shader == states.shader &&
                           g_Batch.blendMode == states.blendMode && g_Batch.viewMatrix == viewMatrix && g_Batch.viewport == viewport &&
                           g_Batch.scissorEnabled == scissorEnabled && g_Batch.scissor == scissor;

    if (sameState == false)
    {
        web::FlushBatch();
        g_Batch.primitive = primitive;
        g_Batch.texture = texture;
        g_Batch.shader = states.shader;
        g_Batch.blendMode = states.blendMode;
        g_Batch.viewMatrix = viewMatrix;
        g_Batch.viewport = viewport;
        g_Batch.scissorEnabled = scissorEnabled;
        g_Batch.scissor = scissor;
    }

    const Transform& transform = states.transform;
    auto Push = [&](const Vertex& vertex)
    {
        const Vector2f position = transform.transformPoint(vertex.position);
        g_Batch.vertices.push_back(GpuVertex
        {
            .x = position.x,
            .y = position.y,
            .r = vertex.color.r,
            .g = vertex.color.g,
            .b = vertex.color.b,
            .a = vertex.color.a,
            .u = vertex.texCoords.x * texCoordScale.x,
            .v = vertex.texCoords.y * texCoordScale.y
        });
    };

    switch (type)
    {
    case PrimitiveType::Points:
    case PrimitiveType::Lines:
    case PrimitiveType::Triangles:
        for (std::size_t i = 0; i < vertexCount; ++i)
            Push(vertices[i]);
        break;

    case PrimitiveType::LineStrip:
        for (std::size_t i = 1; i < vertexCount; ++i)
        {
            Push(vertices[i - 1]);
            Push(vertices[i]);
        }
        break;

    case PrimitiveType::TriangleStrip:
        for (std::size_t i = 2; i < vertexCount; ++i)
        {
            Push(vertices[i - 2]);
            Push(vertices[i - 1]);
            Push(vertices[i]);
        }
        break;

    case PrimitiveType::TriangleFan:
        for (std::size_t i = 2; i < vertexCount; ++i)
        {
            Push(vertices[0]);
            Push(vertices[i - 1]);
            Push(vertices[i]);
        }
        break;
    }
}

bool sf::RenderTarget::isSrgb() const
{
    return false;
}

bool sf::RenderTarget::setActive(bool)
{
    return true;
}

void sf::RenderTarget::pushGLStates()
{
    web::FlushBatch();
}

void sf::RenderTarget::popGLStates()
{
}

void sf::RenderTarget::resetGLStates()
{
    web::FlushBatch();
}

// ---------------------------------------------------------------- RenderWindow

sf::RenderWindow::RenderWindow(const VideoMode mode, const String& title, const std::uint32_t style, const State state, const ContextSettings& settings)
{
    Window::create(mode, title, style, state, settings);
}

sf::RenderWindow::RenderWindow(const VideoMode mode, const String& title, const State state, const ContextSettings& settings)
{
    Window::create(mode, title, state, settings);
}

sf::RenderWindow::RenderWindow(WindowHandle handle, const ContextSettings& settings)
{
    Window::create(handle, settings);
}

sf::Vector2u sf::RenderWindow::getSize() const
{
    return Window::getSize();
}

void sf::RenderWindow::setIcon(const Image&)
{
}

bool sf::RenderWindow::isSrgb() const
{
    return false;
}

bool sf::RenderWindow::setActive(bool)
{
    return true;
}

void sf::RenderWindow::onCreate()
{
    RenderTarget::initialize();
}

void sf::RenderWindow::onResize()
{
    setView(getView());
}
