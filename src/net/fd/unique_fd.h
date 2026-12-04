#pragma once

#include <utility>
#include <unistd.h>

namespace Net::Fd
{

/**
 * Owns a POSIX file descriptor and closes it when the owner goes out of scope.
 * Copying is disabled so that ownership can be transferred only by moving.
 */
class UniqueFd
{
private:
    int m_fd;

public:
    /**
     * Adopts the descriptor without duplicating it.
     *
     * @param fd An open descriptor whose ownership the caller relinquishes,
     *           or -1 to construct an empty owner.
     */
    explicit UniqueFd(int fd);

    /**
     * Attempts to close the owned descriptor without reporting close errors.
     * Does nothing if this object is empty.
     */
    ~UniqueFd();

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    /**
     * Transfers ownership without closing or duplicating the descriptor.
     *
     * @param other The source owner. After the move, its Get() returns -1.
     */
    UniqueFd(UniqueFd&& other);

    /**
     * Closes the currently owned descriptor, if any, before taking ownership
     * from the source. Self-assignment leaves the descriptor unchanged.
     *
     * @param other The source owner. It becomes empty unless it is this object.
     * @return A reference to this owner.
     */
    UniqueFd& operator=(UniqueFd&& other);

    /**
     * Borrows the descriptor for use with APIs that do not take ownership.
     * The caller must not close it.
     *
     * @return The stored descriptor, or -1 after a move from this object.
     */
    [[nodiscard]] int Get() const;

private:
    /**
     * Checks the stored descriptor number without querying the operating system.
     *
     * @return True if the stored descriptor is nonnegative, false otherwise.
     */
    [[nodiscard]] bool valid() const
    {
        return m_fd >= 0;
    }

    /**
     * Marks this owner empty before attempting to close its descriptor.
     * Close errors are ignored and never retried. Repeated calls do nothing
     * until this object takes ownership of another descriptor.
     */
    void closeSocket() noexcept
    {
        const int fd = std::exchange(this->m_fd, -1);
        if (fd >= 0)
        {
            ::close(fd);
        }
    }
};

}
