#pragma once

#include <queue>
#include "server.hpp"
#include "numeric.hpp"

class Server;

class User
{
	Server &server;
	int user_fd;
	struct sockaddr_in address;
	int epoll_fd;
	bool authenticated;
	bool registered;
	std::string nickname, username;
	std::string incoming_buffer, outgoing_buffer;
	std::queue<std::string> incoming_messages;

public:
	User(Server &s, int user_fd, struct sockaddr_in user_address, int epoll_fd);
	~User();
	ssize_t receive_data();
	ssize_t send_data();
	void queue_message(const Message &message);
	bool authenticate(const std::string &password);
	bool is_authenticated() const;
	bool has_nickname() const;
	bool has_username() const;
	void set_username(const std::string &user);
	bool register_user();
	bool is_registered() const;
	operator std::string() const;
	std::string get_nickmask() const;
	bool set_nickname(const std::string &nick);
	std::string const get_address();
	int get_fd() const;
	bool empty_outgoing_buffer() const;
	void clear_outgoing_buffer();
	std::string get_modestring();
};
