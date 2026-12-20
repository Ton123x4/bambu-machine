#pragma once

#include <filesystem>

namespace Bambu
{
    using FilePath = std::filesystem::path;

    FilePath GetFileStem(const FilePath& filename);

    FilePath GetFileName(const FilePath& filename);

    FilePath GetParentPath(const FilePath& filename);

    FilePath CreateFilePath(const FilePath& first, const FilePath& second = {});

    FilePath ReplaceExtension(const FilePath& filename, const std::string& new_ext);
}
