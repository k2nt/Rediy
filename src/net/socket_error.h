#pragma once

#include <cerrno>

namespace Net
{

enum class AcceptErrorAction
{
    Retry,
    Backoff,
    Fatal
};

[[nodiscard]] constexpr AcceptErrorAction ClassifyAcceptError(int err) noexcept
{
    switch (err)
    {
        case EINTR:
        case ECONNABORTED:
#ifdef EPROTO
        case EPROTO:
#endif
            return AcceptErrorAction::Retry;

        case EMFILE:
        case ENFILE:
        case ENOBUFS:
        case ENOMEM:
            return AcceptErrorAction::Backoff;

        default:
            return AcceptErrorAction::Fatal;
    }
}

}
