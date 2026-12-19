#include <stdbool.h>
#include <stdio.h>

#define MESSAGE_ERROR "91"
#define MESSAGE_INFO "32"

typedef struct cmd {
	int	  _return;
	char* _stdout;
} cmd;

void	   create_directory(const char* path);
void	   remove_directory(const char* path);
int		   substringinstring(const char* string, const char* substring);
int		   exists(const char* path);
void	   message(const char* message, FILE* file, const char* code);
char*	   getFileContents(const char* path);
struct cmd exec(char** cmd);
int		   nopipeexec(char** cmd);
char*	   getGitHead();
