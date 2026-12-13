#include "WebFileBridge.h"

#ifdef __EMSCRIPTEN__
#include "../Singletons/GameData.h"

#include <array>
#include <cstdlib>
#include <utility>
#include <emscripten.h>

namespace
{
    std::array<std::optional<superMarioBros::WebResult>, 5> g_Results;

    std::string GetLevelServerUrl()
    {
        return superMarioBros::GameData::GetInstance().GetEditorData().levelServerUrl + "/levels";
    }
}

EM_JS_DEPS(webFileBridge, "$stringToNewUTF8,$UTF8ToString");

EM_JS(void, RequestLevelFileJs, (int slot, int maxBytes), {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = '.json,application/json';
    input.addEventListener('change', async () =>
    {
        const file = input.files[0];
        if (!file)
            return;

        const text = await file.slice(0, maxBytes + 1).text();
        _OnWebResult(slot, 1, stringToNewUTF8(text));
    });
    input.click();
});

EM_JS(void, DownloadTextFileJs, (const char* fileName, const char* text), {
    const link = document.createElement('a');
    link.href = URL.createObjectURL(new Blob([UTF8ToString(text)], { type: 'application/json' }));
    link.download = UTF8ToString(fileName);
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(link.href), 1000);
});

EM_JS(void, SendLevelServerRequestJs, (int slot, const char* method, const char* url, const char* body, const char* authorization), {
    const options = { method: UTF8ToString(method), headers: {} };
    if (body)
    {
        options.body = UTF8ToString(body);
        options.headers['Content-Type'] = 'application/json';
    }

    if (authorization)
        options.headers['Authorization'] = 'Bearer ' + UTF8ToString(authorization);

    fetch(UTF8ToString(url), options)
        .then(async (response) =>
        {
            const text = await response.text();
            let message = text;
            if (!response.ok)
            {
                try
                {
                    message = JSON.parse(text).error ?? 'Level server error';
                }
                catch
                {
                    message = 'Level server error';
                }
            }

            _OnWebResult(slot, response.ok ? 1 : 0, stringToNewUTF8(message));
        })
        .catch(() => _OnWebResult(slot, 0, stringToNewUTF8('Could not reach the level server')));
});

extern "C" EMSCRIPTEN_KEEPALIVE void OnWebResult(const int slot, const int isSuccess, char* text)
{
    g_Results[static_cast<size_t>(slot)] = superMarioBros::WebResult{ .isSuccess = isSuccess != 0, .text = std::string{ text } };
    std::free(text);
}

void superMarioBros::WebFileBridge::RequestLevelFile()
{
    RequestLevelFileJs(static_cast<int>(WebRequest::LevelFile), GameData::GetInstance().GetEditorData().levelFileMaxBytes);
}

void superMarioBros::WebFileBridge::DownloadTextFile(const std::string& fileName, const std::string& text)
{
    DownloadTextFileJs(fileName.c_str(), text.c_str());
}

void superMarioBros::WebFileBridge::UploadLevelFile(const std::string& levelFile)
{
    SendLevelServerRequestJs(static_cast<int>(WebRequest::Upload), "POST", GetLevelServerUrl().c_str(), levelFile.c_str(), nullptr);
}

void superMarioBros::WebFileBridge::RequestOnlineLevels(const int page, const bool isSortedByLikes)
{
    const std::string url = GetLevelServerUrl() + "?page=" + std::to_string(page) + "&sort=" + (isSortedByLikes ? "top" : "new");
    SendLevelServerRequestJs(static_cast<int>(WebRequest::LevelList), "GET", url.c_str(), nullptr, nullptr);
}

void superMarioBros::WebFileBridge::VoteOnLevel(const std::string& code, const int vote)
{
    const std::string body = "{\"vote\":" + std::to_string(vote) + "}";
    SendLevelServerRequestJs(static_cast<int>(WebRequest::Vote), "PUT", (GetLevelServerUrl() + "/" + code + "/vote").c_str(), body.c_str(), nullptr);
}

void superMarioBros::WebFileBridge::RequestOnlineLevel(const std::string& code)
{
    SendLevelServerRequestJs(static_cast<int>(WebRequest::LevelFile), "GET", (GetLevelServerUrl() + "/" + code).c_str(), nullptr, nullptr);
}

void superMarioBros::WebFileBridge::DeleteOnlineLevel(const std::string& code, const std::string& deleteKey)
{
    SendLevelServerRequestJs(static_cast<int>(WebRequest::Delete), "DELETE", (GetLevelServerUrl() + "/" + code).c_str(), nullptr, deleteKey.c_str());
}

std::optional<superMarioBros::WebResult> superMarioBros::WebFileBridge::TakeResult(const WebRequest request)
{
    return std::exchange(g_Results[static_cast<size_t>(request)], std::nullopt);
}
#endif
