#include <stdexcept>
#include <unistd.h>

#include "unique_fd.h"

namespace Net
{

UniqueFd::UniqueFd(int fd)
    : m_fd(fd) {}

UniqueFd::~UniqueFd()
{
    if (this->valid())
    {
        ::close(this->m_fd);
    }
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
        if (this->valid())
        {
            ::close(this->m_fd);
        }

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
