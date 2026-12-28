#pragma once
#include "http.hpp"

// Выдаём только описание API и статические файлы Swagger UI.
// Значение пути из запроса не используется как имя файла на диске.
namespace swagger {
inline http::Response document(const http::Request& req) {
    struct Asset { const char* url; const char* file; const char* mime; };
    static const Asset assets[] = {
        {"/openapi.yaml", "openapi.yaml", "application/yaml; charset=utf-8"},
        {"/swagger", "swagger/swagger.html", "text/html; charset=utf-8"},
        {"/swagger/index.css", "swagger/index.css", "text/css"},
        {"/swagger/swagger-ui.css", "swagger/swagger-ui.css", "text/css"},
        {"/swagger/swagger-ui-bundle.js", "swagger/swagger-ui-bundle.js", "text/javascript"},
        {"/swagger/swagger-ui-standalone-preset.js", "swagger/swagger-ui-standalone-preset.js", "text/javascript"},
        {"/swagger/swagger-initializer.js", "swagger/swagger-initializer.js", "text/javascript"},
        {"/swagger/favicon-16x16.png", "swagger/favicon-16x16.png", "image/png"},
        {"/swagger/favicon-32x32.png", "swagger/favicon-32x32.png", "image/png"}
    };
    const std::string url = req.path == "/" || req.path == "/swagger/" ? "/swagger" : req.path;
    for (const auto& asset : assets) {
        if (url != asset.url) continue;
        if (req.method != "GET")
            return http::error(405, "Используйте GET.", "GET");
        return http::file(asset.file, asset.mime);
    }
    return http::error(404, "Путь не найден.");
}
}
