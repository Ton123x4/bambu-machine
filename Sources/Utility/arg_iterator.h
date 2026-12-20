#pragma once

#include <stdexcept>
#include <string>

namespace Bambu
{
    struct ArgumentIterator {
        char** arguments;
        int count;
        int index;
    };

    struct ArgumentError : public std::invalid_argument {
        const std::string message;

        explicit ArgumentError(const std::string& message)
            : std::invalid_argument(message) {}
    };

    bool ArgumentIteratorIsEnd(ArgumentIterator& iterator);

    bool ArgumentIteratorHasNext(ArgumentIterator& iterator);

    char* ArgumentIteratorPeak(ArgumentIterator& iterator);

    char* ArgumentIteratorNext(ArgumentIterator& iterator);

    char* ArgumentIteratorNext(ArgumentIterator& iterator, const std::string& message);

    bool ArgumentIteratorMatch(ArgumentIterator& iterator, const std::string& value);

    bool ArgumentIteratorConsume(ArgumentIterator& iterator, const std::string& value);

}
