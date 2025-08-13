#include <iostream>
#include <sstream>
#include "server.hpp"
#include "command.hpp"
#include "numeric.hpp"
#include "target.hpp"
#include "ircserv.hpp"
#include "mode.hpp"
#include <iostream>
#include "utils.hpp"

Command::Command(const std::string &p, const std::string &type, std::string arg1, std::string arg2, std::string arg3)
	: Message(type, std::vector<std::string>(), p)
{
	if (!arg1.empty())
		args.push_back(arg1);
	if (!arg2.empty())
		args.push_back(arg2);
	if (!arg3.empty())
		args.push_back(arg3);
}

Command::Command(const Command &x) : Message(x)
{
}

Command::~Command()
{
}

Command::Command(std::string &input) : Message("UNKNOWN", std::vector<std::string>(), "")
{
	std::istringstream iss(input);
	std::string token;

	if (iss.peek() == '@')
	{
		std::string tags;
		std::getline(iss, tags, ' ');
	}

	if (iss.peek() == ':')
	{
		std::getline(iss, token, ' ');
		prefix = token.substr(1);
	}

	std::getline(iss >> std::ws, token, ' ');
	cmd = token;

	while (iss && !iss.eof() && iss.peek() != ':')
	{
		std::getline(iss >> std::ws, token, ' ');
		args.push_back(token);
	}

	if (iss && iss.peek() == ':')
	{
		iss.get();
		std::getline(iss, token);
		args.push_back(token);
	}

	if (!iss.eof())
		;
}

void Command::execute(Server &server, User &sender)
{
	if (lowercase(cmd) == "cap")
		throw Numeric("421", sender, "Unknown command");
	else if (lowercase(cmd) == "ping")
		throw Command("", "PONG", args[0]);
	else if (lowercase(cmd) == "pass")
	{
		if (sender.is_authenticated())
			throw Numeric("462", sender, "You are already authenticated");
		if (args.empty())
			throw Numeric("461", sender, "Not enough parameters");
		else if (!sender.authenticate(args[0]))
			throw Numeric("464", sender, "Password incorrect");
		return;
	}

	if (!sender.is_authenticated())
	{
		sender.queue_message(Command("", "ERROR", "You should authenticate first"));
		throw &sender;
	}

	else if (lowercase(cmd) == "nick")
	{
		if (args.empty())
			throw Numeric("431", sender, "No nickname given");
		Target target(args[0]);
		if (target.get_type() != NICK_NAME)
			throw Numeric("432", sender, "Erroneous nickname");
		if (server.nick_exists(args[0]))
			throw Numeric("433", sender, args[0], "Nickname is already in use");
		std::string old_nick = sender;
		sender.set_nickname(args[0]);
		if (!sender.is_registered() && sender.has_nickname() && sender.has_username())
			server.welcome_user(sender);
		else if (sender.has_username())
		{
			Command m(old_nick, "NICK", args[0]);
			std::vector<Channel *> channels = server.get_channels(&sender);
			for (std::vector<Channel *>::iterator it = channels.begin(); it != channels.end(); ++it)
				(*it)->broadcast(m, &sender);
			sender.queue_message(m);
			return;
		}
		return;
	}
	else if (lowercase(cmd) == "user")
	{
		if (args.size() < 4)
			throw Numeric("461", sender, "Not enough parameters");
		if (sender.is_registered())
			throw Numeric("462", sender, "You are already registered");
		sender.set_username(args[0]);
		if (!sender.is_registered() && sender.has_nickname() && sender.has_username())
			server.welcome_user(sender);
		return;
	}

	if (!sender.is_registered())
		throw Numeric("451", "*", "You have not registered");

	else if (lowercase(cmd) == "privmsg")
	{
		if (args.size() < 2)
			throw Numeric("461", sender, "Not enough parameters");
		Target t(args[0]);
		if (t.get_type() == CHANNEL_NAME)
		{
			Channel *channel = server.get_channel(args[0]);
			if (channel == NULL)
				throw Numeric("403", sender, "No such channel");
			channel->broadcast(Command(sender.get_nickmask(), "PRIVMSG", t, args[1]), &sender);
		}
		else if (t.get_type() == NICK_NAME)
		{
			User *target = server.get_user(args[0]);
			if (target == NULL)
				throw Numeric("401", sender, "No such nick");
			target->queue_message(Command(sender.get_nickmask(), "PRIVMSG", *target, args[1]));
		}
		else if (!t.empty() && t[0] == '#')
			throw Numeric("403", sender, "No such channel");
		else
			throw Numeric("432", sender, "Erroneous nickname");
	}
	else if (lowercase(cmd) == "join")
	{
		if (args.size() < 1)
			throw Numeric("461", sender, "Not enough parameters");
		std::vector<std::string> channels = split(args[0], ',');
		std::vector<std::string> keys;
		if (args.size() > 1)
			keys = split(args[1], ',');
		for (std::vector<std::string>::iterator ch = channels.begin(), k = keys.begin(); ch != channels.end(); ++ch, k != keys.end() ? ++k : k)
		{
			Target t(*ch);
			if (t.get_type() != CHANNEL_NAME)
			{
				sender.queue_message(Numeric("476", sender, "Bad channel key"));
				continue;
			}
			Channel *channel = server.get_channel(t);
			if (channel == NULL)
				server.create_channel(t)->add_user(sender, true);
			else
			{
				if (channel->get_users().find(&sender) != channel->get_users().end())
				{
					sender.queue_message(Numeric("405", sender, t, "You're already on that channel"));
					continue;
				}
				if (channel->has_mode('k'))
				{
					if (k == keys.end())
					{
						sender.queue_message(Numeric("475", sender, t, "Cannot join channel (+k)"));
						continue;
					}
					else if (!channel->is_valid_key(*k))
					{
						sender.queue_message(Numeric("475", sender, t, "Cannot join channel (+k)"));
						continue;
					}
				}
				channel->add_user(sender);
			}
		}
	}
	else if (lowercase(cmd) == "mode")
	{
		if (args.size() < 1)
			throw Numeric("461", sender, "Not enough parameters");
		Target t(args[0]);
		if (t.get_type() == INVALID)
			throw Numeric("432", sender, "Erroneous nickname");
		if (t.get_type() == NICK_NAME)
			throw Command(sender.get_nickmask(), "MODE", sender, sender.get_modestring());
		Channel *channel = server.get_channel(t);
		if (channel == NULL)
			throw Numeric("403", sender, "No such channel");
		if (channel->get_users().find(&sender) == channel->get_users().end())
			throw Numeric("442", sender, "You're not on that channel");
		if (args.size() == 1)
			throw Numeric("324", sender, args[0], channel->get_mode());
		else if (args.size() == 2 && !args[1].empty() && args[1][0] != '+' && args[1][0] != '-')
			return;
		if (!channel->is_operator(sender))
			throw Numeric("482", sender, "You're not a channel operator");
		prefix = sender.get_nickmask();
		MODE mode = MODE(*this, *channel);
		mode.parse_mode_changes(sender);
		mode.execute_mode_changes(sender);
		if (!mode.get_modeset().empty())
			channel->broadcast(mode, NULL);
	}
	else if (lowercase(cmd) == "kick")
	{
		if (args.size() < 2)
			throw Numeric("461", sender, "Not enough parameters");
		Target channel(args[0]);
		if (channel.get_type() != CHANNEL_NAME)
			throw Numeric("403", sender, "No such channel");
		Channel *c = server.get_channel(args[0]);
		if (c == NULL)
			throw Numeric("403", sender, "No such channel");
		User *u = server.get_user(args[1]);
		if (u == NULL)
			throw Numeric("401", sender, "No such nick");
		c->kick_user(sender, *u, args[1], args.size() > 2 ? args[2] : "");
	}

	else if (lowercase(cmd) == "topic")
	{
		if (args.size() < 1)
			throw Numeric("461", sender, "Not enough parameters");
		if (args.size() > 2)
			throw Numeric("461", sender, "Too many parameters");
		Target t(args[0]);
		if (t.get_type() != CHANNEL_NAME)
			throw Numeric("403", sender, "No such channel");
		Channel *channel = server.get_channel(args[0]);
		if (channel == NULL)
			throw Numeric("403", sender, "No such channel");
		if (args.size() == 1)
			sender.queue_message(Numeric("332", sender, args[0], channel->get_topic()));
		else
			channel->set_topic(sender, args[1]);
	}
	else if (lowercase(cmd) == "invite")
	{
		if (args.size() < 2)
			throw Numeric("461", sender, "Not enough parameters");
		if (args.size() > 2)
			throw Numeric("461", sender, "Too many parameters");
		Target t(args[0]);
		if (t.get_type() != NICK_NAME)
			throw Numeric("432", sender, "Erroneous nickname");
		User *u = server.get_user(args[0]);
		if (u == NULL)
			throw Numeric("401", sender, "No such nick");
		Target c(args[1]);
		if (c.get_type() != CHANNEL_NAME)
			throw Numeric("403", sender, "No such channel");
		Channel *channel = server.get_channel(c);
		if (channel == NULL)
			throw Numeric("403", sender, "No such channel");
		if (channel->get_users().find(&sender) == channel->get_users().end())
			throw Numeric("442", sender, "You're not on that channel");
		if (channel->get_users().find(u) != channel->get_users().end())
			throw Numeric("443", sender, *u, c, "is already on channel");
		if (channel->is_operator(sender))
		{
			channel->invite(sender, *u);
			throw Numeric("341", sender, *u, c);
		}
		else
			throw Numeric("482", sender, "You're not a channel operator");
	}
	else if (lowercase(cmd) == "who" || lowercase(cmd) == "whois")
		;
	else
		throw Numeric("421", sender, "Unknown command");
}

std::vector<std::string> Command::seperate_mode(std::string &mode)
{
	std::vector<std::string> ret;
	if (mode.size() > 0 && mode[0] != '+' && mode[0] != '-')
		return ret;
	for (unsigned int i = 0; i < mode.size(); i++)
	{
		if (mode[i] == '+' || mode[i] == '-')
		{
			std::string sign(1, mode[i]);
			i++;
			while (mode[i] != '+' && mode[i] != '-' && i < mode.size())
			{
				ret.push_back((sign + std::string(1, mode[i])));
				i++;
			}
			i--;
		}
	}
	return ret;
}
