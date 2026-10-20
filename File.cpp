#include "File.hpp"
#include <fstream>

std::optional<std::string> ReadFile(const std::string &path)
{
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in)
    {
        return std::nullopt;
    }
    std::streamoff size = in.tellg();
    if (size < 0)
    {
        return std::nullopt;
    }
    std::string content(static_cast<std::size_t>(size), '\0');
    in.seekg(0, std::ios::beg);
    in.read(content.data(), size);
    if (!in)
    {
        return std::nullopt;
    }
    return content;
}

bool WriteFile(const std::string &path, const std::string &content)
{
    std::ofstream out(path, std::ios::binary);
    out.write(content.data(), content.size());
    return static_cast<bool>(out);
}
