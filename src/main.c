#include "scoper/fileregistry.h"
#include "printer.h"
#include "parser/symbolconstantexpression.h"
#include "unicode.h"
#include "malloc.h"
#include "fs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <linux/limits.h>
#include <unistd.h>
#include <sys/socket.h>

void pipe_fd(
	FILE * src_fd,
	int dst_fd);
void pipe_file(
	char const * src,
	int pipe)
{
	FILE * f = fopen(src, "r");
	if(!f)
	{
		perror("fopen");
		puts(src);
		puts("\n");
		exit(1);
	}

	pipe_fd(f, pipe);
}

void pipe_fd(
	FILE * f,
	int pipe)
{
	static char buf[1024 * 64];
	while(!feof(f))
	{
		size_t size = fread(buf, 1, sizeof(buf), f);
		if(!size)
		{
			perror("fread");
			exit(1);
		}

		char const * p = buf;
		while(size)
		{
			size_t sent = write(pipe, p, size);
			if(0 == sent)
			{
				perror("send");
				exit(1);
			}
			p += sent;
			size -= sent;
		}
	}
}

void read_into_pipe_and_close(FILE* fd, char ** contents, size_t * size, int pipe)
{
	fclose(fd);
	char const * p = *contents;
	while(*size)
	{
		size_t sent = write(pipe, p, *size);
		if(0 == sent)
		{
			perror("send");
			exit(1);
		}
		p += sent;
		*size -= sent;
	}
	free(*contents);
}

int main(
	int argc,
	char ** argv)
{
	if(argc == 1
	|| (argc == 2 && !strcmp(argv[1], "--help")))
	{
		fprintf(argc == 2 ? stdout : stderr,
			"usage:\n"
			"\t%s f1 f2 ... fN\n"
			"\t\tcompiles f1...fN into executable 'a.out'.\n"
			"\t%s --lib f1 f2 ... fN\n"
			"\t\tcompiles f1...fN into library 'a.out'.\n"
			"\t%s --test f1 f2 ... fN\n"
			"\t\tcompiles tests in f1...fN into executable 'a.out'.\n"
			"\t%s --testrun f1 f2 ... fN\n"
			"\t\tcompiles and runs tests in f1...fN.\n"
			"\t%s --help\n"
				"\t\tprints this message.\n"
			"\t%s --license\n"
				"\t\tprints the license information.\n"
			"\t%s --find path\n"
				"\t\tresolves the requested include path.\n",
			argv[0],
			argv[0],
			argv[0],
			argv[0],
			argv[0],
			argv[0],
			argv[0]);

		return argc == 2;
	}
	if(argc == 2 && !strcmp(argv[1], "--license"))
	{
		puts(
			"github.com/RmbRT-lang/rmbrtbc - RmbRT language compiler (C bootstrap ver.)\n"
			"Copyright (C) 2020 Steffen \"RmbRT\" Rattay <steffen@sm2.network>\n"
			"\n"
			"This program is free software: you can redistribute it and/or modify\n"
			"it under the terms of the GNU Affero General Public License as published by\n"
			"the Free Software Foundation, either version 3 of the License, or\n"
			"(at your option) any later version.\n"
			"\n"
			"\nThis program is distributed in the hope that it will be useful,\n"
			"\nbut WITHOUT ANY WARRANTY; without even the implied warranty of\n"
			"\nMERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n"
			"\nGNU Affero General Public License for more details.\n"
			"\n"
			"\nYou should have received a copy of the GNU Affero General Public License\n"
			"along with this program.  If not, see <https://www.gnu.org/licenses/>.");
		return 0;
	}
	if(argc >= 2 && !strcmp(argv[1], "--find"))
	{
		if(argc != 3)
		{
			fprintf(stderr, "usage: %s --find path\n", argv[0]);
			return 1;
		}

		struct RlcScopedFileRegistry r;
		rlc_scoped_file_registry_create(&r);
		char const * path = rlc_scoped_file_registry_resolve_global(
			&r,
			argv[2],
			strlen(argv[2]));
		if(!path)
		{
			fputs("error: could not resolve file.\n", stderr);
			return 1;
		}
		printf("%s\n", path);
		rlc_free((void**)&path);
		rlc_scoped_file_registry_destroy(&r);
		return 0;
	}

	int lib = !strcmp(argv[1], "--lib");
	int tempExe = !strcmp(argv[1], "--testrun") || !strcmp(argv[1], "--run");
	int run = tempExe;
	int isTest = !strcmp(argv[1], "--testrun") || !strcmp(argv[1], "--test");
	int anyArg = lib | tempExe | isTest;

	struct RlcScopedFileRegistry scoped_registry;
	rlc_scoped_file_registry_create(&scoped_registry);


	char * symbolConstantsBuf;
	size_t symbolConstantsLen;
	char * typesBuf, * typesImplBuf;
	size_t typesLen, typesImplLen;
	char * funcsBuf, * funcsImplBuf;
	size_t funcsLen, funcsImplLen;
	char * varsBuf, * varsImplBuf;
	size_t varsLen, varsImplLen;

	struct RlcPrinter printer = {
		0,
		isTest,
		open_memstream(&symbolConstantsBuf, &symbolConstantsLen),
		open_memstream(&typesBuf, &typesLen),
		open_memstream(&varsBuf, &varsLen),
		open_memstream(&funcsBuf, &funcsLen),
		open_memstream(&typesImplBuf, &typesImplLen),
		open_memstream(&varsImplBuf, &varsImplLen),
		open_memstream(&funcsImplBuf, &funcsImplLen),
		NULL, NULL,
		NULL, NULL
	};

	int status = 1;
	for(int i = 1 + anyArg; i < argc; i++)
	{
		char const * abs = to_absolute_path(argv[i]);
		struct RlcScopedFile * file;
		if((file = rlc_scoped_file_registry_get(
			&scoped_registry,
			abs)))
		{
			fprintf(
				stdout, "parsed %s\n",
				argv[i]);
			rlc_scoped_file_print(file, &scoped_registry, &printer);
		} else
		{
			fprintf(
				stderr, "%s not found\n",
				argv[i]);
			status = 0;
		}

		++printer.fCompilationUnit;
	}

	rlc_parsed_symbol_constant_print(printer.fSymbolConstants);
	rlc_parsed_symbol_constant_free();

	printf("Parsed %zu files, %zu lines, %zu bytes\n",
		scoped_registry.fFileCount,
		scoped_registry.fLineCount,
		scoped_registry.fBytes);

	rlc_scoped_file_registry_destroy(&scoped_registry);

	int pipefd;
	static char pipename[] = "/tmp/.rlc_pipe_XXXXXX.cpp\0";
	if(-1 == (pipefd = mkstemps(pipename, 4)))
	{
		perror("mkstemps");
		return 1;
	}
	FILE * pipef = fdopen(pipefd, "a");

	char out_file[PATH_MAX];
	char *rlc_actual;
	ssize_t rlc_which_len;
	if((rlc_which_len = readlink("/proc/self/exe", out_file, sizeof(out_file))) == -1)
	{
		perror("readlink");
		return 1;
	}
	out_file[rlc_which_len] = '\0';
	if(!(rlc_actual = realpath(out_file, NULL)))
	{
		perror("realpath");
		return 1;
	}

	snprintf(out_file, sizeof(out_file), "%.*s/out/helper.cpp", parent_dir(rlc_actual), rlc_actual);
	//if(!RLC_NORENAME)
	//	fprintf(pipef, "\n#line 0 \"%s\"\n", out_file);
	//fflush(pipef);
	//pipe_file(out_file, pipefd);
	fprintf(pipef, "#include \"%s\"\n\n", out_file);
	fflush(pipef);
	read_into_pipe_and_close(printer.fSymbolConstants, &symbolConstantsBuf, &symbolConstantsLen, pipefd);
	read_into_pipe_and_close(printer.fTypes, &typesBuf, &typesLen, pipefd);
	read_into_pipe_and_close(printer.fTypesImpl, &typesImplBuf, &typesImplLen, pipefd);
	read_into_pipe_and_close(printer.fFuncs, &funcsBuf, &funcsLen, pipefd);
	read_into_pipe_and_close(printer.fVars, &varsBuf, &varsLen, pipefd);
	read_into_pipe_and_close(printer.fVarsImpl, &varsImplBuf, &varsImplLen, pipefd);
	read_into_pipe_and_close(printer.fFuncsImpl, &funcsImplBuf, &funcsImplLen, pipefd);
	snprintf(out_file, sizeof(out_file), "%.*s/out/%s", parent_dir(rlc_actual), rlc_actual, isTest ? "testmain.cpp" : "exemain.cpp");
	if(!RLC_NORENAME)
		fprintf(pipef, "\n#line 0 \"%s\"\n", out_file);
	fflush(pipef);
	if(!lib) // libraries do not have a main & testmain / etc. so far.
		pipe_file(out_file, pipefd);

	{ // RL_INCLUDE_CPP_FILES list of files: paste directly into codegen.
		char * import_c = getenv("RL_INCLUDE_CPP_FILES");
		if(!import_c) import_c = &(char){0};


		char const * cpp_file = strtok(import_c, " \n");
		while(cpp_file)
		{
			printf("- RL_INCLUDE_CPP_FILES: %s\n", cpp_file);

			FILE * f = fopen(cpp_file, "r");
			if(!f)
			{
				fprintf(stderr,
					"Failed to open C++ file %s (via RL_INCLUDE_CPP_FILES)\n",
					cpp_file);
				return 1;
			}

			static char const p1[] = "\n#line 0 \"";
			static char const p2[] = "\"\n";
			write(pipefd, p1, sizeof(p1)-1);
			write(pipefd, cpp_file, strlen(cpp_file));
			write(pipefd, p2, sizeof(p2)-1);
			pipe_fd(f, pipefd);

			cpp_file = strtok(NULL, " \n");
		}
	}
	// free(rlc_actual); // GCC 13.2.0 bug
	shutdown(pipefd, SHUT_WR);

	fflush(stdout);

	char exeName[32];
	snprintf(exeName, sizeof(exeName),
		tempExe ? "/tmp/.rlc_%p.exe" : "a.out",
		rlc_actual); // only used as nondeterministic address
	char command[PATH_MAX+1024];
	char const * libs = getenv("RL_LINK_LIBRARIES");
	if(!libs) libs = "";
	unsigned libs_len = strlen(libs);
	char * libs_sanitised = malloc(libs_len+1);
	for(unsigned i = 0; i <= libs_len; i++)
		libs_sanitised[i] = (libs[i] == '\n') ? ' ' : libs[i];
	snprintf(command, sizeof(command), "c++ %s -std=c++23 -pthread "
	"-Wfatal-errors"
	" -Wno-inaccessible-base -Wswitch -Werror -march=native -mtune=native -ftemplate-backtrace-limit=0 "
		" -fdiagnostics-column-unit=byte "
		" -x c++ %s -x none %s -o %s %s"
		" -Wno-attributes"
		//" -Wno-pragma-pack -Wno-return-type-c-linkage -Wno-parentheses-equality"
		,
		lib ? "-c" : "",
		pipename, libs_sanitised, exeName,
		// NEVER do -O1 or further: breaks the code because of UB (unions).
		tempExe ? "-O2" : isTest ? "-fearly-inlining -finline-functions -rdynamic -g" : "-O2 -fearly-inlining -finline-functions -rdynamic -g" //, parent_dir(rlc_actual), rlc_actual
		);
	free(rlc_actual); // GCC 13.2.0 bug
	//puts(command);
	if((status = !system(command)))
		puts("compiled!");
	close(pipefd);

	free(libs_sanitised);

	size_t allocs;
	if((allocs = rlc_allocations()))
	{
		fprintf(stderr, "Warning: leaked allocations: %zu.\n", allocs);
	}

	fflush(stdout);
	fflush(stderr);

	if(run)
	{
		if(!system(exeName)) status = 1;
	}
	if(tempExe)
	{
		snprintf(command, sizeof(command), "rm %s", exeName);
		system(command);
	}
	snprintf(command, sizeof(command), "rm %s", pipename);
	if(status && !RLC_NORENAME)
		system(command);

	return status ? 0 : 1;
}
