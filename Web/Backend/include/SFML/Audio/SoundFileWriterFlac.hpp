#pragma once
#include <SFML/Audio/SoundFileWriter.hpp>

#include <filesystem>
#include <vector>
#include <cstdint>

namespace sf::priv
{
    class SoundFileWriterFlac final : public SoundFileWriter
    {
    public:
        [[nodiscard]] static bool check(const std::filesystem::path& filename);
        [[nodiscard]] bool open(const std::filesystem::path& filename, unsigned int sampleRate, unsigned int channelCount, const std::vector<SoundChannel>& channelMap) override;
        void write(const std::int16_t* samples, std::uint64_t count) override;
    };
}
