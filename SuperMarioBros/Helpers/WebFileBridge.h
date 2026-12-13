#pragma once
#ifdef __EMSCRIPTEN__
#include <cstdint>
#include <optional>
#include <string>

namespace superMarioBros
{
    enum class WebRequest : std::uint8_t
    {
        LevelFile,
        Upload,
        LevelList,
        Vote,
        Delete
    };

    struct WebResult
    {
        bool isSuccess = false;
        std::string text;
    };

    class WebFileBridge final
    {
    public:
        static void RequestLevelFile();
        static void DownloadTextFile(const std::string& fileName, const std::string& text);
        static void UploadLevelFile(const std::string& levelFile);
        static void RequestOnlineLevels(int page, bool isSortedByLikes);
        static void VoteOnLevel(const std::string& code, int vote);
        static void RequestOnlineLevel(const std::string& code);
        static void DeleteOnlineLevel(const std::string& code, const std::string& deleteKey);
        [[nodiscard]] static std::optional<WebResult> TakeResult(WebRequest request);
    };
}
#endif
