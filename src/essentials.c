#include "essentials.h"

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"

int exec(string* cmd) {
	printf("[1;3;30m");
	vec_size_t i = 0;
	string*	   command = vector_create();
	for (; i < vector_size(cmd); i++) {
		printf("%s ", cmd[i]);
		string str = string_create(cmd[i]);
		vector_add(&command, str);
	}
	printf("[0m\n");
	vector_add(&command, NULL);

	int	  status;
	pid_t pid;
	if ((pid = fork()) == 0) {
		execvp(command[0], command);
		message(command[0], stderr, MESSAGE_ERROR);
		_exit(127);
	} else waitpid(pid, &status, 0);

	return status;
}
void message(const char* message, FILE* file, const char* code) {
	char* tmp = string_create("[1;");
	string_add(&tmp, code);
	string_add(&tmp, "m[FPACM]:[0m ");
	string_add(&tmp, message);
	fprintf(file, "%s", tmp);
	string_free(tmp);
}
char* getFileContents(const char* path) {
	string fileContents = string_create("");
	char   tmp;
	FILE*  file = fopen(path, "r");
	if (file == NULL) return fileContents;
	while ((tmp = fgetc(file)) != EOF) string_add_char(&fileContents, tmp);
	fclose(file);
	return fileContents;
}
