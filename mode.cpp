#include "mode.hpp"
#include "numeric.hpp"

MODE::MODE(Command &command, Channel &chan) : Command(command), channel(chan)
{
}

void MODE::parse_mode_changes(User &sender)
{
	prefix = sender.get_nickmask();
	args.erase(args.begin());
	std::string mode_str = args[0];
	args.erase(args.begin());

	while (!mode_str.empty())
	{
		char change_direction = mode_str[0];
		mode_str.erase(0, 1);
		if (change_direction != '+' && change_direction != '-')
			throw Numeric("472", std::string(sender), std::string(1, change_direction), "is unknown mode char to me");
		while (!mode_str.empty() && mode_str[0] != '+' && mode_str[0] != '-')
		{
			char changed_mode = mode_str[0];
			mode_str.erase(0, 1);
			if (changed_mode == 'i')
				changes.push_back(mode_change(change_direction, 'i', ""));
			else if (changed_mode == 't')
				changes.push_back(mode_change(change_direction, 't', ""));
			else if (changed_mode == 'o' || changed_mode == 'k')
			{
				if (!args.empty())
				{
					changes.push_back(mode_change(change_direction, changed_mode, args[0]));
					args.erase(args.begin());
				}
				else
					sender.queue_message(Numeric("696", sender, channel.get_name(), std::string(1, changed_mode), "*", "Not enough parameters"));
			}
			else if (changed_mode == 'l')
			{
				if (change_direction == '-')
					changes.push_back(mode_change(change_direction, changed_mode, "0"));
				else if (!args.empty())
				{
					changes.push_back(mode_change(change_direction, changed_mode, args[0]));
					args.erase(args.begin());
				}
				else
					sender.queue_message(Numeric("696", sender, channel.get_name(), std::string(1, changed_mode), "*", "Not enough parameters"));
			}
			else
				sender.queue_message(Numeric("501", sender, "Unknown mode char"));
		}
	}
}

void MODE::execute_mode_changes(User &sender)
{
	args.clear();
	args.push_back(channel.get_name());
	args.push_back("");
	std::string &mode_str = args[1];

	for (std::vector<mode_change>::iterator change = changes.begin(); change != changes.end(); ++change)
	{
		if (!channel.is_operator(sender))
			sender.queue_message(Numeric("482", sender, channel.get_name(), "You're not channel operator"));
		else if (change->mode == 'i')
		{
			if (channel.set_i(change->change_direction))
				mode_str = mode_str + change->change_direction + change->mode;
		}
		else if (change->mode == 't')
		{
			if (channel.set_t(change->change_direction))
				mode_str = mode_str + change->change_direction + change->mode;
		}
		else if (change->mode == 'o')
		{
			if (channel.set_o(change->change_direction, change->arg, sender))
			{
				mode_str = mode_str + change->change_direction + change->mode;
				args.push_back(change->arg);
			}
		}
		else if (change->mode == 'k')
		{
			if (channel.set_k(change->change_direction, change->arg, sender))
			{
				mode_str = mode_str + change->change_direction + change->mode;
				args.push_back(change->arg);
			}
		}
		else if (change->mode == 'l')
		{
			if (channel.set_l(change->change_direction, change->arg, sender))
			{
				mode_str = mode_str + change->change_direction + change->mode;
				args.push_back(change->arg);
			}
		}
	}
}

const std::string MODE::get_modeset()
{
	if (args.size() >= 2)
		return args[1];
	std::cerr << "MODE::get_modeset: not enough arguments" << std::endl;
	return std::string();
}
