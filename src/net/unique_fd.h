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
    UniqueFd(UniqueFd&&);
    UniqueFd& operator=(UniqueFd&&);

    [[nodiscard]] int Get() const;

private:
    [[nodiscard]] bool valid() const
    {
        return m_fd >= 0;
    }
};

}
