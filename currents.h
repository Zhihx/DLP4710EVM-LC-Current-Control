#pragma once
#include <vector>
#include <cmath>
#include <string>

/**
 * load currents from .txt file
 * return std::vector
 */
std::vector<int> load_signal_from_file() {
	// currents file should be in same folder with .exe 
	const std::string file_path("./currents.txt");

	std::vector<int> signal;
	std::ifstream file(file_path);

	if (!file.is_open()) {
		// print error message if cannot open .txt file
		std::cerr << "Error: Could not open file " << file_path << std::endl;
		return signal;
	}

	double temp_val;
	while (file >> temp_val) {
		int val = static_cast<int>(std::round(temp_val));
		signal.push_back(val);
	}

	file.close();
	std::cout << "Success: LED currents loaded!" << std::endl;
	return signal;
}