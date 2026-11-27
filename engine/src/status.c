#include "pada.h"

const char *pada_status_text(pada_status status)
{
    switch (status) {
    case PADA_OK:
        return "no error";
    case PADA_ERROR_ARGUMENT:
        return "a required value is missing or invalid";
    case PADA_ERROR_UTF8:
        return "the text is not valid UTF-8";
    case PADA_ERROR_MEMORY:
        return "out of memory";
    case PADA_ERROR_IO:
        return "the file cannot be read or opened";
    case PADA_ERROR_DATABASE:
        return "the dictionary database reported an error";
    case PADA_ERROR_FORMAT:
        return "the file is not a supported Pada dictionary";
    case PADA_ERROR_NOT_FOUND:
        return "the item does not exist";
    case PADA_ERROR_AUDIO:
        return "the audio cannot be decoded or played";
    }
    return "unknown error";
}
