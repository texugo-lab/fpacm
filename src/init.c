#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"
#include "../tomlc17/src/tomlc17.h"

void create_directory(const string path);
void remove_directory(const string path);
int	 exists(const string path);
void message(const string message, FILE* file, const string code) {
	string tmp = string_create("[1;");
	string_add(&tmp, code);
	string_add(&tmp, "m[FPACM][0m ");
	string_add(&tmp, message);
	fprintf(file, "%s", tmp);
	string_free(tmp);
};

int exec(const char* cmd) {
	printf("[1;3;30m%s[0m\n", cmd);
	return WEXITSTATUS(system(cmd));
}

string getreponame(const string repo) {
	string repoName = string_create(repo);
	int	   j = 0;
	for (int i = 0; i < strlen(repo); i++) {
		char c = repoName[i];
		j++;
		if (c == '/' && i != strlen(repo) - 1) j = 0;
	}
	string_remove(repoName, 0, strlen(repo) - j);
	return repoName;
}

#define vector(type) type*

void registerrepo(string repo) {
	string fpacmPackage = getreponame(repo);
	string_add(&fpacmPackage, ".toml");
	string_replace(&fpacmPackage, 0, 0, ".fpacm/packs/");

	if (exists(fpacmPackage)) {
		toml_result_t result = toml_parse_file_ex(fpacmPackage);
		if (!result.ok) {
			fprintf(stderr, "Something went wrong with the package '%s'\n", fpacmPackage);
			string_free(fpacmPackage);
			toml_free(result);
			exit(1);
		}
		toml_datum_t tomlRepoName = toml_seek(result.toptab, "metadata.repo");

		if (tomlRepoName.type != TOML_STRING) {
			fprintf(stderr, "You tinkered with the toml files didn't ya!\n");
			string_free(fpacmPackage);
			toml_free(result);
			exit(1);
		}
		if (strcmp(tomlRepoName.u.str.ptr, repo) == 0) {
			printf("The repository already exists in the codebase\n");
			string_free(fpacmPackage);
			toml_free(result);
			exit(0);
		}

		toml_datum_t tomlRepoName2 = toml_seek(result.toptab, "metadata.repo2");

		if (tomlRepoName2.type == TOML_UNKNOWN) {
			string fileContents = string_create("");
			char   tmp;
			FILE*  tomlread = fopen(fpacmPackage, "r");
			while ((tmp = fgetc(tomlread)) != EOF) {
				string_add_char(&fileContents, tmp);
			}
			fclose(tomlread);

			message("Registered repository\n", stdout, "32");

			FILE* toml = fopen(fpacmPackage, "w");
			fprintf(toml, "%s\nrepo2 = \"%s\"", fileContents, repo);
			fclose(toml);

			string_free(fileContents);
			string_free(fpacmPackage);
			toml_free(result);
			exit(0);
		}

		if (tomlRepoName2.type != TOML_STRING) {
			fprintf(stderr, "You tinkered with the toml files didn't ya!\n");
			string_free(fpacmPackage);
			toml_free(result);
			exit(1);
		}
		if (strcmp(tomlRepoName2.u.str.ptr, repo) == 0) {
			printf("The repository already exists in the codebase\n");
			string_free(fpacmPackage);
			toml_free(result);
			exit(0);
		}

		string_free(fpacmPackage);
		toml_free(result);
		exit(0);
	}
	FILE* toml = fopen(fpacmPackage, "w");
	fprintf(toml, "[metadata]\nrepo = \"%s\"", repo);
	fclose(toml);
	message("Registered repository\n", stdout, "32");

	string_free(fpacmPackage);
}

void initializerepos() {
	struct dirent* de;

	vector(string) tomlFiles = vector_create();

	DIR* packs = opendir(".fpacm/packs");

	if (packs == NULL) {
		fprintf(stderr, "Could not open .fpacm/packs\n");
		exit(1);
	}

	while ((de = readdir(packs)) != NULL) {
		string tomlFile = string_create(de->d_name);
		if (strcmp(tomlFile, ".") == 0 || strcmp(tomlFile, "..") == 0) continue;
		vector_add(&tomlFiles, tomlFile);
	}

	vector(string) repos = vector_create();

	for (int i = 0; i < vector_size(tomlFiles); i++) {
		string tomlFile = tomlFiles[i];
		string_insert(&tomlFile, 0, ".fpacm/packs/");
		toml_result_t result = toml_parse_file_ex(tomlFile);
		if (!result.ok) {
			fprintf(stderr, "Something went wrong with initializing the file '%s'\n", tomlFile);
			string_free(tomlFile);
			vector_free(tomlFiles);
			toml_free(result);
			exit(1);
		}

		toml_datum_t repo = toml_seek(result.toptab, "metadata.repo");
		if (repo.type != TOML_STRING) {
			fprintf(stderr, "You tinkered with the toml files didn't ya!\n");
			string_free(tomlFile);
			vector_free(tomlFiles);
			toml_free(result);
			exit(1);
		}

		toml_datum_t repo2 = toml_seek(result.toptab, "metadata.repo2");
		if (repo2.type != TOML_UNKNOWN && repo2.type != TOML_STRING) {
			fprintf(stderr, "You tinkered with the toml files didn't ya!\n");
			string_free(tomlFile);
			vector_free(tomlFiles);
			toml_free(result);
			exit(1);
		}

		vector_add(&repos, string_create(repo.u.str.ptr));
		if (repo2.type == TOML_STRING) vector_add(&repos, string_create(repo2.u.str.ptr));

		toml_free(result);
		string_free(tomlFile);
	}

	for (int i = 0; i < vector_size(repos); i++) {
		string repo = string_create(repos[i]);
		string repoName = getreponame(repo);
		string repoLocation = string_create(".fpacm/repos/");
		string_add(&repoLocation, repoName);
		if (exists(repoLocation)) continue;

		string cmd = string_create("git clone -q ");
		string_add(&cmd, repo);
		string_add(&cmd, " .fpacm/repos/");
		string_add(&cmd, repoName);
		exec(cmd);

		string_free(cmd);
		string_free(repo);
		string_free(repoLocation);
		string_free(repos[i]);

		string msg = string_create("Initialized repository '");
		string_add(&msg, repoName);
		string_add(&msg, "'\n");
		message(msg, stdout, "32");

		string_free(msg);
		string_free(repoName);
	}

	closedir(packs);
	vector_free(tomlFiles);
	vector_free(repos);
}

int main(int argc, char** argv) {
	create_directory(".fpacm");
	create_directory(".fpacm/packs");
	create_directory(".fpacm/repos");

	for (int i = 1; i < argc; i++) {
		string arg = string_create(argv[i]);

		if (strcmp(argv[i], "repo") == 0) {
			i++;
			registerrepo(argv[i]);
		} else if (strcmp(argv[i], "init") == 0) {
			initializerepos();
		} else if (strcmp(argv[i], "reset") == 0) {
			remove_directory(".fpacm");

			create_directory(".fpacm");
			create_directory(".fpacm/packs");
			create_directory(".fpacm/repos");
		}

		else {
			string tmp = string_create("argument not found: '");
			string_add(&tmp, arg);
			string_add(&tmp, "'\n");
			message(tmp, stderr, "91");
			string_free(tmp);
			exit(1);
		}

		string_free(arg);
	}

	return 0;
}
