#include "encoder.h"

#include <format>
#include <iterator>

#include "resp2/constant/constant.h"

namespace Resp2
{

void AppendEncoded(const Reply& reply, std::string& out)
{
    std::visit(
        [&out](auto&& arg) 
        {
            using T = std::decay_t<decltype(arg)>;

            // Use std::format_to and std::back_inserter to append formatted strings to the output string
            // This directlly appends to the output string without creating intermediate strings

            if constexpr (std::is_same_v<T, SimpleString>)
            {
                std::format_to(std::back_inserter(out), "+{}{}", arg.value, Constant::CRLF);
            }
            else if constexpr (std::is_same_v<T, Error>)
            {
                std::format_to(std::back_inserter(out), "-{}{}", arg.value, Constant::CRLF);
            }
            else if constexpr (std::is_same_v<T, Integer>)
            {
                std::format_to(std::back_inserter(out), ":{}{}", arg.value, Constant::CRLF);
            }
            else if constexpr (std::is_same_v<T, BulkString>)
            {
                std::format_to(
                    std::back_inserter(out),
                    "${}{}{}{}", 
                    arg.value.size(), 
                    Constant::CRLF,
                    arg.value, 
                    Constant::CRLF);
            }
            else if constexpr (std::is_same_v<T, NullBulk>)
            {
                std::format_to(std::back_inserter(out), "${}{}", -1, Constant::CRLF);
            }
            else if constexpr (std::is_same_v<T, Array>)
            {
                std::format_to(std::back_inserter(out), "*{}{}", arg.elements.size(), Constant::CRLF);
            }
            else
            {
                throw std::runtime_error("Unsupported RESP2 reply type");
            }
        },
        reply.value);
}

}
