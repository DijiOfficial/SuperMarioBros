#include "ResourceManager.h"

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Texture.hpp>

void diji::ResourceManager::Init(const std::string& dataPath)
{
	m_DataPath = dataPath;
}

diji::TextureHandle diji::ResourceManager::LoadTexture(const std::string& file)
{
	// check if texture is already loaded
	const auto fullPath = m_DataPath + file;
	const auto it = m_TexturesUMap.find(fullPath);
	if (it != m_TexturesUMap.cend())
	{
		return TextureHandle{ it->second };
	}

	// if not cache it
	sf::Texture tempTexture;
	if (tempTexture.loadFromFile(fullPath) == false)
	{
		throw std::runtime_error("Failed to load texture: " + fullPath);
	}

	return TextureHandle{ m_TexturesUMap.emplace(fullPath, std::move(tempTexture)).first->second };
}

void diji::ResourceManager::SetTextureRepeated(const std::string& file, const bool isRepeated)
{
	(void)LoadTexture(file);
	m_TexturesUMap.at(m_DataPath + file).setRepeated(isRepeated);
}

void diji::ResourceManager::CreateRecolouredTexture(const std::string& sourceFile, const std::string& key, const std::vector<std::pair<sf::Color, sf::Color>>& colourSwaps)
{
	const auto fullKey = m_DataPath + key;
	if (m_TexturesUMap.contains(fullKey))
		return;

	sf::Image image = ReadImage(sourceFile);
	SwapColours(image, sf::IntRect{ sf::Vector2i{ 0, 0 }, sf::Vector2i{ image.getSize() } }, colourSwaps);
	StoreTexture(fullKey, image);
}

void diji::ResourceManager::CreateRecolouredTexture(const std::string& sourceFile, const std::string& key, const std::vector<ImagePatch>& patches, const std::vector<ColourSwapRegion>& regions)
{
	const auto fullKey = m_DataPath + key;
	if (m_TexturesUMap.contains(fullKey))
		return;

	sf::Image image = ReadImage(sourceFile);
	for (const auto& [patchSourceFile, sourceArea, destination] : patches)
	{
		const sf::Image patchImage = ReadImage(patchSourceFile);
		if (image.copy(patchImage, destination, sourceArea) == false)
			throw std::runtime_error(std::format("Failed to copy {} into {}", patchSourceFile, sourceFile));
	}

	for (const auto& [area, colourSwaps] : regions)
		SwapColours(image, area, colourSwaps);

	StoreTexture(fullKey, image);
}

sf::Image diji::ResourceManager::ReadImage(const std::string& file) const
{
	sf::Image image;
	if (image.loadFromFile(m_DataPath + file) == false)
		throw std::runtime_error("Failed to load image: " + m_DataPath + file);

	return image;
}

// todo: could be multi-threaded for large images, but it still shouldn't be too problematic if only called once
void diji::ResourceManager::SwapColours(sf::Image& image, const sf::IntRect& area, const std::vector<std::pair<sf::Color, sf::Color>>& colourSwaps)
{
	const sf::Vector2u size = image.getSize();
	const unsigned int left = static_cast<unsigned int>(std::max(area.position.x, 0));
	const unsigned int top = static_cast<unsigned int>(std::max(area.position.y, 0));
	const unsigned int right = std::min(static_cast<unsigned int>(std::max(area.position.x + area.size.x, 0)), size.x);
	const unsigned int bottom = std::min(static_cast<unsigned int>(std::max(area.position.y + area.size.y, 0)), size.y);

	for (unsigned int y = top; y < bottom; ++y)
	{
		for (unsigned int x = left; x < right; ++x)
		{
			const sf::Color pixel = image.getPixel(sf::Vector2u{ x, y });
			for (const auto& [from, to] : colourSwaps)
			{
				if (pixel.r == from.r && pixel.g == from.g && pixel.b == from.b)
				{
					image.setPixel(sf::Vector2u{ x, y }, sf::Color{ to.r, to.g, to.b, pixel.a });
					break;
				}
			}
		}
	}
}

void diji::ResourceManager::StoreTexture(const std::string& fullKey, const sf::Image& image)
{
	sf::Texture texture;
	if (texture.loadFromImage(image) == false)
		throw std::runtime_error("Failed to create recoloured texture: " + fullKey);

	m_TexturesUMap.emplace(fullKey, std::move(texture));
}

sf::Font& diji::ResourceManager::LoadFont(const std::string& file)
{
	// check if texture is already loaded
	const auto fullPath = m_DataPath + file;
	const auto it = m_FontsUMap.find(fullPath);
	if (it != m_FontsUMap.cend())
	{
		return it->second;
	}
	
	// Store it if it's not already loaded
	sf::Font tempFont;
	if (tempFont.openFromFile(fullPath) == false)
	{
		throw std::runtime_error("Failed to load font: " + fullPath);
	}
	m_FontsUMap.emplace(fullPath, tempFont);

	return m_FontsUMap[fullPath];
}

sf::Sound& diji::ResourceManager::LoadSoundEffect(const std::string& file)
{
	// Check if sound already exists
	const auto fullPath = m_DataPath + file;
	if (const auto it = m_SoundEffectsUMap.find(fullPath); it != m_SoundEffectsUMap.end())
		return it->second;

	// Ensure buffer is loaded
	if (m_SoundBuffersUMap.contains(fullPath) == false)
	{
		sf::SoundBuffer buffer;
		if (buffer.loadFromFile(fullPath) == false)
			throw std::runtime_error("Failed to load sound: " + fullPath);
		
		m_SoundBuffersUMap.emplace(fullPath, std::move(buffer));
	}

	// Create sound using the stored buffer
	sf::Sound sound {m_SoundBuffersUMap.at(fullPath)};
    
	// Store and return the sound
	return m_SoundEffectsUMap.emplace(fullPath, std::move(sound)).first->second;
}

sf::Music& diji::ResourceManager::LoadMusic(const std::string& file)
{
	const auto fullPath = m_DataPath + file;
	if (const auto it = m_MusicUMap.find(fullPath); it != m_MusicUMap.end())
		return *it->second;

	auto music = std::make_unique<sf::Music>();
	if (music->openFromFile(fullPath) == false)
		throw std::runtime_error("Failed to load music: " + fullPath);

	return *m_MusicUMap.emplace(fullPath, std::move(music)).first->second;
}

sf::Shader& diji::ResourceManager::LoadShader(const std::string& vertexFile, const std::string& shaderFile)
{
	const auto key = std::make_pair(vertexFile, shaderFile);
	const auto fullFragPath = m_DataPath + shaderFile;
	const auto fullVertPath = vertexFile.empty() ? std::string{} : m_DataPath + vertexFile;

	// If already loaded, return it
	if (const auto it = m_ShaderBuffersUMap.find(key); it != m_ShaderBuffersUMap.end())
		return *(it->second);

	if (std::filesystem::exists(fullFragPath) == false)
		throw std::runtime_error("Shader fragment file not found: " + fullFragPath);
	if (vertexFile.empty() == false && std::filesystem::exists(fullVertPath) == false)
		throw std::runtime_error("Shader vertex file not found: " + fullVertPath);

	auto shaderPtr = std::make_unique<sf::Shader>();
	const bool success = vertexFile.empty()
		? shaderPtr->loadFromFile(fullFragPath, sf::Shader::Type::Fragment)
		: shaderPtr->loadFromFile(fullVertPath, fullFragPath);

	if (success == false)
		throw std::runtime_error("Failed to load shader from " + fullVertPath + " / " + fullFragPath);

	auto [it, inserted] = m_ShaderBuffersUMap.emplace(key, std::move(shaderPtr));
	return *it->second;
}

