#include "essentials.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"

#define READ_END 0
#define WRITE_END 1

cmd exec(string* command) {
	printf("[1;3;30m");
	vec_size_t i = 0;
	string*	   command2 = vector_create();
	for (; i < vector_size(command); i++) {
		printf("%s ", command[i]);
		string str = string_create(command[i]);
		vector_add(&command2, str);
	}
	vector_add(&command2, NULL);
	printf("[0m\n");

	int	  status;
	pid_t pid;

	char output[256] = "";

	int fd[2];
	pipe(fd);

	if ((pid = fork()) == 0) {
		close(fd[READ_END]);
		dup2(fd[WRITE_END], fileno(stdout));
		close(fd[WRITE_END]);
		execvp(command2[0], command2);
		message(command2[0], stderr, MESSAGE_ERROR);
		_exit(127);
	} else {
		close(fd[WRITE_END]);
		read(fd[READ_END], output, sizeof(output));
		waitpid(pid, &status, 0);
		close(fd[READ_END]);
	}

	return (cmd){._return = status, ._stdout = output};
}

int nopipeexec(string* command) {
	printf("[1;3;30m");
	vec_size_t i = 0;
	string*	   command2 = vector_create();
	for (; i < vector_size(command); i++) {
		printf("%s ", command[i]);
		string str = string_create(command[i]);
		vector_add(&command2, str);
	}
	vector_add(&command2, NULL);
	printf("[0m\n");

	int	  status;
	pid_t pid;

	if ((pid = fork()) == 0) {
		execvp(command2[0], command2);
		message(command2[0], stderr, MESSAGE_ERROR);
		_exit(127);
	} else waitpid(pid, &status, 0);

	return status;
}

void  message(const char* message, FILE* file, const char* code) { fprintf(file, "[1;%sm[FPACM]:[0m %s", code, message); }
char* getFileContents(const char* path) {
	string fileContents = string_create("");
	char   tmp;
	FILE*  file = fopen(path, "r");
	if (file == NULL) return fileContents;
	while ((tmp = fgetc(file)) != EOF) string_add_char(&fileContents, tmp);
	fclose(file);
	return fileContents;
}
char* getGitHead() {
	char tmp;

	FILE*  cmdIsgit = popen("git rev-parse --is-inside-work-tree", "r");
	string isgit = string_create("");
	while ((tmp = fgetc(cmdIsgit)) != EOF) string_add_char(&isgit, tmp);
	pclose(cmdIsgit);
	if (strcmp(isgit, "true\n") != 0) {
		message("Not in a git repository, initialize one to use fpacm\n", stderr, MESSAGE_ERROR);
		exit(1);
	}
	string_free(isgit);

	FILE*  cmdToplevel = popen("git rev-parse --show-toplevel", "r");
	string head = string_create("");
	while ((tmp = fgetc(cmdToplevel)) != EOF) string_add_char(&head, tmp);
	pclose(cmdToplevel);
	string_remove(head, string_size(head), 1);
	return head;
}
