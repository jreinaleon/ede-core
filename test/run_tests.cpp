#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <limits.h>
#include "UnitTest.h"

/* los tests abren ficheros de datos con ruta relativa: se ejecutan siempre desde el directorio del ejecutable */
static void chdir_to_executable(const char* argv0) {
	char path[PATH_MAX];
	ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);

	if(n > 0) {
		path[n] = '\0';
	} else if(argv0 && strlen(argv0) < sizeof(path)) {
		strcpy(path, argv0);
	} else {
		return;
	}

	char* slash = strrchr(path, '/');
	if(!slash)
		return;

	*slash = '\0';
	if(chdir(slash == path ? "/" : path) != 0)
		perror("run_tests: chdir");
}


int main(int argc, char** argv) {
	chdir_to_executable(argv[0]);

	bool verbose = true;

	if(argv[1] && strcmp(argv[1], "--silent") == 0)
		verbose = false;

	return UnitTestSuite::global().run(verbose);
}
