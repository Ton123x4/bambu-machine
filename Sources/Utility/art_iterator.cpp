#include "arg_iterator.h"

namespace Bambu
{
    bool ArgumentIteratorIsEnd(ArgumentIterator& iterator)
    {
        return iterator.index >= iterator.count;
    }

    bool ArgumentIteratorHasNext(ArgumentIterator& iterator)
    {
        return iterator.index < iterator.count;
    }

    char* ArgumentIteratorPeak(ArgumentIterator& iterator)
    {
        if (ArgumentIteratorHasNext(iterator)) {
            return iterator.arguments[iterator.index];
        }

        return nullptr;
    }

    char* ArgumentIteratorNext(ArgumentIterator& iterator)
    {
        if (ArgumentIteratorHasNext(iterator)) {
            return iterator.arguments[iterator.index++];
        }

        return nullptr;
    }

    char* ArgumentIteratorNext(ArgumentIterator& iterator, const std::string& message)
    {
        if (ArgumentIteratorHasNext(iterator)) {
            return iterator.arguments[iterator.index++];
        }

        throw ArgumentError(message);
    }

    bool ArgumentIteratorMatch(ArgumentIterator& iterator, const std::string& value)
    {
        auto next_arg = ArgumentIteratorPeak(iterator);

        if (next_arg) {
            return next_arg == value;
        }

        return false;
    }

    bool ArgumentIteratorConsume(ArgumentIterator& iterator, const std::string& value)
    {
        bool result = ArgumentIteratorMatch(iterator, value);

        if (result) {
            ArgumentIteratorNext(iterator);
        }

        return result;
    }
}
