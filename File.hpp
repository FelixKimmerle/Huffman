#pragma once
#include <optional>
#include <string>

std::optional<std::string> ReadFile(const std::string &path);
bool WriteFile(const std::string &path, const std::string &content);
