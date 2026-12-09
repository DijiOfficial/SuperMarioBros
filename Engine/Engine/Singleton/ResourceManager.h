#pragma once
#include "Singleton.h"
#include "../RAII_Wrappers/TextureHandle.h"

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Graphics/Shader.hpp>

namespace sf
{
    class Image;
    class Texture;
}

namespace diji
{
    struct ImagePatch
    {
        std::string sourceFile;
        sf::IntRect sourceArea;
        sf::Vector2u destination;
    };

    struct ColourSwapRegion
    {
        sf::IntRect area;
        std::vector<std::pair<sf::Color, sf::Color>> colourSwaps;
    };

    class ResourceManager final : public Singleton<ResourceManager>
    {
    public:
        void Init(const std::string& dataPath);
        [[nodiscard]] TextureHandle LoadTexture(const std::string& file);
        void SetTextureRepeated(const std::string& file, bool isRepeated);
        void CreateRecolouredTexture(const std::string& sourceFile, const std::string& key, const std::vector<std::pair<sf::Color, sf::Color>>& colourSwaps);
        void CreateRecolouredTexture(const std::string& sourceFile, const std::string& key, const std::vector<ImagePatch>& patches, const std::vector<ColourSwapRegion>& regions);
        [[nodiscard]] sf::Font& LoadFont(const std::string& file);
        [[nodiscard]] sf::Sound& LoadSoundEffect(const std::string& file);
        [[nodiscard]] sf::Music& LoadMusic(const std::string& file);
        [[nodiscard]] sf::Shader& LoadShader(const std::string& vertexFile, const std::string& shaderFile);

    private:
        std::string m_DataPath;

        [[nodiscard]] sf::Image ReadImage(const std::string& file) const;
        static void SwapColours(sf::Image& image, const sf::IntRect& area, const std::vector<std::pair<sf::Color, sf::Color>>& colourSwaps);
        void StoreTexture(const std::string& fullKey, const sf::Image& image);

        std::unordered_map<std::string, sf::Texture> m_TexturesUMap;
        std::unordered_map<std::string, sf::Font> m_FontsUMap;
        
        std::unordered_map<std::string, sf::Sound> m_SoundEffectsUMap;
        std::unordered_map<std::string, sf::SoundBuffer> m_SoundBuffersUMap;
        std::unordered_map<std::string, std::unique_ptr<sf::Music>> m_MusicUMap;
        std::map<std::pair<std::string, std::string>, std::unique_ptr<sf::Shader>> m_ShaderBuffersUMap;
    };
}
