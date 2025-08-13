#include "target.hpp"
#include "numeric.hpp"
#include "ircserv.hpp"
#include <iostream>

Target::Target(std::string target)
	: std::string(target), type(INVALID)
{
	if (target.empty())
	{
		type = INVALID;
	}
	else if (target[0] == CHANNEL_PREFIX)
		type = CHANNEL_NAME;
	else
		type = NICK_NAME;

	if (type == NICK_NAME)
	{
		if (target.length() > NICK_NAME_MAX_LENGTH)
		{
			type = INVALID;
		}
		for (size_t i = 0; i < target.length(); i++)
		{
			if (!std::isalnum(target[i]) && std::string("[]\\{}|_").find(target[i]) == std::string::npos)
			{
				type = INVALID;
				break;
			}
		}
	}
	else if (type == CHANNEL_NAME)
	{
		if (target.length() > CHANNEL_NAME_MAX_LENGTH)
		{
			std::cout << "Channel name is too long" << std::endl;
			type = INVALID;
		}
		for (size_t i = 1; i < target.length(); i++)
		{
			if (target[i] == ' ' || target[i] == '\a' || target[i] == ',')
			{
				std::cout << "Channel name contains invalid character: " << target[i] << std::endl;
				type = INVALID;
				break;
			}
		}
	}
}

target_type Target::get_type() const
{
	return type;
}

std::string Target::lowercase() const
{
	std::string lower = *this;
	for (std::string::iterator it = lower.begin(); it != lower.end(); ++it)
		if (*it >= 'A' && *it <= 'Z')
			*it = static_cast<char>(*it + 32);
	return lower;
}
