#include <edelib/Sipc.h>
#include <edelib/Listener.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include "UnitTest.h"

EDELIB_NS_USE

static void collect_cb(const char* msg, void* data) {
	std::vector<std::string>* got = (std::vector<std::string>*)data;
	got->push_back(msg);
}

static void pump(int rounds) {
	for(int i = 0; i < rounds; i++)
		listener_wait(0.05);
}

UT_FUNC(SipcTest, "Test Sipc server and client")
{
	char prefix[64];
	snprintf(prefix, sizeof(prefix), "edelib-sipc-test-%d", (int)getpid());

	std::vector<std::string> got;
	std::string sock_path;

	{
		SipcServer server;
		UT_VERIFY( server.request_name(prefix) == true );
		server.callback(collect_cb, &got);

		/* a second server with the same name must fail and must not remove the socket */
		{
			SipcServer other;
			UT_VERIFY( other.request_name(prefix) == false );
		}

		SipcClient client;
		UT_VERIFY( client.connect(prefix) == true );

		pump(3); /* accept */
		client.send("hello");
		pump(3);

		/* a message of the maximum length (1024 chars) must arrive whole and terminated */
		std::string longmsg(1024, 'x');
		client.send(longmsg.c_str());
		pump(5);

		UT_VERIFY( got.size() == 2 );
		if(got.size() == 2) {
			UT_VERIFY( got[0] == "hello" );
			UT_VERIFY( got[1] == longmsg );
		}

		/* the client goes away first; the server must drop the connection cleanly */
	}

	/* the server removed its socket file */
	struct stat st;
	sock_path = std::string("/tmp/.") + prefix + "." + (getenv("USER") ? getenv("USER") : "") + ".socket";
	if(getenv("USER"))
		UT_VERIFY( stat(sock_path.c_str(), &st) == -1 );

	SipcClient nobody;
	UT_VERIFY( nobody.connect(prefix) == false );
}
