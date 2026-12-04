#include <stdexcept>
#include <unistd.h>

#include "unique_fd.h"

namespace Net::Fd
{

UniqueFd::UniqueFd(int fd)
    : m_fd(fd) {}

UniqueFd::~UniqueFd()
{
    this->closeSocket();
}

UniqueFd::UniqueFd(UniqueFd&& other)
{
    this->m_fd = other.m_fd;
    other.m_fd = -1;
}

UniqueFd& UniqueFd::operator=(UniqueFd&& other)
{
    if (this != &other)
    {
        this->closeSocket();
        this->m_fd = other.m_fd;
        other.m_fd = -1;
    }

    return *this;
}

int UniqueFd::Get() const
{
    return this->m_fd;
}

}
