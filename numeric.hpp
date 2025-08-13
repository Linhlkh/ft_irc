#pragma once

#include "message.hpp"

class Numeric : public Message
{
public:
	Numeric(std::string code, std::string arg1 = "", std::string arg2 = "", std::string arg3 = "", std::string arg4 = "", std::string arg5 = "");
};
