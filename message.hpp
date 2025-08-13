#pragma once

#include <string>
#include <vector>

class Message
{
protected:
	std::string prefix;
	std::string cmd;
	std::vector<std::string> args;

public:
	Message(const std::string &cmd, std::vector<std::string> args, const std::string &prefix = "");
	Message(const Message &x);
	virtual ~Message();
	operator std::string() const;
};
