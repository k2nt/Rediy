#pragma once

namespace Net
{

class UniqueFd
{
private:
    int m_fd;

public:
    explicit UniqueFd(int fd);

    ~UniqueFd();

    // Disallow copy semantic
    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    // Allow move semantic
    UniqueFd(UniqueFd&&) noexcept;
    UniqueFd& operator=(UniqueFd&&) noexcept;

    [[nodiscard]] int Get() const noexcept;

private:
    [[nodiscard]] bool valid() const noexcept
    {
        return m_fd >= 0;
    }
};

}
