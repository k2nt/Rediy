#pragma once

#include "data_type/data_type.h"
#include "resp_config.h"

namespace Resp
{

void AppendEncoded(
    const DataType::Element& element,
    std::string& output,
    const Limits& limits = {});

}
