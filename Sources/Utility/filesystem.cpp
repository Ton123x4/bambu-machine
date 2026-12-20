#include "filesystem.h"
#include <filesystem>

namespace Bambu
{
    FilePath GetFileStem(const FilePath& filename)
    {
        return filename.stem();
    }

    FilePath GetFileName(const FilePath& filename)
    {
        return filename.filename();
    }

    FilePath GetParentPath(const FilePath& filename)
    {
        return std::filesystem::weakly_canonical(filename.parent_path());
    }

    FilePath CreateFilePath(const FilePath& first, const FilePath& second)
    {
        return std::filesystem::weakly_canonical(first / second);
    }

    FilePath ReplaceExtension(const FilePath& filename, const std::string& new_ext)
    {
        return FilePath(filename).replace_extension(new_ext);
    }
}
