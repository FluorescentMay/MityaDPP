#include <string>
#include <iostream>
#include <filesystem>
#include <vector>
#include <random>


int main() {

	std::string imagePath = "./images";
	std::vector<std::string> images;

	for (const auto & entry : std::filesystem::directory_iterator(imagePath)) {
		images.push_back(entry.path().string());
	}

	/* for (const auto& img: images) {
	   std::cout << img << std::endl;
	   }
	   */

	std::mt19937 gen{std::random_device{}()};
	std::uniform_int_distribution<std::size_t> dist(0, images.size() - 1);
	int randomIndex = dist(gen);

	std::string randomImage = images[randomIndex];

	std::cout << randomImage << std::endl;
	return 0;
}
