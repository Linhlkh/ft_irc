#include <string>
#include "channel.hpp"
#include "command.hpp"
#include "numeric.hpp"
#include <iostream>
#include <sstream>

Channel::Channel(const std::string &n)
	: name(n), invite_only(false), protected_topic(false), user_limit(0), password("")
{
}

std::string Channel::get_name()
{
	return name;
}

void Channel::add_user(User &user, bool is_operator)
{
	if (user_limit != 0 && users.size() >= user_limit)
	{
		user.queue_message(Numeric("471", user, name, "Cannot join channel (+l)"));
		return;
	}
	if (invite_only && invited.find(&user) == invited.end())
	{
		user.queue_message(Numeric("473", user, name, "Cannot join channel (+i)"));
		return;
	}
	users.insert(&user);
	if (is_operator)
		operators.insert(&user);
	for (std::set<User *>::iterator it = users.begin(); it != users.end(); ++it)
		(*it)->queue_message(Command(user.get_nickmask(), "JOIN", name));
	for (std::set<User *>::iterator u = users.begin(); u != users.end(); ++u)
		user.queue_message(Numeric("353", user, "=", name, (operators.find(*u) != operators.end() ? "@" : "") + std::string(**u)));
	user.queue_message(Numeric("366", user, name, "End of /NAMES list."));
}

std::set<User *> &Channel::get_users()
{
	return users;
}

void Channel::kick_user(User &sender, User &kick, const std::string &user_kicked, const std::string &kick_message)
{
	if (users.find(&sender) == users.end())
		throw Numeric("442", sender, name, "You're not on that channel");
	if (operators.find(&sender) == operators.end())
		throw Numeric("482", sender, "You're not a channel operator");
	if (users.find(&kick) == users.end())
		throw Numeric("441", sender, name, user_kicked, "They're not on that channel");
	broadcast(Command(sender.get_nickmask(), "KICK", name, user_kicked, kick_message));
	users.erase(&kick);
}

User *Channel::get_user(const std::string &nickname)
{
	for (std::set<User *>::iterator u = users.begin(); u != users.end(); ++u)
		if (nickname == std::string(**u))
			return *u;
	return NULL;
}

bool Channel::is_operator(User &user)
{
	return operators.find(&user) != operators.end();
}

void Channel::broadcast(const Message &message, const User *sender)
{
	for (std::set<User *>::iterator it = users.begin(); it != users.end(); ++it)
		if (sender != *it)
			(*it)->queue_message(message);
}

bool Channel::has_mode(char mode)
{
	switch (mode)
	{
	case 'i':
		return invite_only;
	case 't':
		return protected_topic;
	case 'l':
		return user_limit != 0;
	case 'k':
		return !password.empty();
	default:
		return false;
	}
}

std::string Channel::get_mode()
{
	std::vector<std::string> modes;
	std::string mode = "+";
	if (invite_only)
		mode += "i";
	if (protected_topic)
		mode += "t";
	if (user_limit != 0)
	{
		mode += "l";
		std::ostringstream oss;
		oss << user_limit;
		modes.push_back(oss.str());
	}
	if (!password.empty())
	{
		mode += "k";
		modes.push_back(password);
	}
	if (modes.size() > 0)
		for (std::vector<std::string>::iterator it = modes.begin(); it != modes.end(); ++it)
			mode += " " + *it;
	return mode;
}

bool Channel::is_valid_key(const std::string &key)
{
	return key == password;
}

void Channel::set_topic(User &setter, const std::string &new_topic)
{

	if (users.find(&setter) == users.end())
		throw Numeric("442", setter, "You're not on that channel");
	if (protected_topic && !is_operator(setter))
		throw Numeric("482", setter, "You're not a channel operator");
	topic = new_topic;
	broadcast(Command(setter.get_nickmask(), "TOPIC", name, new_topic));
}

const std::string &Channel::get_topic()
{
	return topic;
}

bool Channel::set_i(char sign)
{
	if (sign == '+' && !invite_only)
	{
		invite_only = true;
		return true;
	}
	else if (sign == '-' && invite_only)
	{
		invite_only = false;
		return true;
	}
	return false;
}

bool Channel::set_t(char sign)
{
	if (sign == '+' && !protected_topic)
	{
		protected_topic = true;
		return true;
	}
	else if (sign == '-' && protected_topic)
	{
		protected_topic = false;
		return true;
	}
	return false;
}

bool Channel::set_o(char sign, const std::string &param, User &sender)
{
	if (param.empty())
	{
		sender.queue_message(Numeric("461", sender, "o", "Not enough parameters"));
		return false;
	}
	User *u = get_user(param);
	if (u == NULL)
		sender.queue_message(Numeric("441", sender, param, name, "They're not on that channel"));
	else if (sign == '+' && operators.find(u) == operators.end())
	{
		operators.insert(u);
		return true;
	}
	else if (sign == '-' && operators.find(u) != operators.end())
	{
		operators.erase(u);
		return true;
	}
	return false;
}

bool Channel::set_k(char sign, const std::string &param, User &sender)
{
	if (param.empty())
	{
		sender.queue_message(Numeric("461", sender, "k", "Not enough parameters"));
		return false;
	}
	if (sign == '+' && password.empty())
	{
		password = param;
		return true;
	}
	else if (sign == '-' && !password.empty())
	{
		if (password == param)
		{
			password = "";
			return true;
		}
		else
		{
			sender.queue_message(Numeric("475", sender, name, "Wrong channel key"));
			return false;
		}
	}
	return false;
}

bool Channel::set_l(char sign, const std::string &param, User &sender)
{
	if (param.empty() && sign == '+')
	{
		sender.queue_message(Numeric("461", sender, "l", "Not enough parameters"));
		return false;
	}
	if (sign == '-')
	{
		user_limit = 0;
		return true;
	}
	std::istringstream iss(param);
	long limit;
	iss >> limit;
	if (iss.fail() || !iss.eof() || limit <= 0)
	{
		sender.queue_message(Numeric("696", sender, name, "l", param, "Invalid channel limit"));
		return false;
	}
	if (user_limit != (unsigned long)limit)
	{
		user_limit = (unsigned long)limit;
		return true;
	}
	return false;
}

bool Channel::is_invited(User &user)
{
	return invited.find(&user) != invited.end();
}

void Channel::remove_user(User *user)
{
	operators.erase(user);
	invited.erase(user);
	if (users.find(user) != users.end())
	{
		users.erase(user);
		broadcast(Command(user->get_nickmask(), "PART", name));
		return;
	}
	users.erase(user);
}

bool Channel::invite(User &sender, User &invitee)
{
	if (users.find(&sender) == users.end())
		throw Numeric("442", sender, name, "You're not on that channel");
	if (operators.find(&sender) == operators.end())
		throw Numeric("482", sender, "You're not a channel operator");
	if (users.find(&invitee) != users.end())
		throw Numeric("443", sender, invitee, name, "is already on channel");
	invited.insert(&invitee);
	invitee.queue_message(Command(sender.get_nickmask(), "INVITE", invitee.get_nickmask(), name));
	return true;
}
