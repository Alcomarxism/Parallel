#include <iostream>
#include <thread>
#include <atomic>
#include <random>
#include <string>
#include <memory>
#include <chrono>
#include <mutex>

#define DELAY_TIME_MS 10
#define DELAY_TIME_PRINT 1000

enum Side{left,right};

class Bridge {
private:
	enum Direction { none, leftToRight, rightToLeft };
	const unsigned int id;
	std::atomic<Direction> dir;
	std::atomic<unsigned int> currPeoples;
	const unsigned int maxPeoples;
	const unsigned int timeToCross;
	std::mutex mtx;
public:
	Bridge(unsigned int bridgeId, unsigned int maxPeoplesAtBridge,unsigned int crossTime);
	bool addPeople(Side side);
	void printInfo();
	void crossBridge();
};

void peopleGenerator(const unsigned int minTime, const unsigned int maxTime, const Side side, std::atomic<unsigned int>& waitPeoples);
void peopleSperader(const Side side, std::vector<std::unique_ptr<Bridge>>& bridges, std::atomic<unsigned int>& waitPeoples);
void monitor(std::atomic<unsigned int>& leftWait, std::atomic<unsigned int>& rightWait, std::vector<std::unique_ptr<Bridge>>& bridges);

int main() {
	std::atomic<unsigned int> leftWait(0);
	std::atomic<unsigned int> rightWait(0);
	std::vector<std::unique_ptr<Bridge>> bridges;
	unsigned int numBridges=0;
	unsigned int minTimeLeft = 0,maxTimeLeft=0;
	unsigned int minTimeRight = 0, maxTimeRight = 0;
	std::cout << "Enter the number of bridges:";
	std::cin >> numBridges;
	bridges.reserve(numBridges);
	for (unsigned int i = 0;i < numBridges;i++) {
		unsigned int maxCapacity = 0;
		unsigned int timeToCross = 0;
		std::cout << "Enter the bridge "<<i<< " max capacity:";
		std::cin >> maxCapacity;
		std::cout << "Enter time to cross bridge " << i << " (ms):";
		std::cin >> timeToCross;
		bridges.push_back(std::make_unique<Bridge>(i, maxCapacity,timeToCross));
	}
	std::cout << "Enter min time between peoples come from left (ms):";
	std::cin >> minTimeLeft;
	std::cout << "Enter max time between peoples come from left (ms):";
	std::cin >> maxTimeLeft;
	std::cout << "Enter min time between peoples come from right (ms):";
	std::cin >> minTimeRight;
	std::cout << "Enter max time between peoples come from right (ms):";
	std::cin >> maxTimeRight;
	std::thread leftGenerator(peopleGenerator,minTimeLeft,maxTimeLeft,left, std::ref(leftWait));
	std::thread rightGenerator(peopleGenerator,minTimeRight,maxTimeRight,right, std::ref(rightWait));
	std::thread leftSperader(peopleSperader,left,std::ref(bridges), std::ref(leftWait));
	std::thread rightSperader(peopleSperader,right,std::ref(bridges), std::ref(rightWait));
	std::thread mon(monitor, std::ref(leftWait), std::ref(rightWait), std::ref(bridges));
	mon.join();
	leftSperader.join();
	rightSperader.join();
	leftGenerator.join();
	rightGenerator.join();
	return 0;
}

void monitor(std::atomic<unsigned int>& leftWait, std::atomic<unsigned int>& rightWait, std::vector<std::unique_ptr<Bridge>>& bridges){
	std::chrono::time_point start = std::chrono::high_resolution_clock::now();
	while (true) {
		std::cout << "\033[2J\033[H";
		std::cout << "Wait at left side " << leftWait.load() << std::endl;
		std::cout << "Wait at right side " << rightWait.load() << std::endl;
		for (unsigned int i = 0;i < bridges.size();i++)
			bridges[i]->printInfo();
		std::chrono::duration<double> nowTime = std::chrono::high_resolution_clock::now() - start;
		std::cout << "Work time: " << nowTime.count() << " s" << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_TIME_PRINT));
	}
}

void peopleGenerator(const unsigned int minTime,const unsigned int maxTime,const Side side, std::atomic<unsigned int>& waitPeoples) {
	std::mt19937 generator(std::random_device{}());
	std::uniform_int_distribution<unsigned int> distribution(minTime, maxTime);
	while (true) {
		unsigned int randTime = distribution(generator);
		std::this_thread::sleep_for(std::chrono::milliseconds(randTime));
		waitPeoples++;
	}
}

void peopleSperader(const Side side, std::vector<std::unique_ptr<Bridge>>& bridges, std::atomic<unsigned int>& waitPeoples){
	while (true) {
		if (waitPeoples > 0) {
			for (int i = 0;i < bridges.size();i++) {
				if (bridges[i]->addPeople(side)) {
					waitPeoples--;
					break;
				}
			}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(DELAY_TIME_MS));
	}
}

Bridge::Bridge(unsigned int bridgeId, unsigned int maxPeoplesAtBridge, unsigned int crossTime) :id(bridgeId), maxPeoples(maxPeoplesAtBridge), dir(none), currPeoples(0),timeToCross(crossTime){}

bool Bridge::addPeople(Side side) {
	std::lock_guard<std::mutex> lock(mtx);
	if (currPeoples >= maxPeoples)
		return false;
	if ((side == right && dir == leftToRight) || (side == left && dir == rightToLeft))
		return false;
	currPeoples++;
	if (dir == none)
		dir = ((side == left) ? leftToRight : rightToLeft);
	std::thread crossingPeople(&Bridge::crossBridge, this);
	crossingPeople.detach();
	return true;
}

void Bridge::crossBridge()
{
	std::this_thread::sleep_for(std::chrono::milliseconds(timeToCross));
	std::lock_guard<std::mutex> lock(mtx);
	currPeoples--;
	if (currPeoples == 0)
		dir = none;
}

void Bridge::printInfo()
{
	std::lock_guard<std::mutex> lock(mtx);
	std::cout << "Bridge " << id << ": " << "Direction ";
	switch (dir) {
	case leftToRight:
		std::cout << "Left to right";
		break;
	case rightToLeft:
		std::cout << "Right to left";
		break;
	default:
		std::cout << "None";
		break;
	}
	std::cout << " Peoples " << currPeoples << std::endl;
}


