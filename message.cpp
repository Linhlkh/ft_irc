#include <iostream>
#include <sstream>
#include "message.hpp"
#include "ircserv.hpp"

Message::Message(const std::string &c, std::vector<std::string> as, const std::string &p)
	: prefix(p), cmd(c), args(as) {}

Message::Message(const Message &x)
	: prefix(x.prefix), cmd(x.cmd), args(x.args) {}

Message::~Message() {}

Message::operator std::string() const
{
	std::ostringstream oss;
	if (!prefix.empty())
		oss << ":" << prefix << " ";
	oss << cmd;
	for (std::vector<std::string>::const_iterator it = args.begin(); it != args.end(); ++it)
		if (it + 1 == args.end())
			oss << " :" << *it;
		else if (it->empty())
		{
		}
		else
			oss << " " << *it;
	if (oss.str().size() > MAX_MESSAGE_SIZE)
		return oss.str().substr(0, MAX_MESSAGE_SIZE - EOL_LEN);
	return oss.str();
}
