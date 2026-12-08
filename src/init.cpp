#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

std::string getFileContents(std::ifstream file) {
	std::string fileContents;
	std::string str;
	while (std::getline(file, str)) {
		fileContents += str;
		fileContents.push_back('\n');
	}
	file.close();
	return fileContents;
}

void registerrepo(std::string repo) {
	std::string repoName;
	for (char c : repo) {
		repoName.push_back(c);
		if (c == '/') {
			repoName.clear();
		}
	}
	if (!std::filesystem::exists(".fpacm/packs")) {
		std::ofstream packs(".fpacm/packs");
		packs << "";
		packs.close();
	}

	std::ifstream packI(".fpacm/packs");
	std::string	  packstr;
	while (std::getline(packI, packstr)) {
		if (packstr == repo) {
			std::cerr << "Repository already exists\n";
			exit(1);
		}
	}

	std::cout << "Cloning to '.fpacm/repos/" + repoName + "'\n";
	system(("git clone -q " + repo + " .fpacm/repos/" + repoName).c_str());
	std::cout << "Finished\n";
	std::filesystem::create_directories(".fpacm");
	std::filesystem::create_directories(".fpacm/repos");
	std::string	  packContents{getFileContents(std::ifstream(".fpacm/packs"))};
	std::ofstream pack(".fpacm/packs");
	pack << packContents << "\n"
		 << repo;
	pack.close();
	std::cout << "Registered '" + repoName + "'\n";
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
			if (std::filesystem::exists(".fpacm")) {
				std::cerr << "Fpacm already initialized\n";
				exit(1);
			}
			system("git init");
			std::string	  gitignoreContents{getFileContents(std::ifstream(".gitignore"))};
			std::ofstream gitignore(".gitignore");
			gitignore << "# DO NOT REMOVE -- added by fpacm\n"
					  << ".fpacm/repos\n"
					  << "# ADD OTHER STUFF FROM HERE\n"
					  << gitignoreContents;
			gitignore.close();
			std::filesystem::create_directories(".fpacm");
			std::filesystem::create_directories(".fpacm/repos");
			std::ofstream packs(".fpacm/packs");
			packs << "";
			packs.close();
		} else if (args.at(i) == "build") {
		} else {
			std::cerr << "Argument not found: '" + args.at(i) + "'\n";
			exit(1);
		}
	}
	return 0;
}
