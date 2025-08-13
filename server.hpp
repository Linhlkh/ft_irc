#pragma once

#include <map>
#include <csignal>
#include <netinet/in.h>
#include "user.hpp"
#include "channel.hpp"

class User;
class Channel;
class Message;

class Server
{
	unsigned short port;
	std::string password;
	int server_fd;
	struct sockaddr_in address;
	volatile sig_atomic_t &signal;
	std::map<int, User> fd_user;
	std::map<std::string, Channel> channels;
	std::set<User *> dead_users;
	std::set<User *> operators;

public:
	Server(unsigned short port, const std::string &password,
		   volatile sig_atomic_t &signal);
	~Server();
	void run();
	bool nick_exists(const std::string &nick);
	User *get_user(std::string nick);
	bool verify_password(const std::string &pass) const;
	Channel *get_channel(const std::string &name);
	Channel *create_channel(const std::string &name);
	void welcome_user(User &user);
	void remove_user(User *user);
	void remove_all_users();
	std::vector<Channel *> get_channels(User *user);
};
