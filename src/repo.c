#include <stdio.h>
#include <string.h>

#include "../c-string-library/str.h"
#include "../c-vector/vec.h"
#include "../tomlc17/src/tomlc17.h"
#include "essentials.h"
#include "init.h"

#define TINKERED(a)         \
	do {                    \
		fprintf(stderr, a); \
		exit(1);            \
	} while (0)

void removerepo(string url, string branch) {
	string head = getGitHead();

	string fpacmPackage = getRepoName(url);
	string_add(&fpacmPackage, ".toml");
	string_replace(&fpacmPackage, 0, 0, "/.fpacm/packs/");

	string_insert(&fpacmPackage, 0, head);

	if (!exists(fpacmPackage)) {
		message("Package ", stderr, MESSAGE_ERROR);
		fprintf(stderr, "'%s' not found\n", url);
		string_free(fpacmPackage);
		string_free(head);
		exit(1);
	}
	toml_result_t result = toml_parse_file_ex(fpacmPackage);
	if (!result.ok) {
		message("Something went wrong with removing the package", stderr, MESSAGE_ERROR);
		fprintf(stderr, " '%s'\n", fpacmPackage);
		string_free(fpacmPackage);
		toml_free(result);
		string_free(head);
		exit(1);
	}

	toml_datum_t repo = toml_seek(result.toptab, "repo.url");
	toml_datum_t branch1 = toml_seek(result.toptab, "repo.branch");

	if ((repo.type != TOML_STRING) ||
		(branch1.type != TOML_STRING)) TINKERED("You tinkered with the toml files didn't ya!\n");

	toml_datum_t repo2 = toml_seek(result.toptab, "repo2.url");
	toml_datum_t branch2 = toml_seek(result.toptab, "repo2.branch");

	if ((repo2.type != TOML_UNKNOWN && repo2.type != TOML_STRING) ||
		(branch2.type != TOML_UNKNOWN && branch2.type != TOML_STRING)) TINKERED("You tinkered with the toml files didn't ya!\n");

	if (repo2.type != TOML_UNKNOWN && branch2.type != TOML_UNKNOWN) {
		FILE* tomlPackage = fopen(fpacmPackage, "w");
		if (strcmp(repo2.u.str.ptr, url) == 0 && strcmp(repo2.u.str.ptr, branch) == 0) fprintf(tomlPackage, "[repo]\nurl = \"%s\"\nbranch=\"%s\"", repo.u.str.ptr, branch1.u.str.ptr);
		else if (strcmp(repo.u.str.ptr, url) == 0 && strcmp(branch1.u.str.ptr, branch) == 0) fprintf(tomlPackage, "[repo]\nurl = \"%s\"\nbranch=\"%s\"", repo2.u.str.ptr, branch2.u.str.ptr);
		else {
			message("Package ", stderr, MESSAGE_ERROR);
			fprintf(stderr, "'%s' not found\n", url);
			string_free(fpacmPackage);
			string_free(head);
			toml_free(result);
			fclose(tomlPackage);
			exit(1);
		}
		fclose(tomlPackage);
	} else if (strcmp(repo.u.str.ptr, url) == 0 && strcmp(branch1.u.str.ptr, branch) == 0) {
		string* args = vector_create();
		vector_add4(&args, "git", "rm", fpacmPackage, "-f");
		exec(args);
		vector_free(args);
	} else {
		message("Package ", stderr, MESSAGE_ERROR);
		fprintf(stderr, "'%s' not found\n", url);
		string_free(fpacmPackage);
		string_free(head);
		exit(1);
	}

	message("Removed repository\n", stdout, MESSAGE_INFO);

	toml_free(result);
	string_free(head);
	string_free(fpacmPackage);
}

void registerrepo(string url, string branch) {
	string head = getGitHead();

	string fpacmPackage = getRepoName(url);
	string_add(&fpacmPackage, ".toml");
	string_replace(&fpacmPackage, 0, 0, "/.fpacm/packs/");
	string_insert(&fpacmPackage, 0, head);

	if (exists(fpacmPackage)) {
		toml_result_t result = toml_parse_file_ex(fpacmPackage);
		if (!result.ok) {
			message("Something went wrong with registering the package", stderr, MESSAGE_ERROR);
			fprintf(stderr, " '%s'\n", fpacmPackage);
			string_free(fpacmPackage);
			toml_free(result);
			exit(1);
		}
		toml_datum_t tomlRepoName = toml_seek(result.toptab, "repo.url");
		toml_datum_t tomlBranchName = toml_seek(result.toptab, "repo.branch");

		if (tomlRepoName.type != TOML_STRING) {
			string_free(fpacmPackage);
			toml_free(result);
			TINKERED("You tinkered with the toml files didn't ya!\n");
		}
		if (strcmp(tomlRepoName.u.str.ptr, url) == 0 && strcmp(tomlBranchName.u.str.ptr, branch) == 0) {
			string_free(fpacmPackage);
			toml_free(result);
			TINKERED("The repository already exists in the codebase\n");
		}

		toml_datum_t tomlRepoName2 = toml_seek(result.toptab, "repo2.url");
		toml_datum_t tomlBranchName2 = toml_seek(result.toptab, "repo2.branch");

		if (tomlRepoName2.type == TOML_UNKNOWN && tomlBranchName2.type == TOML_UNKNOWN) {
			string fileContents = getFileContents(fpacmPackage);

			message("Registered repository\n", stdout, MESSAGE_INFO);

			FILE* toml = fopen(fpacmPackage, "w");
			fprintf(toml, "%s\n[repo2]\nurl = \"%s\"\nbranch = \"%s\"", fileContents, url, branch);
			fclose(toml);

			string_free(fileContents);
			string_free(fpacmPackage);
			toml_free(result);
			exit(0);
		}

		else if (tomlRepoName2.type != TOML_STRING || tomlBranchName2.type != TOML_BOOLEAN) {
			string_free(fpacmPackage);
			toml_free(result);
			TINKERED("You tinkered with the toml files didn't ya!\n");
		}
		if (strcmp(tomlRepoName2.u.str.ptr, url) == 0 && strcmp(tomlBranchName2.u.str.ptr, branch) == 0) {
			string_free(fpacmPackage);
			toml_free(result);
			message("The repository already exists in the codebase\n", stdout, MESSAGE_INFO);
			exit(0);
		}

		toml_free(result);
	}
	FILE* toml = fopen(fpacmPackage, "w");
	fprintf(toml, "[repo]\nurl = \"%s\"\nbranch=\"%s\"", url, branch);
	fclose(toml);

	string* args = vector_create();

	vector_add4(&args, "git", "add", fpacmPackage, "-f");
	exec(args);

	message("Registered repository\n", stdout, MESSAGE_INFO);

	vector_free(args);
	string_free(fpacmPackage);
	string_free(head);
}
