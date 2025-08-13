#include <cstring>
#include <sys/epoll.h>
#include <stdexcept>
#include <iostream>
#include <cerrno>
#include "target.hpp"
#include "server.hpp"
#include "ircserv.hpp"
#include "command.hpp"
#include "unistd.h"

Server::Server(unsigned short p, const std::string &pass, volatile sig_atomic_t &sigstatus)
	: port(p), password(pass), signal(sigstatus)
{
	if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
		throw std::runtime_error("Could not create socket: " + std::string(strerror(errno)));

	int enable = 1;
	this->address = (struct sockaddr_in){AF_INET, htons(port), {INADDR_ANY}, {}};

	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) == -1 ||
		bind(server_fd, (struct sockaddr *)&this->address, sizeof(this->address)) == -1 ||
		listen(server_fd, CONNECTION_QUEUE_SIZE) == -1)
	{
		close(server_fd);
		throw std::runtime_error("Cannot start: " + std::string(strerror(errno)));
	}
}

Server::~Server()
{
	close(this->server_fd);
}

void Server::run()
{
	int epoll_fd;
	if ((epoll_fd = epoll_create(1)) == -1)
		throw std::runtime_error("Could not create epoll instance: " + std::string(strerror(errno)));

	struct epoll_event server_event = {.events = EPOLLIN, .data = {.fd = server_fd}};
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &server_event) == -1)
		throw std::runtime_error("Could not add server socket to epoll: " + std::string(strerror(errno)));

	struct epoll_event stdin_event = {.events = EPOLLIN, .data = {.fd = STDIN_FILENO}};
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, STDIN_FILENO, &stdin_event) == -1)
		throw std::runtime_error("Could not add stdin to epoll: " + std::string(strerror(errno)));

	std::vector<struct epoll_event> events(2);

	while (!signal)
	{
		int event_count = epoll_wait(epoll_fd, &events.front(), (int)events.size(), -1);

		if (event_count <= 0)
			continue;

		for (int i = 0; i < event_count && !signal; ++i)
		{
			struct epoll_event event = events[(unsigned long)i];

			if (event.data.fd == server_fd)
			{
				struct sockaddr_in user_address;
				socklen_t user_address_len = sizeof(user_address);
				int user_fd;
				if ((user_fd = accept(server_fd, (struct sockaddr *)&user_address, &user_address_len)) == -1)
				{
					std::cerr << "Could not accept incoming connection: " << strerror(errno) << std::endl;
				}
				else
				{
					fd_user.insert(std::make_pair(user_fd, User(*this, user_fd, user_address, epoll_fd)));
					events.resize(events.size() + 1);
				}
			}

			else if (fd_user.find(event.data.fd) != fd_user.end())
			{
				try
				{
					User *user = &fd_user.at(event.data.fd);

					if (event.events & (EPOLLERR | EPOLLHUP))
						throw user;
					if (event.events & EPOLLOUT && user->send_data() == 0)
					{
						if (dead_users.find(user) == dead_users.end())
							user->clear_outgoing_buffer();
						throw user;
					}
					if (event.events & EPOLLIN && user->receive_data() == 0)
						throw user;
				}
				catch (User *dead_user)
				{
					dead_users.insert(dead_user);
					break;
				}
			}
		}

		for (std::set<User *>::iterator it = dead_users.begin(); it != dead_users.end();)
		{
			if ((*it)->empty_outgoing_buffer())
			{
				remove_user(*it);
				events.resize(events.size() - 1);
				dead_users.erase(*it);
				it = dead_users.begin();
			}
			else
				++it;
		}
	}

	for (std::map<int, User>::iterator it = fd_user.begin(); it != fd_user.end(); ++it)
		close(it->first);
	fd_user.clear();

	close(epoll_fd);
}

void Server::remove_user(User *user)
{
	close(user->get_fd());
	dead_users.erase(user);
	operators.erase(user);
	for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end(); ++it)
		it->second.remove_user(user);
	fd_user.erase(user->get_fd());
}

void Server::remove_all_users()
{
	for (std::map<int, User>::iterator it = fd_user.begin(); it != fd_user.end(); ++it)
		close(it->first);
	fd_user.clear();
}

bool Server::verify_password(const std::string &pass) const
{
	return pass == password;
}

bool Server::nick_exists(const std::string &nick)
{
	for (std::map<int, User>::const_iterator it = fd_user.begin(); it != fd_user.end(); ++it)
		if (nick == std::string(it->second))
			return true;
	return false;
}

User *Server::get_user(std::string nick)
{
	for (std::map<int, User>::iterator it = fd_user.begin(); it != fd_user.end(); ++it)
		if (std::string(it->second) == nick)
			return &it->second;
	return NULL;
}

Channel *Server::get_channel(const std::string &n)
{
	for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end(); ++it)
	{
		Target t(it->first);
		Target j(n);
		if (t.lowercase() == j.lowercase())
			return &it->second;
	}
	return NULL;
}

void Server::welcome_user(User &user)
{
	std::vector<std::string> temp_args;
	if (!user.register_user())
		throw Numeric("462", user, "You are already registered");
	user.queue_message(Numeric("001", user, "Welcome to the 42 IRC Network " + std::string(user)));
	user.queue_message(Numeric("002", user, "Your host is running version 0.0.1"));
	user.queue_message(Numeric("003", user, "This server was created today"));
	user.queue_message(Numeric("004", user, "ft_irc 0.0.1 o ti lko"));
	user.queue_message(Numeric("005", user, "PREFIX=(o)@ TARGMAX=JOIN:1 CHANTYPES=# NICKLEN=9 CASEMAPPING=ascii TOPICLEN=80 MAXTARGETS=1", "are supported by this server"));
}

Channel *Server::create_channel(const std::string &n)
{
	if (channels.find(n) != channels.end())
		return NULL;
	channels.insert(std::make_pair(n, Channel(n)));
	return &channels.at(n);
}

std::vector<Channel *> Server::get_channels(User *user)
{
	std::vector<Channel *> user_channels;
	for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end(); ++it)
		if (it->second.get_users().find(user) != it->second.get_users().end())
			user_channels.push_back(&it->second);
	return user_channels;
}
