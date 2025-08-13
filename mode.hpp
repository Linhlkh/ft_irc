#pragma once
#include <vector>
#include <string>
#include <iostream>
#include "channel.hpp"
#include "command.hpp"

struct mode_change
{
	mode_change(char cd, char m, std::string a) : change_direction(cd), mode(m), arg(a) {}
	char change_direction;
	char mode;
	std::string arg;
};

class MODE : public Command
{
	Channel &channel;
	std::vector<mode_change> changes;

public:
	MODE(Command &cmd, Channel &chan);
	void parse_mode_changes(User &sender);
	void execute_mode_changes(User &sender);
	const std::string get_modeset();
};
