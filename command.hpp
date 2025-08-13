#pragma once

#include "user.hpp"
#include "message.hpp"

class Command : public Message
{
public:
	Command(std::string &input);
	Command(const std::string &prefix, const std::string &type, std::string arg1 = "", std::string arg2 = "", std::string arg3 = "");
	Command(const Command &x);
	virtual ~Command();
	void execute(Server &server, User &sender);
	std::vector<std::string> seperate_mode(std::string &mode);
	std::string &get_prefix();
};
