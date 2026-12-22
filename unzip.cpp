#include <cstdlib>
#include <iostream>
#include <string>
#include <fstream>

using std::system, std::string, std::cerr, std::cout, std::endl;

int decompressFile(const string& filename) {
	// check if file exists
	std::ifstream check(filename);
	if (!check.good()) {
		cerr << "File not found: " << filename << endl;
		return 1;
	}

	// decompressing
	string command = "bunzip2 -f " + filename;
	int result = system(command.c_str());
	if (result != 0) {
		cerr << "Failed to decompress file" << endl;
		return 1;
	}
	cout << "Decompressed successfully!" << endl;
	return 0;
}

int main(int argc, char* argv[]) {
	if (argc < 2) {
		cerr << "Usage: " << argv[0] << " <filename.bz2>" << endl;
		return 1;
	}
	return decompressFile(argv[1]);
}
