#include "unique_fd.h"

namespace Net::Fd
{

UniqueFd::UniqueFd(int fd)
    : m_fd(fd) {}

UniqueFd::~UniqueFd()
{
    this->closeSocket();
}

UniqueFd::UniqueFd(UniqueFd&& other) noexcept
    : m_fd(std::exchange(other.m_fd, -1)) {}

UniqueFd& UniqueFd::operator=(UniqueFd&& other) noexcept
{
    if (this != &other)
    {
        this->closeSocket();
        this->m_fd = std::exchange(other.m_fd, -1);
    }

    return *this;
}

int UniqueFd::Get() const
{
    return this->m_fd;
}

}
