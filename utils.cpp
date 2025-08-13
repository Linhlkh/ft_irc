#include <sstream>
#include "utils.hpp"

void log(int fd, const std::string &msg, bool in)
{
	std::cerr << fd;
	if (in)
		std::cerr << " >> ";
	else
		std::cerr << " << ";
	std::cerr << msg << std::endl;
}

std::vector<std::string> split(const std::string &str, char delim)
{
	std::vector<std::string> tokens;
	std::string token;
	std::istringstream s(str);
	while (std::getline(s, token, delim))
	{
		tokens.push_back(token);
	}
	return tokens;
}

std::string lowercase(const std::string &str)
{
	std::string lower = str;
	for (std::string::iterator it = lower.begin(); it != lower.end(); ++it)
		*it = (char)tolower(*it);
	return lower;
}
