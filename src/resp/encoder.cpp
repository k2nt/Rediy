#include <format>
#include <iterator>
#include <stdexcept>
#include <variant>

#include "encoder.h"
#include "data_type.h"
#include "constant/constant.h"

namespace Resp
{

    namespace
    {

    class Encoder
    {
    public:
        Encoder(
            std::string& output,
            const Limits& limits,
            std::size_t nestingDepth = 0)
            : m_output(output), m_limits(limits), m_nestingDepth(nestingDepth) {}

        void operator()(const SimpleString& element) const
        {
            std::format_to(std::back_inserter(this->m_output), 
                "+{}{}", 
                element.Value, 
                Constant::CRLF);
        }

        void operator()(const SimpleError& error) const
        {
            std::format_to(
                std::back_inserter(this->m_output), 
                "-{}{}", 
                error.Value, 
                Constant::CRLF);
        }

        void operator()(const Integer& element) const
        {
            std::format_to(
                std::back_inserter(this->m_output), 
                ":{}{}", 
                element.Value, 
                Constant::CRLF);
        }

        void operator()(const BulkString& element) const
        {
            if (element.Value.size() > this->m_limits.MaxBulkSizeBytes)
            {
                throw std::invalid_argument("Bulk string exceeds max length");
            }

            std::format_to(
                std::back_inserter(this->m_output), 
                "${}{}{}{}", 
                element.Value.size(), 
                Constant::CRLF,
                element.Value,
                Constant::CRLF);
        }

        void operator()(const NullBulkString&) const
        {
            std::format_to(
                std::back_inserter(this->m_output), 
                "$-1{}", 
                Constant::CRLF);
        }

        void operator()(const Array& array) const
        {
            if (array.Elements.size() > this->m_limits.MaxArrayLength)
            {
                throw std::invalid_argument("Array exceeds max length");
            }

            if (this->m_nestingDepth >= this->m_limits.MaxNestingDepth)
            {
                throw std::invalid_argument("Array exceeds max nesting depth");
            }

            std::format_to(
                std::back_inserter(this->m_output), 
                "*{}{}", 
                array.Elements.size(), 
                Constant::CRLF);

            for (const auto& e : array.Elements)
            {
                std::visit(
                    Encoder{
                        this->m_output,
                        this->m_limits,
                        this->m_nestingDepth + 1},
                    e.Value);
            }
        }

    private:
        std::string& m_output;
        const Limits& m_limits;
        std::size_t m_nestingDepth;
    };
        
    }

void AppendEncoded(
    const Element& element,
    std::string& output,
    const Limits& limits)
{
    std::visit(Encoder{output, limits}, element.Value);
}

}
