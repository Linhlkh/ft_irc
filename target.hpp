#pragma once
#include <string>

enum target_type
{
	NICK_NAME,
	CHANNEL_NAME,
	INVALID
};

class Target : public std::string
{
protected:
	target_type type;

public:
	Target(std::string target);
	target_type get_type() const;
	std::string lowercase() const;
};
