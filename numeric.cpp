#include "numeric.hpp"

Numeric::Numeric(std::string code, std::string arg1, std::string arg2, std::string arg3, std::string arg4, std::string arg5)
	: Message(code, std::vector<std::string>(), "")
{
	if (!arg1.empty())
		args.push_back(arg1);
	if (!arg2.empty())
		args.push_back(arg2);
	if (!arg3.empty())
		args.push_back(arg3);
	if (!arg4.empty())
		args.push_back(arg4);
	if (!arg5.empty())
		args.push_back(arg5);
}
