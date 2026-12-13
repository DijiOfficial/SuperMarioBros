#include <SFML/Audio/SoundFileReaderFlac.hpp>
#include <SFML/Audio/SoundFileWriterFlac.hpp>

bool sf::priv::SoundFileReaderFlac::check(InputStream&)
{
    return false;
}

std::optional<sf::SoundFileReader::Info> sf::priv::SoundFileReaderFlac::open(InputStream&)
{
    return std::nullopt;
}

void sf::priv::SoundFileReaderFlac::seek(std::uint64_t)
{
}

std::uint64_t sf::priv::SoundFileReaderFlac::read(std::int16_t*, std::uint64_t)
{
    return 0;
}

bool sf::priv::SoundFileWriterFlac::check(const std::filesystem::path&)
{
    return false;
}

bool sf::priv::SoundFileWriterFlac::open(const std::filesystem::path&, unsigned int, unsigned int, const std::vector<SoundChannel>&)
{
    return false;
}

void sf::priv::SoundFileWriterFlac::write(const std::int16_t*, std::uint64_t)
{
}
