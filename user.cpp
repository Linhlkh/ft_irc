#include <sstream>
#include <cstring>
#include <cerrno>
#include <sys/epoll.h>
#include <arpa/inet.h>
#include "ircserv.hpp"
#include "user.hpp"
#include "command.hpp"
#include "numeric.hpp"
#include "utils.hpp"

User::User(Server &s, int fd, struct sockaddr_in user_address, int main_epoll_fd)
	: server(s), user_fd(fd), address(user_address), epoll_fd(main_epoll_fd),
	  authenticated(false), registered(false), nickname("*"), username("")
{
	struct epoll_event event = {.events = EPOLLIN | EPOLLOUT, .data = {.fd = user_fd}};
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) == -1)
		throw std::runtime_error("Could not add user socket to epoll: " + std::string(strerror(errno)));
}

User::~User()
{
}

std::string User::get_nickmask() const
{
	std::stringstream ss;
	ss << inet_ntoa(address.sin_addr);
	return nickname + "!" + username + "@" + ss.str();
}

ssize_t User::receive_data()
{
	std::string data(MAX_MESSAGE_SIZE, 0);
	ssize_t bytes_read;
	if ((bytes_read = recv(user_fd, &data[0], data.size(), MSG_DONTWAIT)) == -1)
		throw std::runtime_error("Could not read from user socket: " + std::string(strerror(errno)));
	else if (bytes_read == 0)
		return 0;
	data.resize((unsigned long)bytes_read);
	incoming_buffer += data;

	size_t eol_pos;
	while ((eol_pos = incoming_buffer.find(EOL)) != std::string::npos)
	{
		std::string message = incoming_buffer.substr(0, eol_pos);

		if (!message.empty())
		{
			if (message.size() > MAX_MESSAGE_SIZE - EOL_LEN)
				message.resize(MAX_MESSAGE_SIZE - EOL_LEN);

			if (eol_pos != 0)
			{
				incoming_messages.push(message);
				log(user_fd, message, true);
			}
		}
		incoming_buffer = incoming_buffer.substr(eol_pos + EOL_LEN);
	}
	if (incoming_buffer.size() >= MAX_MESSAGE_SIZE)
	{
		incoming_buffer.clear();
		queue_message(Numeric("417", *this, "Message is too long"));
	}
	while (!incoming_messages.empty())
	{
		Command command(incoming_messages.front());
		incoming_messages.pop();
		try
		{
			command.execute(server, *this);
		}
		catch (Message &e)
		{
			queue_message(e);
		}
	}
	return bytes_read;
}

ssize_t User::send_data()
{
	if (outgoing_buffer.empty())
	{
		struct epoll_event event = {.events = EPOLLIN, .data = {.fd = user_fd}};
		if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, user_fd, &event) == -1)
			throw std::runtime_error("Could not modify user socket events: " + std::string(strerror(errno)));
		return -1;
	}
	ssize_t bytes_sent;
	if ((bytes_sent = send(user_fd, outgoing_buffer.c_str(), outgoing_buffer.size(), MSG_DONTWAIT)) == -1)
		throw std::runtime_error("Could not write to user socket: " + std::string(strerror(errno)));
	else
		outgoing_buffer.erase(0, (unsigned long)bytes_sent);
	return bytes_sent;
}

void User::queue_message(const Message &message)
{
	outgoing_buffer += std::string(message) + EOL;
	log(user_fd, std::string(message));

	struct epoll_event current_event = {.events = EPOLLIN | EPOLLOUT, .data = {.fd = user_fd}};
	if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, current_event.data.fd, &current_event) == -1)
		throw std::runtime_error("Could not modify user socket events: " + std::string(strerror(errno)));
}

bool User::authenticate(const std::string &password)
{
	if (authenticated)
		throw Numeric("462", *this, "You are already authenticated");

	if (server.verify_password(password))
		return authenticated = true;

	return false;
}

bool User::is_authenticated() const
{
	return authenticated;
}

User::operator std::string() const
{
	return nickname;
}

bool User::has_nickname() const
{
	return nickname != "*";
}

void User::set_username(const std::string &user)
{
	username = user;
}

bool User::has_username() const
{
	return !username.empty();
}

bool User::register_user()
{
	if (registered)
		return false;
	return registered = true;
}

bool User::is_registered() const
{
	return registered;
}

bool User::set_nickname(const std::string &nick)
{
	if (server.nick_exists(nick))
		return false;
	nickname = nick;
	return true;
}

int User::get_fd() const
{
	return user_fd;
}

bool User::empty_outgoing_buffer() const
{
	return outgoing_buffer.empty();
}

void User::clear_outgoing_buffer()
{
	outgoing_buffer.clear();
}

std::string User::get_modestring()
{
	return "+";
}
