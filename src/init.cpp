#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

void registerrepo(std::string repo) {
	std::string repoName;
	for (char c : repo) {
		repoName.push_back(c);
		if (c == '/') {
			repoName.clear();
		}
	}
	system(("git clone -q " + repo + " .fpacm/repos/" + repoName).c_str());
	std::filesystem::create_directories(".fpacm");
	std::filesystem::create_directories(".fpacm/packs");
	std::filesystem::create_directories(".fpacm/repos");
	std::ofstream pack(".fpacm/packs/" + repoName);
	pack << "init";
	pack.close();
}

int main(int argc, char** argv) {
	std::vector<std::string> args(argv + 1, argv + argc);

	for (int i = 0; i < argc - 1; i++) {
		if (args.at(i) == "get") {
			if (i < argc) {
				i++;
				registerrepo(args.at(i));
			} else {
				std::cerr << "Cannot get\n";
				exit(1);
			}
		} else if (args.at(i) == "init") {
			system("git init");
			std::ofstream gitignore(".gitignore");
			gitignore << ".fpacm/repos";
			gitignore.close();
			std::filesystem::create_directories(".fpacm");
			std::filesystem::create_directories(".fpacm/packs");
		} else {
			std::cerr << "Argument not found: '" + args.at(i) + "'\n";
			exit(1);
		}
	}
	return 0;
}
