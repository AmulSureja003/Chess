#include "storage/FileStorage.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace chess::storage
{

namespace
{

std::string readEnvVar(const char* name)
{
#if defined(_WIN32)
    char* buffer = nullptr;
    size_t len = 0;
    if (_dupenv_s(&buffer, &len, name) != 0 || buffer == nullptr)
    {
        return {};
    }
    std::string value(buffer);
    std::free(buffer);
    return value;
#else
    const char* value = std::getenv(name);
    return (value != nullptr) ? std::string(value) : std::string{};
#endif
}

} // namespace

FileStorage::FileStorage()
    : m_rootDirectory(resolveDefaultRootDirectory())
{
}

FileStorage::FileStorage(std::filesystem::path rootDirectory)
    : m_rootDirectory(rootDirectory.empty() ? resolveDefaultRootDirectory()
                                            : std::move(rootDirectory))
{
}

std::filesystem::path FileStorage::resolveDefaultRootDirectory()
{
#if defined(_WIN32)
    const std::string appData = readEnvVar("APPDATA");
    if (!appData.empty())
    {
        return std::filesystem::path(appData) / "ChessGame";
    }
    const std::string userProfile = readEnvVar("USERPROFILE");
    if (!userProfile.empty())
    {
        return std::filesystem::path(userProfile) / "AppData" / "Roaming" / "ChessGame";
    }
#else
    const std::string xdgDataHome = readEnvVar("XDG_DATA_HOME");
    if (!xdgDataHome.empty())
    {
        return std::filesystem::path(xdgDataHome) / "ChessGame";
    }
    const std::string home = readEnvVar("HOME");
    if (!home.empty())
    {
        return std::filesystem::path(home) / ".local" / "share" / "ChessGame";
    }
#endif
    std::error_code ec;
    const auto temp = std::filesystem::temp_directory_path(ec);
    return (!ec ? temp : std::filesystem::current_path()) / "ChessGame";
}

std::string FileStorage::getCurrentTimestamp()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t rawTime = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &rawTime);
#else
    localtime_r(&rawTime, &localTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&localTm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string FileStorage::sanitizeIdentifier(const std::string& rawId)
{
    std::string safe;
    safe.reserve(rawId.size());
    for (unsigned char ch : rawId)
    {
        if (std::isalnum(ch) || ch == '-' || ch == '_')
        {
            safe.push_back(static_cast<char>(ch));
        }
        else
        {
            safe.push_back('_');
        }
    }
    if (safe.empty())
    {
        return "game_unknown";
    }
    return safe;
}

const std::filesystem::path& FileStorage::getRootDirectory() const
{
    return m_rootDirectory;
}

std::filesystem::path FileStorage::getSavesDirectory() const
{
    return m_rootDirectory / "saves";
}

std::filesystem::path FileStorage::getHistoryDirectory() const
{
    return m_rootDirectory / "history";
}

bool FileStorage::ensureDirectories(std::string& outError) const
{
    std::error_code ec;
    std::filesystem::create_directories(getSavesDirectory(), ec);
    if (ec)
    {
        outError = "Failed to create saves directory: " + ec.message();
        return false;
    }

    std::filesystem::create_directories(getHistoryDirectory(), ec);
    if (ec)
    {
        outError = "Failed to create history directory: " + ec.message();
        return false;
    }

    outError.clear();
    return true;
}

std::filesystem::path FileStorage::getSaveFilePath(const std::string& gameId) const
{
    return getSavesDirectory() / (sanitizeIdentifier(gameId) + ".json");
}

std::filesystem::path FileStorage::getHistoryFilePath(const std::string& gameId) const
{
    return getHistoryDirectory() / (sanitizeIdentifier(gameId) + ".json");
}

bool FileStorage::fileExists(const std::filesystem::path& filePath) const
{
    std::error_code ec;
    return std::filesystem::exists(filePath, ec) && std::filesystem::is_regular_file(filePath, ec);
}

bool FileStorage::writeFileSafe(const std::filesystem::path& targetPath,
                                const std::string& content,
                                std::string& outError) const
{
    if (!ensureDirectories(outError))
    {
        return false;
    }

    std::error_code ec;
    const std::filesystem::path parentDir = targetPath.parent_path();
    if (!parentDir.empty())
    {
        std::filesystem::create_directories(parentDir, ec);
        if (ec)
        {
            outError = "Failed to prepare target directory: " + ec.message();
            return false;
        }
    }

    // Reject targets where a directory blocks the destination file itself
    if (std::filesystem::is_directory(targetPath, ec))
    {
        outError = "Target file path is blocked by a directory: " + targetPath.string();
        return false;
    }

    const std::filesystem::path tmpPath(targetPath.string() + ".tmp");
    const std::filesystem::path bakPath(targetPath.string() + ".bak");

    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open())
        {
            outError = "Failed to open temporary save file: " + tmpPath.string();
            return false;
        }

        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.flush();
        if (!out.good())
        {
            out.close();
            std::filesystem::remove(tmpPath, ec);
            outError = "Failed while writing temporary file: " + tmpPath.string();
            return false;
        }
    }

    const bool hadExisting = std::filesystem::exists(targetPath, ec);
    if (hadExisting)
    {
        std::filesystem::remove(bakPath, ec);
        std::filesystem::rename(targetPath, bakPath, ec);
        if (ec)
        {
            std::filesystem::remove(tmpPath, ec);
            outError = "Failed to back up previous file before overwrite: " + ec.message();
            return false;
        }
    }

    std::filesystem::rename(tmpPath, targetPath, ec);
    if (ec)
    {
        const std::string moveError = ec.message();
        std::filesystem::remove(tmpPath, ec);
        if (hadExisting)
        {
            std::error_code restoreEc;
            std::filesystem::rename(bakPath, targetPath, restoreEc);
        }
        outError = "Failed to commit save file: " + moveError;
        return false;
    }

    if (hadExisting)
    {
        std::filesystem::remove(bakPath, ec);
    }

    outError.clear();
    return true;
}

bool FileStorage::readFile(const std::filesystem::path& filePath,
                           std::string& outContent,
                           std::string& outError) const
{
    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec) || !std::filesystem::is_regular_file(filePath, ec))
    {
        outError = "File does not exist: " + filePath.string();
        return false;
    }

    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open())
    {
        outError = "Failed to open file: " + filePath.string();
        return false;
    }

    std::ostringstream oss;
    oss << in.rdbuf();
    if (in.bad())
    {
        outError = "Failed while reading file: " + filePath.string();
        return false;
    }

    outContent = oss.str();
    outError.clear();
    return true;
}

bool FileStorage::deleteFile(const std::filesystem::path& filePath, std::string& outError) const
{
    std::error_code ec;
    if (!std::filesystem::exists(filePath, ec))
    {
        outError = "File does not exist: " + filePath.string();
        return false;
    }

    if (!std::filesystem::remove(filePath, ec) || ec)
    {
        outError = "Failed to delete file: " + (ec ? ec.message() : filePath.string());
        return false;
    }

    outError.clear();
    return true;
}

std::vector<std::filesystem::path> FileStorage::listJsonFiles(
    const std::filesystem::path& directory,
    std::string& outError) const
{
    std::vector<std::filesystem::path> files;
    std::error_code ec;
    if (!std::filesystem::exists(directory, ec))
    {
        outError.clear();
        return files;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory, ec))
    {
        if (ec)
        {
            outError = "Error scanning directory: " + ec.message();
            return files;
        }
        std::error_code entryEc;
        if (entry.is_regular_file(entryEc) && entry.path().extension() == ".json")
        {
            files.push_back(entry.path());
        }
    }

    std::sort(files.begin(), files.end());
    outError.clear();
    return files;
}

} // namespace chess::storage
