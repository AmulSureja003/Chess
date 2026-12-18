#include "gui/Application.hpp"

#include <filesystem>

int main(int /*argc*/, char* argv[])
{
    const std::filesystem::path exePath = (argv != nullptr && argv[0] != nullptr)
                                              ? std::filesystem::path(argv[0])
                                              : std::filesystem::path{};
    chess::gui::Application app(exePath);
    return app.run();
}
