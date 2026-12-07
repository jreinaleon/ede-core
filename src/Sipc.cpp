/*
 * $Id: Sipc.cpp 3191 2011-11-28 17:02:00Z karijes $
 *
 * A very simple IPC
 * Copyright (c) 2008 edelib authors
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <pwd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <edelib/Sipc.h>
#include <edelib/Listener.h>
#include <edelib/Debug.h>
#include <edelib/edelib-global.h>
#include <edelib/Debug.h>
#include <list>
#include <memory>
#include <string>

#ifndef UNIX_PATH_MAX
# define UNIX_PATH_MAX 108
#endif

/* max message length without ending '\n' */
#define MSG_LEN_MAX 1024

namespace edelib {

static void server_cb(int fd, void* data);

/* owns a socket descriptor; closes it on destruction */
struct SipcClientPrivate {
	int fd;

	SipcClientPrivate() : fd(-1) { }
	explicit SipcClientPrivate(int f) : fd(f) { }
	~SipcClientPrivate() {
		if(fd > -1)
			close(fd);
	}

	SipcClientPrivate(const SipcClientPrivate&) = delete;
	SipcClientPrivate& operator=(const SipcClientPrivate&) = delete;
};

typedef std::list<std::unique_ptr<SipcClientPrivate> > ConnectionList;
typedef ConnectionList::iterator ConnectionListIter;

struct SipcServerPrivate {
	int            fd;
	std::string    path;
	bool           bound;
	SipcCallback   cb;
	void          *arg;
	ConnectionList accepted_connections;

	SipcServerPrivate() : fd(-1), bound(false), cb(0), arg(0) { }
	~SipcServerPrivate();
};

SipcServerPrivate::~SipcServerPrivate() {
	/* stop listening; the descriptors are closed by the SipcClientPrivate destructors */
	ConnectionListIter it = accepted_connections.begin(), it_end = accepted_connections.end();
	for(; it != it_end; ++it)
		listener_remove_fd((*it)->fd);
	accepted_connections.clear();

	if(fd > -1) {
		listener_remove_fd(fd);
		close(fd);
	}

	/* remove the socket file only if this server created it */
	if(bound)
		unlink(path.c_str());
}

static const char* get_username(void) {
	const char* name = getenv("USER");
	if(!name) {
		struct passwd* pw = getpwuid(getuid());
		if(!pw)
			name = "__unknown__";
		else
			name = pw->pw_name;
	}
	return name;
}

static std::string make_socket_filename(const char* prefix) {
	char buf[UNIX_PATH_MAX];

	/* snprintf truncates, so the result always fits in sockaddr_un::sun_path */
	snprintf(buf, sizeof(buf), "/tmp/.%s.%s.socket", prefix, get_username());
	return buf;
}

static bool file_is_socket(const char* path) {
	struct stat s;

	if(stat(path, &s) == -1)
		return false;

	if(S_ISSOCK(s.st_mode))
		return true;

	return false;
}

static void fill_address(struct sockaddr_un& addr, const std::string& path) {
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
}

static void accept_new_connection(SipcServerPrivate* p) {
	int cfd = accept(p->fd, NULL, NULL);
	if(cfd == -1) {
		E_WARNING(E_STRLOC ": accept() failed: %s\n", strerror(errno));
		return;
	}

	p->accepted_connections.emplace_back(new SipcClientPrivate(cfd));

	/* listen accepted clients */
	listener_add_fd(cfd, server_cb, p);
}

static void server_cb(int fd, void* data) {
	SipcServerPrivate* priv = (SipcServerPrivate*)data;

	if(priv->fd == fd) {
		accept_new_connection(priv);
		return;
	}

	char c;
	int  nc, i = 0;
	/* one more byte for the terminating '\0' of a message of MSG_LEN_MAX chars */
	char buf[MSG_LEN_MAX + 1];
	memset(buf, 0, sizeof(buf));

	nc = ::read(fd, &c, 1);
	while(nc > 0 && c != '\n' && i < MSG_LEN_MAX) {
		buf[i] = c;
		i = i + nc;
		nc = ::read(fd, &c, 1);
	}

	if(nc <= 0) {
		ConnectionListIter it = priv->accepted_connections.begin();
		ConnectionListIter it_end = priv->accepted_connections.end();

		for(; it != it_end; ++it) {
			if((*it)->fd == fd) {
				listener_remove_fd(fd);
				/* the destructor closes the descriptor */
				priv->accepted_connections.erase(it);
				break;
			}
		}

		return;
	}

	buf[i] = '\0';

	if(priv->cb)
		priv->cb(buf, priv->arg);
}

SipcServer::SipcServer() { }

SipcServer::~SipcServer() { }

bool SipcServer::request_name(const char* prefix) {
	priv.reset();

	std::string sname = make_socket_filename(prefix);

	if(file_is_socket(sname.c_str()))
		return false;

	priv.reset(new SipcServerPrivate);
	priv->path = sname;

	struct sockaddr_un addr;
	fill_address(addr, priv->path);
	priv->fd = socket(PF_UNIX, SOCK_STREAM, 0);
	if(priv->fd == -1)
		return false;

	if(bind(priv->fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		close(priv->fd);
		priv->fd = -1;
		return false;
	}

	priv->bound = true;
	::listen(priv->fd, 5);

	listener_add_fd(priv->fd, server_cb, priv.get());
	return true;
}

void SipcServer::callback(SipcCallback cb, void* data) {
	E_RETURN_IF_FAIL(priv != NULL);

	priv->cb = cb;
	priv->arg = data;
}

SipcClient::SipcClient() { }

SipcClient::~SipcClient() { }

bool SipcClient::connect(const char* prefix) {
	priv.reset();

	std::string sname = make_socket_filename(prefix);

	// file must exists
	if(!file_is_socket(sname.c_str()))
		return false;

	priv.reset(new SipcClientPrivate);

	struct sockaddr_un addr;
	fill_address(addr, sname);
	priv->fd = socket(PF_UNIX, SOCK_STREAM, 0);
	if(priv->fd == -1)
		return false;

	if(::connect(priv->fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
		close(priv->fd);
		priv->fd = -1;
		return false;
	}

	return true;
}

/* write the whole block: retry if write() writes fewer bytes than requested or is interrupted */
static bool write_fully(int fd, const char* buf, size_t len) {
	while(len > 0) {
		ssize_t n = ::write(fd, buf, len);
		if(n < 0) {
			if(errno == EINTR)
				continue;
			return false;
		}
		buf += n;
		len -= n;
	}
	return true;
}

 void SipcClient::send(const char* msg) {
	E_RETURN_IF_FAIL(priv != NULL);
	E_RETURN_IF_FAIL(priv->fd != -1);

	int len = strlen(msg);
	if(len > MSG_LEN_MAX)
		len = MSG_LEN_MAX;

	if(write_fully(priv->fd, msg, len))
		write_fully(priv->fd, "\n", 1);
}

}
