#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace chess::storage
{

// Manages local per-user directories and safe file operations for JSON saves and history
class FileStorage
{
public:
    FileStorage();
    explicit FileStorage(std::filesystem::path rootDirectory);

    static std::filesystem::path resolveDefaultRootDirectory();
    static std::string getCurrentTimestamp();
    static std::string sanitizeIdentifier(const std::string& rawId);

    const std::filesystem::path& getRootDirectory() const;
    std::filesystem::path getSavesDirectory() const;
    std::filesystem::path getHistoryDirectory() const;

    bool ensureDirectories(std::string& outError) const;

    std::filesystem::path getSaveFilePath(const std::string& gameId) const;
    std::filesystem::path getHistoryFilePath(const std::string& gameId) const;

    bool fileExists(const std::filesystem::path& filePath) const;
    bool writeFileSafe(const std::filesystem::path& targetPath,
                       const std::string& content,
                       std::string& outError) const;
    bool readFile(const std::filesystem::path& filePath,
                  std::string& outContent,
                  std::string& outError) const;
    bool deleteFile(const std::filesystem::path& filePath, std::string& outError) const;

    std::vector<std::filesystem::path> listJsonFiles(const std::filesystem::path& directory,
                                                     std::string& outError) const;

private:
    std::filesystem::path m_rootDirectory;
};

} // namespace chess::storage
