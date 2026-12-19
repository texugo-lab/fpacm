#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"
#include "essentials.h"
#include "init.h"
#include "lua.h"

int run(int argc, char** argv) {
	string head = getGitHead();

	string fpacmHead = string_create(head);
	string fpacmPacks = string_create(head);
	string fpacmRepos = string_create(head);
	string fpacmInits = string_create(head);

	string_add(&fpacmHead, "/.fpacm");
	string_add(&fpacmPacks, "/.fpacm/packs");
	string_add(&fpacmRepos, "/.fpacm/repos");
	string_add(&fpacmInits, "/.fpacm/inits");

	if (!exists(fpacmHead)) create_directory(fpacmHead);
	if (!exists(fpacmPacks)) create_directory(fpacmPacks);
	if (!exists(fpacmRepos)) create_directory(fpacmRepos);
	if (!exists(fpacmInits)) create_directory(fpacmInits);

	string gitignoreLocation = string_create(head);
	string_add(&gitignoreLocation, "/.gitignore");
	string gitignoreFileContents = getFileContents(gitignoreLocation);

	if (!substringinstring(gitignoreFileContents, ".fpacm\n")) {
		FILE* gitignore = fopen(gitignoreLocation, "w");
		fprintf(gitignore, "# ADDED BY FPACM DO NOT REMOVE\n.fpacm\n.fpacm/packs/*\n.fpacm/repos/*\n# YOU CAN START EDITING FROM HERE\n\n%s", gitignoreFileContents);
		fclose(gitignore);
	}

	string_free(gitignoreFileContents);
	string_free(gitignoreLocation);

	bool build = false;
	bool execute = false;

	bool register_ = false;
	bool remove = false;

	string branch = "main";
	string url;

	for (int i = 0; i < argc; i++) {
		if (strcmp(argv[i], "add!") == 0 || strcmp(argv[i], "-a") == 0 || strcmp(argv[i], "--add") == 0) {
			register_ = true;
			if (i + 1 < argc) url = argv[++i];
			else {
				message("Could not register repository\n", stderr, MESSAGE_ERROR);
				exit(1);
			}
		} else if (strcmp(argv[i], "rm!") == 0 || strcmp(argv[i], "-r") == 0 || strcmp(argv[i], "--remove") == 0) {
			remove = true;
			if (i + 1 < argc) url = argv[++i];
			else {
				message("Could not remove repository\n", stderr, MESSAGE_ERROR);
				exit(1);
			}
		} else if (strcmp(argv[i], "branch!") == 0 || strcmp(argv[i], "-B") == 0 || strcmp(argv[i], "--branch") == 0) {
			if (i + 1 < argc) branch = argv[++i];
			else {
				message("Could not set branch\n", stderr, MESSAGE_ERROR);
				exit(1);
			}
		} else if (strcmp(argv[i], "init!") == 0 || strcmp(argv[i], "-I") == 0 || strcmp(argv[i], "--init") == 0) initializerepos();
		else if (strcmp(argv[i], "build!") == 0 || strcmp(argv[i], "-b") == 0 || strcmp(argv[i], "--build") == 0) build = true;
		else if (strcmp(argv[i], "run!") == 0 || strcmp(argv[i], "-x") == 0 || strcmp(argv[i], "--run") == 0) execute = true;
		else if (strcmp(argv[i], "reset!") == 0 || strcmp(argv[i], "-R") == 0 || strcmp(argv[i], "--reset") == 0) {
			string* execArgs = vector_create();
			vector_add4(&execArgs, "git", "rm", "-rf", fpacmHead);
			exec(execArgs);
			vector_free(execArgs);

			create_directory(fpacmHead);
			create_directory(fpacmPacks);
			create_directory(fpacmRepos);
		} else if (strcmp(argv[i], "uninit!") == 0 || strcmp(argv[i], "-u") == 0 || strcmp(argv[i], "--uninit") == 0) {
			remove_directory(fpacmRepos);
			remove_directory(fpacmInits);
			create_directory(fpacmRepos);
			create_directory(fpacmInits);
		}

		else {
			string tmp = string_create("Argument not found: '[1;" MESSAGE_ERROR "m");
			string_add(&tmp, argv[i]);
			string_add(&tmp, "[0m'\n");
			message(tmp, stderr, MESSAGE_ERROR);
			string_free(fpacmHead);
			string_free(fpacmPacks);
			string_free(fpacmRepos);
			string_free(head);
			string_free(tmp);
			return 1;
		}
	}

	if (register_) registerrepo(url, branch);
	if (remove) removerepo(url, branch);

	if (build || execute) {
		string* args = parseLua();
		vector_insert(&args, 0, "fltcc");
		vector_add2(&args, "-l", "-q");
		nopipeexec(args);
		if (execute) {
			printf("\n");
			string output = "a.out";
			for (vec_size_t i = 0; i < vector_size(args); i++)
				if (strcmp(args[i], "-o") == 0) output = args[i + 1];
			message("Executing '[0;32m", stdout, MESSAGE_INFO);
			printf("%s[0m'\n\n", output);

			string* execArgs = vector_create();
			char	out[strlen(output) + 3];
			snprintf(out, sizeof(out), "./%s", output);
			vector_add(&execArgs, out);
			cmd	 command = exec(execArgs);
			bool newline = false;
			for (size_t i = 0; i < 255; i++) {
				if (command._stdout[i] == '\0') break;
				if (command._stdout[i + 1] == '\0') newline = (command._stdout[i] == '\n');
			}
			printf("%s%s", command._stdout, (newline) ? "" : "[1;7m%[0m\n");
			int status = command._return;
			vector_free(execArgs);
			printf("\n");
			message("Exited with code [1;", stdout, MESSAGE_INFO);
			printf("%sm%d[0m\n", (WEXITSTATUS(status) == 0) ? MESSAGE_INFO : MESSAGE_ERROR, WEXITSTATUS(status));
		}
		vector_free(args);
	}

	string_free(head);
	string_free(fpacmHead);
	string_free(fpacmPacks);
	string_free(fpacmRepos);
	return 0;
}

int main(int argc, char** argv) {
	string* args = vector_create();

	for (int i = 1; i < argc; i++) {
		string str = string_create(argv[i]);
		vector_add(&args, str);
	}

	int exit = run(vector_size(args), args);

	for (vec_size_t i = 0; i < vector_size(args); i++) {
		string_free(args[i]);
	}
	vector_free(args);

	return exit;
}
