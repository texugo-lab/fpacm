#include "init.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"
#include "../tomlc17/src/tomlc17.h"
#include "essentials.h"

char* getRepoName(const char* repo) {
	string repoName = string_create(repo);
	int	   j = 0;
	for (size_t i = 0; i < strlen(repo); i++) {
		char c = repoName[i];
		j++;
		if (c == '/' && i != strlen(repo) - 1) j = 0;
	}
	string_remove(repoName, 0, strlen(repo) - j);
	return repoName;
}

#define TINKERED(a)             \
	do {                        \
		fprintf(stderr, a);     \
		string_free(tomlFile);  \
		vector_free(tomlFiles); \
		toml_free(result);      \
		exit(1);                \
	} while (0)

void initializerepos() {
	struct dirent* de;

	string* tomlFiles = vector_create();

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

	closedir(packs);

	string** repos = vector_create();
	for (int i = 0; i < 2; i++) vector_add(&repos, (string*)vector_create());

	const string* urls = repos[0];
	const string* branches = repos[1];

	for (vec_size_t i = 0; i < vector_size(tomlFiles); i++) {
		string tomlFile = tomlFiles[i];
		string_insert(&tomlFile, 0, ".fpacm/packs/");
		toml_result_t result = toml_parse_file_ex(tomlFile);

		if (!result.ok) {
			TINKERED("Something went wrong with loading the package file\n");
		}

		toml_datum_t repo = toml_seek(result.toptab, "repo.url");
		toml_datum_t branch = toml_seek(result.toptab, "repo.branch");

		if (repo.type != TOML_STRING ||
			branch.type != TOML_STRING) TINKERED("You tinkered with the toml files didn't ya!\n");

		toml_datum_t repo2 = toml_seek(result.toptab, "repo2.url");
		toml_datum_t branch2 = toml_seek(result.toptab, "repo2.branch");

		if ((repo2.type != TOML_UNKNOWN && repo2.type != TOML_STRING) ||
			(branch2.type != TOML_UNKNOWN && branch2.type != TOML_STRING)) TINKERED("You tinkered with the toml files didn't ya!\n");

		vector_add(&repos[0], string_create(repo.u.str.ptr));
		vector_add(&repos[1], string_create(branch.u.str.ptr));

		if (repo2.type == TOML_STRING && branch2.type == TOML_STRING) {
			vector_add(&repos[0], string_create(repo2.u.str.ptr));
			vector_add(&repos[1], string_create(branch2.u.str.ptr));
		}

		toml_free(result);
		string_free(tomlFile);
	}

	for (vec_size_t i = 0; i < vector_size(repos[0]); i++) {
		char   tmp;
		FILE*  cmdToplevel = popen("git rev-parse --show-toplevel", "r");
		string head = string_create("");
		while ((tmp = fgetc(cmdToplevel)) != EOF) string_add_char(&head, tmp);
		pclose(cmdToplevel);
		string_remove(head, string_size(head), 1);

		string url = string_create(urls[i]);
		string branch = string_create(branches[i]);
		string repoName = getRepoName(url);
		string repoLocation = string_create(head);
		string_add(&repoLocation, "/.fpacm/repos/");
		string_add(&repoLocation, repoName);
		string repoInitLocation = string_create(url);
		for (str_size i = 0; i < string_size(repoInitLocation); i++)
			if (repoInitLocation[i] == '/') string_replace(&repoInitLocation, i, 1, "%");

		string_insert(&repoInitLocation, 0, head);
		string_insert(&repoInitLocation, strlen(head), "/.fpacm/inits/");

		if (exists(repoInitLocation)) {
			message("Already initialized ", stdout, MESSAGE_INFO);
			printf("'%s'\n", url);
			string_free(url);
			string_free(branch);
			string_free(repoName);
			string_free(repoLocation);
			string_free(repoInitLocation);
			string_free(head);
			continue;
		}

		if (exists(repoLocation)) {
			for (unsigned int i = 2; i < 0x7ff; i++) {
				string_replace(&repoLocation, 0, string_size(repoLocation), ".fpacm/repos/");
				string_add(&repoLocation, repoName);
				char num[5];
				snprintf(num, sizeof(num), "%d", i);
				string_add(&repoLocation, num);

				string locationExists = (exists(repoLocation)) ? "true" : NULL;
				if (locationExists == NULL) break;
			}
		}

		string* args = vector_create();
		vector_add6(&args, "git", "clone", url, repoLocation, "-b", branch);
		if (exec(args) != 0) {
			message("Could not initialize repository '", stderr, MESSAGE_ERROR);
			printf("%s'\n", repoName);
			continue;
		}

		create_directory(repoInitLocation);

		string msg = string_create("Initialized repository '");
		string_add(&msg, repoName);

		string_add(&msg, "'\n");
		message(msg, stdout, MESSAGE_INFO);

		string_free(repoLocation);
		vector_free(args);
		string_free(url);
		string_free(branch);
		string_free(repoName);
		string_free(repoInitLocation);
		string_free(msg);
	}

	for (vec_size_t i = 0; i < vector_size(repos[0]); i++) {
		string_free(repos[0][i]);
		string_free(repos[1][i]);
	}
	vector_free(tomlFiles);
	vector_free(repos[0]);
	vector_free(repos[1]);
	vector_free(repos);
}
