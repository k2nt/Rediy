#include <stdexcept>
#include <utility>

#include "data_type.h"
#include "resp/util/util.h"

namespace Resp
{

SimpleString::SimpleString(std::string value)
    : Value(std::move(value))
{
    this->validate();
}

void SimpleString::validate() const
{
    if (Util::ContainsLineBreak(this->Value))
    {
        throw std::invalid_argument("Simple string contains line break");
    }
}

SimpleError::SimpleError(std::string value)
    : Value(std::move(value))
{
    this->validate();
}

void SimpleError::validate() const
{
    if (Util::ContainsLineBreak(this->Value))
    {
        throw std::invalid_argument("Simple error contains line break");
    }
}

}
