#include <iostream>
#include <curl/curl.h>
#include <fstream>
#include <ctime>
#include <string>
#include <cstdint>

using std::ofstream, std::string, std::time, std::ostream, std::ios, std::cout, std::endl, std::cerr;

size_t write_data(void *ptr, size_t size, size_t nmemb, void *stream) {
	ofstream *out = static_cast<ofstream*>(stream);
	out->write(static_cast<char*>(ptr), size * nmemb);
	return size * nmemb;
}

int downloadByMonthOffset(const int& offset) {
	// calculating the date
	std::time_t current_time = time(nullptr);
	std::tm* tm = std::localtime(&current_time);

	int prev_month = tm->tm_mon - offset;
	int year = tm->tm_year + 1900;

	if (prev_month <=0) {
		prev_month += 12;
		year -= 1;
	}

	string date = std::to_string(year);
	if (prev_month < 10)
		date += "0";
	date += std::to_string(prev_month);

	// downloading file
	string date_file = date + "01.as-rel2.txt.bz2";
	std::ifstream check(date_file);
	if (check.good()) {
		cout << "File exists already: " << date_file << endl;
		return 0;
	}

	// creating curl
	CURL *curl = curl_easy_init();
	if (!curl) {
		cout << "Initializing curl failed" << endl;
		return 1;
	}
		
	string url = "https://publicdata.caida.org/datasets/as-relationships/serial-2/" + date_file;

	cout << "Downloading: " << url << endl;

	ofstream outfile(date_file, ios::binary);
	curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &outfile);
	curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
	CURLcode res = curl_easy_perform(curl);
	curl_easy_cleanup(curl);
	outfile.close();

	if (res != CURLE_OK) {
		cerr << "Download failed: " << curl_easy_strerror(res) << endl;
		std::remove(date_file.c_str());
		return 1;
	} else {
		cout << "Download successful!" << endl;
		// call unzip program
		string unzip = "./unzip " + date_file;
		int unzip_result = std::system(unzip.c_str());
		if (unzip_result != 0) {
			cerr << "Failed to decompress file " << date_file << endl;
			return 1;
		}
		return 0;
	}

}

int main() {
	// trying most recent months
	for (int offset = 0; offset <= 5; offset++) {
		if (downloadByMonthOffset(offset) == 0)
			return 0;
	}
	cerr << "Could not download data from the past 5 months" << endl;
	return 1;
}
