#include <format>
#include <iterator>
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
        explicit Encoder(std::string& output) 
            : m_output(output) {}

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
            std::format_to(
                std::back_inserter(this->m_output), 
                "*{}{}", 
                array.Elements.size(), 
                Constant::CRLF);

            for (const auto& e : array.Elements)
            {
                std::visit(*this, e.Value);
            }
        }

    private:
        std::string& m_output;
    };
        
    }

void AppendEncoded(const DataType::Element& element, std::string& output)
{
    std::visit(Encoder{output}, element.Value);
}

}
