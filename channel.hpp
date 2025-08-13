#pragma once

#include <set>
#include <string>
#include "user.hpp"
#include "message.hpp"

class User;

class Channel
{
	std::string name;
	std::string topic;
	std::set<User *> users;
	std::set<User *> operators;
	bool invite_only;
	bool protected_topic;
	unsigned long user_limit;
	std::string password;
	std::set<User *> invited;

public:
	Channel(const std::string &name);
	std::string get_name();
	void add_user(User &user, bool is_operator = false);
	void kick_user(User &sender, User &kick, const std::string &user_kicked, const std::string &kick_message);
	void broadcast(const Message &m, const User *sender = NULL);
	std::set<User *> &get_users();
	User *get_user(const std::string &nickname);
	bool is_operator(User &user);
	bool has_mode(char mode);
	bool is_valid_key(const std::string &key);
	void set_topic(User &setter, const std::string &new_topic);
	bool invite(User &sender, User &invitee);
	bool is_invited(User &user);
	const std::string &get_topic();
	std::string get_mode();
	bool set_i(char sign);
	bool set_t(char sign);
	bool set_o(char sign, const std::string &param, User &sender);
	bool set_k(char sign, const std::string &param, User &sender);
	bool set_l(char sign, const std::string &param, User &sender);
	void remove_user(User *user);
};
