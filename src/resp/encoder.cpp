#include <format>
#include <iterator>
#include <stdexcept>
#include <variant>

#include "encoder.h"
#include "data_type/data_type.h"
#include "constant/constant.h"
#include "util/util.h"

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

        void operator()(const DataType::SimpleString& element) const
        {
            if (Util::ContainsLineBreak(element.Value))
            {
                throw std::invalid_argument("Simple string contains line break");
            }

            std::format_to(std::back_inserter(this->m_output), 
                "+{}{}", 
                element.Value, 
                Constant::CRLF);
        }

        void operator()(const DataType::SimpleError& error) const
        {
            if (Util::ContainsLineBreak(error.Value))
            {
                throw std::invalid_argument("Simple error contains line break");
            }

            std::format_to(
                std::back_inserter(this->m_output), 
                "-{}{}", 
                error.Value, 
                Constant::CRLF);
        }

        void operator()(const DataType::Integer& element) const
        {
            std::format_to(
                std::back_inserter(this->m_output), 
                ":{}{}", 
                element.Value, 
                Constant::CRLF);
        }

        void operator()(const DataType::BulkString& element) const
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

        void operator()(const DataType::NullBulkString&) const
        {
            std::format_to(
                std::back_inserter(this->m_output), 
                "$-1{}", 
                Constant::CRLF);
        }

        void operator()(const DataType::Array& array) const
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
    const DataType::Element& element,
    std::string& output,
    const Limits& limits)
{
    ValidateLimits(limits);
    std::visit(Encoder{output, limits}, element.Value);
}

}
