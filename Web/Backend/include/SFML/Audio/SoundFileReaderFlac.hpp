#pragma once
#include <SFML/Audio/SoundFileReader.hpp>

#include <optional>
#include <cstdint>

namespace sf
{
    class InputStream;
}

namespace sf::priv
{
    class SoundFileReaderFlac final : public SoundFileReader
    {
    public:
        [[nodiscard]] static bool check(InputStream& stream);
        [[nodiscard]] std::optional<Info> open(InputStream& stream) override;
        void seek(std::uint64_t sampleOffset) override;
        [[nodiscard]] std::uint64_t read(std::int16_t* samples, std::uint64_t maxCount) override;
    };
}
