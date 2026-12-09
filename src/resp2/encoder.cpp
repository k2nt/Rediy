#include "encoder.h"

#include <format>
#include <iterator>
#include <stdexcept>

#include "resp2/constant/constant.h"

namespace Resp2
{
    namespace
    {

    struct ReplyEncoder
    {
        std::string& Out;

        void operator()(const SimpleString& arg) const
        {
            if (arg.Value.find_first_of(Constant::CRLF) != std::string::npos)
            {
                throw std::invalid_argument("SimpleString contains CR or LF");
            }

            std::format_to(
                std::back_inserter(this->Out),
                "+{}{}",
                arg.Value,
                Constant::CRLF);
        }

        void operator()(const Error& arg) const
        {
            if (arg.Value.find_first_of(Constant::CRLF) != std::string::npos)
            {
                throw std::invalid_argument("Error contains CR or LF");
            }

            std::format_to(
                std::back_inserter(this->Out),
                "-{}{}",
                arg.Value,
                Constant::CRLF);
        }

        void operator()(const Integer& arg) const
        {
            std::format_to(
                std::back_inserter(this->Out),
                ":{}{}",
                arg.Value,
                Constant::CRLF);
        }

        void operator()(const BulkString& arg) const
        {
            std::format_to(
                std::back_inserter(this->Out),
                "${}{}{}{}",
                arg.Value.size(),
                Constant::CRLF,
                arg.Value,
                Constant::CRLF);
        }

        void operator()(const NullBulk&) const
        {
            std::format_to(
                std::back_inserter(this->Out),
                "${}{}",
                -1,
                Constant::CRLF);
        }

        void operator()(const Array& arg) const
        {
            std::format_to(
                std::back_inserter(this->Out),
                "*{}{}",
                arg.Elements.size(),
                Constant::CRLF);

            for (const auto& element : arg.Elements)
            {
                AppendEncoded(element, this->Out);
            }
        }
    };

    }

void AppendEncoded(const Reply& reply, std::string& out)
{
    std::visit(ReplyEncoder{out}, reply.Value);
}

}
