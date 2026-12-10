#pragma once

#include "data_type/data_type.h"

namespace Resp
{

void AppendEncoded(const DataType::Element& element, std::string& output);

}
