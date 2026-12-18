#pragma once

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <filesystem>
#include <string>
#include <unordered_map>

namespace chess::resources
{

// Loads, caches, and reuses SFML textures and fonts with RAII ownership
class ResourceManager
{
public:
    bool loadTexture(const std::string& id, const std::filesystem::path& filePath);
    bool loadFont(const std::string& id, const std::filesystem::path& filePath);

    // Non-owning observer pointers; lifetime remains managed by ResourceManager
    const sf::Texture* getTexture(const std::string& id) const;
    const sf::Font* getFont(const std::string& id) const;

    bool hasTexture(const std::string& id) const;
    bool hasFont(const std::string& id) const;

    const std::string& getLastError() const;
    void clear();

private:
    std::unordered_map<std::string, sf::Texture> m_textures;
    std::unordered_map<std::string, sf::Font> m_fonts;
    std::string m_lastError;
};

} // namespace chess::resources
