#pragma once

#include "data_type.h"
#include "resp_config.h"

namespace Resp
{

void AppendEncoded(
    const Element& element,
    std::string& output,
    const Limits& limits = {});

}
