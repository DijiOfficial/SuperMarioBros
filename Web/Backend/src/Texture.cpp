#include "WebPlatform.hpp"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Exception.hpp>
#include <SFML/System/InputStream.hpp>

#include <GLES3/gl3.h>
#include <emscripten/html5.h>

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

namespace
{
    std::uint64_t NextTextureId()
    {
        static std::uint64_t id = 1;
        return id++;
    }

    void ApplyParameters(const GLuint texture, const bool smooth, const bool repeated)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeated ? GL_REPEAT : GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeated ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    }
}

unsigned int sf::web::GetWhiteTexture()
{
    static GLuint texture = 0;
    if (texture == 0)
    {
        constexpr std::uint8_t white[4]{ 255, 255, 255, 255 };
        glGenTextures(1, &texture);
        ApplyParameters(texture, false, true);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    }
    return texture;
}

sf::Texture::Texture()
    : m_cacheId{ NextTextureId() }
{
}

sf::Texture::~Texture()
{
    if (m_texture != 0)
    {
        web::FlushBatch();
        glDeleteTextures(1, &m_texture);
    }
}

sf::Texture::Texture(const Texture& copy)
    : Texture()
{
    m_isSmooth = copy.m_isSmooth;
    m_isRepeated = copy.m_isRepeated;
    if (copy.m_texture != 0 && resize(copy.m_size, copy.m_sRgb))
        update(copy);
}

sf::Texture& sf::Texture::operator=(const Texture& right)
{
    Texture temp(right);
    swap(temp);
    return *this;
}

sf::Texture::Texture(Texture&& right) noexcept
    : Texture()
{
    swap(right);
}

sf::Texture& sf::Texture::operator=(Texture&& right) noexcept
{
    Texture temp(std::move(right));
    swap(temp);
    return *this;
}

sf::Texture::Texture(const std::filesystem::path& filename, const bool sRgb)
    : Texture(filename, sRgb, {})
{
}

sf::Texture::Texture(const std::filesystem::path& filename, const bool sRgb, const IntRect& area)
    : Texture()
{
    if (loadFromFile(filename, sRgb, area) == false)
        throw Exception("Failed to load texture from file");
}

sf::Texture::Texture(const void* data, const std::size_t size, const bool sRgb)
    : Texture(data, size, sRgb, {})
{
}

sf::Texture::Texture(const void* data, const std::size_t size, const bool sRgb, const IntRect& area)
    : Texture()
{
    if (loadFromMemory(data, size, sRgb, area) == false)
        throw Exception("Failed to load texture from memory");
}

sf::Texture::Texture(InputStream& stream, const bool sRgb)
    : Texture(stream, sRgb, {})
{
}

sf::Texture::Texture(InputStream& stream, const bool sRgb, const IntRect& area)
    : Texture()
{
    if (loadFromStream(stream, sRgb, area) == false)
        throw Exception("Failed to load texture from stream");
}

sf::Texture::Texture(const Image& image, const bool sRgb)
    : Texture(image, sRgb, {})
{
}

sf::Texture::Texture(const Image& image, const bool sRgb, const IntRect& area)
    : Texture()
{
    if (loadFromImage(image, sRgb, area) == false)
        throw Exception("Failed to load texture from image");
}

sf::Texture::Texture(const Vector2u size, const bool sRgb)
    : Texture()
{
    if (resize(size, sRgb) == false)
        throw Exception("Failed to create texture");
}

bool sf::Texture::resize(const Vector2u size, const bool sRgb)
{
    if (size.x == 0 || size.y == 0 || size.x > getMaximumSize() || size.y > getMaximumSize())
    {
        std::cerr << "Failed to resize texture to " << size.x << 'x' << size.y << '\n';
        return false;
    }

    web::FlushBatch();
    if (m_texture == 0)
        glGenTextures(1, &m_texture);

    ApplyParameters(m_texture, m_isSmooth, m_isRepeated);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    m_size = size;
    m_actualSize = size;
    m_sRgb = sRgb;
    m_pixelsFlipped = false;
    m_fboAttachment = false;
    m_hasMipmap = false;
    m_cacheId = NextTextureId();
    return true;
}

bool sf::Texture::loadFromFile(const std::filesystem::path& filename, const bool sRgb, const IntRect& area)
{
    Image image;
    return image.loadFromFile(filename) && loadFromImage(image, sRgb, area);
}

bool sf::Texture::loadFromMemory(const void* data, const std::size_t size, const bool sRgb, const IntRect& area)
{
    Image image;
    return image.loadFromMemory(data, size) && loadFromImage(image, sRgb, area);
}

bool sf::Texture::loadFromStream(InputStream& stream, const bool sRgb, const IntRect& area)
{
    Image image;
    return image.loadFromStream(stream) && loadFromImage(image, sRgb, area);
}

bool sf::Texture::loadFromImage(const Image& image, const bool sRgb, const IntRect& area)
{
    const Vector2i imageSize(image.getSize());

    if (area.size.x <= 0 || area.size.y <= 0 || (area.position == Vector2i{} && area.size == imageSize))
    {
        if (resize(image.getSize(), sRgb) == false)
            return false;

        update(image);
        return true;
    }

    IntRect rect = area;
    rect.position.x = std::clamp(rect.position.x, 0, imageSize.x);
    rect.position.y = std::clamp(rect.position.y, 0, imageSize.y);
    rect.size.x = std::min(rect.size.x, imageSize.x - rect.position.x);
    rect.size.y = std::min(rect.size.y, imageSize.y - rect.position.y);

    if (resize(Vector2u(rect.size), sRgb) == false)
        return false;

    const std::uint8_t* pixels = image.getPixelsPtr() + 4 * (rect.position.x + imageSize.x * rect.position.y);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    for (int row = 0; row < rect.size.y; ++row)
    {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, row, rect.size.x, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        pixels += 4 * imageSize.x;
    }
    return true;
}

sf::Vector2u sf::Texture::getSize() const
{
    return m_size;
}

sf::Image sf::Texture::copyToImage() const
{
    if (m_texture == 0)
        return {};

    web::FlushBatch();

    GLuint frameBuffer = 0;
    glGenFramebuffers(1, &frameBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);

    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(m_size.x) * m_size.y * 4);
    glReadPixels(0, 0, static_cast<GLsizei>(m_size.x), static_cast<GLsizei>(m_size.y), GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &frameBuffer);

    return Image(m_size, pixels.data());
}

void sf::Texture::update(const std::uint8_t* pixels)
{
    update(pixels, m_size, {});
}

void sf::Texture::update(const std::uint8_t* pixels, const Vector2u size, const Vector2u dest)
{
    if (pixels == nullptr || m_texture == 0)
        return;

    web::FlushBatch();
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexSubImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(dest.x), static_cast<GLint>(dest.y), static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    m_hasMipmap = false;
    m_cacheId = NextTextureId();
}

void sf::Texture::update(const Texture& texture)
{
    update(texture, {});
}

void sf::Texture::update(const Texture& texture, const Vector2u dest)
{
    update(texture.copyToImage(), dest);
}

void sf::Texture::update(const Image& image)
{
    update(image.getPixelsPtr(), image.getSize(), {});
}

void sf::Texture::update(const Image& image, const Vector2u dest)
{
    update(image.getPixelsPtr(), image.getSize(), dest);
}

void sf::Texture::setSmooth(const bool smooth)
{
    if (smooth == m_isSmooth)
        return;

    m_isSmooth = smooth;
    if (m_texture != 0)
    {
        web::FlushBatch();
        ApplyParameters(m_texture, m_isSmooth, m_isRepeated);
    }
}

bool sf::Texture::isSmooth() const
{
    return m_isSmooth;
}

bool sf::Texture::isSrgb() const
{
    return m_sRgb;
}

void sf::Texture::setRepeated(const bool repeated)
{
    if (repeated == m_isRepeated)
        return;

    m_isRepeated = repeated;
    if (m_texture != 0)
    {
        web::FlushBatch();
        ApplyParameters(m_texture, m_isSmooth, m_isRepeated);
    }
}

bool sf::Texture::isRepeated() const
{
    return m_isRepeated;
}

bool sf::Texture::generateMipmap()
{
    return false;
}

void sf::Texture::swap(Texture& right) noexcept
{
    std::swap(m_size, right.m_size);
    std::swap(m_actualSize, right.m_actualSize);
    std::swap(m_texture, right.m_texture);
    std::swap(m_isSmooth, right.m_isSmooth);
    std::swap(m_sRgb, right.m_sRgb);
    std::swap(m_isRepeated, right.m_isRepeated);
    std::swap(m_pixelsFlipped, right.m_pixelsFlipped);
    std::swap(m_fboAttachment, right.m_fboAttachment);
    std::swap(m_hasMipmap, right.m_hasMipmap);
    std::swap(m_cacheId, right.m_cacheId);
}

unsigned int sf::Texture::getNativeHandle() const
{
    return m_texture;
}

void sf::Texture::bind(const Texture* texture, CoordinateType)
{
    glBindTexture(GL_TEXTURE_2D, texture != nullptr ? texture->m_texture : 0);
}

unsigned int sf::Texture::getMaximumSize()
{
    static GLint size = 0;
    if (size == 0)
    {
        if (emscripten_webgl_get_current_context() == 0)
            return 4096;

        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &size);
    }
    return static_cast<unsigned int>(size);
}

unsigned int sf::Texture::getValidSize(const unsigned int size)
{
    return size;
}

void sf::Texture::invalidateMipmap()
{
    m_hasMipmap = false;
}

void sf::swap(Texture& left, Texture& right) noexcept
{
    left.swap(right);
}
