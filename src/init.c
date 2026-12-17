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
	for (int i = 0; i < 6; i++) vector_add(&repos, (string*)vector_create());

	const string* urls = repos[0];
	const string* branches = repos[1];
	const string* inits = repos[2];
	const string* lines = repos[3];
	const string* cols = repos[4];
	const string* files = repos[5];

	for (vec_size_t i = 0; i < vector_size(tomlFiles); i++) {
		string tomlFile = tomlFiles[i];
		string_insert(&tomlFile, 0, ".fpacm/packs/");
		toml_result_t result = toml_parse_file_ex(tomlFile);

#define TINKERED(a)             \
	do {                        \
		fprintf(stderr, a);     \
		string_free(tomlFile);  \
		vector_free(tomlFiles); \
		toml_free(result);      \
		exit(1);                \
	} while (0)

		if (!result.ok) {
			TINKERED("Something went wrong with loading the package file\n");
		}

		toml_datum_t repo = toml_seek(result.toptab, "repo.url");
		toml_datum_t branch = toml_seek(result.toptab, "repo.branch");
		toml_datum_t init = toml_seek(result.toptab, "repo.initialized");

		if (repo.type != TOML_STRING ||
			branch.type != TOML_STRING ||
			init.type != TOML_BOOLEAN) TINKERED("You tinkered with the toml files didn't ya!\n");

		toml_datum_t repo2 = toml_seek(result.toptab, "repo2.url");
		toml_datum_t branch2 = toml_seek(result.toptab, "repo2.branch");
		toml_datum_t init2 = toml_seek(result.toptab, "repo2.initialized");

		if ((repo2.type != TOML_UNKNOWN && repo2.type != TOML_STRING) ||
			(branch2.type != TOML_UNKNOWN && branch2.type != TOML_STRING) ||
			(init2.type != TOML_UNKNOWN && init2.type != TOML_BOOLEAN)) TINKERED("You tinkered with the toml files didn't ya!\n");

		vector_add(&repos[0], string_create(repo.u.str.ptr));
		vector_add(&repos[1], string_create(branch.u.str.ptr));
		vector_add(&repos[2], string_create(init.u.boolean ? "true" : "false"));
		char tmp[4];
		snprintf(tmp, sizeof(tmp), "%d", init.lineno);
		vector_add(&repos[3], string_create(tmp));
		snprintf(tmp, sizeof(tmp), "%d", init.colno);
		vector_add(&repos[4], string_create(tmp));
		vector_add(&repos[5], string_create(tomlFile));

		if (repo2.type == TOML_STRING && branch2.type == TOML_STRING && init2.type == TOML_BOOLEAN) {
			vector_add(&repos[0], string_create(repo2.u.str.ptr));
			vector_add(&repos[1], string_create(branch2.u.str.ptr));
			vector_add(&repos[2], string_create(init2.u.boolean ? "true" : "false"));
			snprintf(tmp, sizeof(tmp), "%d", init2.lineno);
			vector_add(&repos[3], string_create(tmp));
			snprintf(tmp, sizeof(tmp), "%d", init2.colno);
			vector_add(&repos[4], string_create(tmp));
			vector_add(&repos[5], string_create(tomlFile));
		}

		toml_free(result);
		string_free(tomlFile);
	}

	for (vec_size_t i = 0; i < vector_size(repos[0]); i++) {
		string repo = string_create(urls[i]);
		string init = inits[i];
		string branch = string_create(branches[i]);
		string line = lines[i];
		string col = cols[i];
		string file = files[i];
		string repoName = getRepoName(repo);
		string repoLocation = string_create(".fpacm/repos/");
		string_add(&repoLocation, repoName);

		if (strcmp(init, "true") == 0) continue;

		string fileContents = getFileContents(file);

		int tmpline = 1;
		int tmpcol = 0;

		string fileContentsBeforeInitVar = string_create(fileContents);
		string fileContentsAfterInitVar = string_create(fileContents);

		for (size_t i = 0; i < strlen(fileContents); i++) {
			if (fileContents[i] == '\n') {
				tmpline++;
				tmpcol = 0;
			}
			tmpcol++;

			if (tmpline == atoi(line) && tmpcol == atoi(col)) {
				string_remove(fileContentsBeforeInitVar, i + 1, string_size(fileContentsBeforeInitVar) - i - 1);
				string_remove(fileContentsAfterInitVar, 0, i + strlen(init) + 1);
				break;
			}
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
		vector_add6(&args, "git", "clone", repo, repoLocation, "-b", branch);
		if (exec(args) != 0) {
			message("Could not initialize repository '", stderr, MESSAGE_ERROR);
			printf("%s'\n", repoName);
			continue;
		}
		vector_free(args);

		string_free(repo);
		string_free(branch);
		string_free(repoLocation);

		FILE* fileOut = fopen(file, "w");
		fprintf(fileOut, "%strue%s", fileContentsBeforeInitVar, fileContentsAfterInitVar);
		fclose(fileOut);

		string msg = string_create("Initialized repository '");
		string_add(&msg, repoName);

		string_free(repoName);

		string_add(&msg, "'\n");
		message(msg, stdout, MESSAGE_INFO);

		string_free(fileContentsBeforeInitVar);
		string_free(fileContentsAfterInitVar);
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
