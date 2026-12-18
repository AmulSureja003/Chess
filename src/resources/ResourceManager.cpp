#include "resources/ResourceManager.hpp"

#include <iostream>
#include <utility>

namespace chess::resources
{

bool ResourceManager::loadTexture(const std::string& id, const std::filesystem::path& filePath)
{
    if (hasTexture(id))
    {
        return true;
    }

    if (!std::filesystem::exists(filePath))
    {
        m_lastError = "Texture file not found (" + id + "): " + filePath.string();
        std::cerr << "[ResourceManager] " << m_lastError << '\n';
        return false;
    }

    sf::Texture texture;
    if (!texture.loadFromFile(filePath))
    {
        m_lastError = "Failed to decode texture (" + id + "): " + filePath.string();
        std::cerr << "[ResourceManager] " << m_lastError << '\n';
        return false;
    }

    texture.setSmooth(true);
    m_textures.emplace(id, std::move(texture));
    m_lastError.clear();
    return true;
}

bool ResourceManager::loadFont(const std::string& id, const std::filesystem::path& filePath)
{
    if (hasFont(id))
    {
        return true;
    }

    if (!std::filesystem::exists(filePath))
    {
        m_lastError = "Font file not found (" + id + "): " + filePath.string();
        std::cerr << "[ResourceManager] " << m_lastError << '\n';
        return false;
    }

    sf::Font font;
    if (!font.openFromFile(filePath))
    {
        m_lastError = "Failed to open font (" + id + "): " + filePath.string();
        std::cerr << "[ResourceManager] " << m_lastError << '\n';
        return false;
    }

    font.setSmooth(true);
    m_fonts.emplace(id, std::move(font));
    m_lastError.clear();
    return true;
}

const sf::Texture* ResourceManager::getTexture(const std::string& id) const
{
    const auto it = m_textures.find(id);
    return (it != m_textures.end()) ? &it->second : nullptr;
}

const sf::Font* ResourceManager::getFont(const std::string& id) const
{
    const auto it = m_fonts.find(id);
    return (it != m_fonts.end()) ? &it->second : nullptr;
}

bool ResourceManager::hasTexture(const std::string& id) const
{
    return m_textures.find(id) != m_textures.end();
}

bool ResourceManager::hasFont(const std::string& id) const
{
    return m_fonts.find(id) != m_fonts.end();
}

const std::string& ResourceManager::getLastError() const
{
    return m_lastError;
}

void ResourceManager::clear()
{
    m_textures.clear();
    m_fonts.clear();
    m_lastError.clear();
}

} // namespace chess::resources
