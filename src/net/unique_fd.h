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

    void closeSocket() const
    {
        if (this->valid())
        {
            const int closeResult = ::close(m_fd);
            if (closeResult == -1)
            {
                throw std::system_error(
                    errno, 
                    std::generic_category(), 
                    "Failed to close socket");
            }
        }
    }
};

}
