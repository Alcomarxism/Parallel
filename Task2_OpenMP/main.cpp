#include <iostream>
#include <omp.h>
#include <vector>
#include <chrono>
#include <climits>
#define BATCH_SIZE 1024

bool compareResults(std::pair<int, std::vector<int>> res1, std::pair<int, std::vector<int>> res2);
bool isPrime(int num);
void findPrimesAtInterval(int start, int end, std::vector<int>& primes);
void findExtraPrimes(int start, int k, std::vector<int>& primes);
bool checkBatch(std::vector<int>& primes, int k, int N, std::pair<int, std::vector<int>>& result);
std::pair<int, std::vector<int>> findSeqence(int N, int k);
std::pair<int, std::vector<int>> findParallel(int N, int k);

int main() {
	int k;
	int N;
	std::cout << "N:";
	std::cin >> N;
	std::cout << "k:";
	std::cin >> k;

	std::chrono::time_point<std::chrono::high_resolution_clock> startSeries = std::chrono::high_resolution_clock::now();
	std::pair<int, std::vector<int>> resSeries = findSeqence(N, k);
	std::chrono::time_point<std::chrono::high_resolution_clock> endSeries = std::chrono::high_resolution_clock::now();
	
	std::cout << "Series result: ";
	for (int j = 0;j < resSeries.second.size() - 1;j++)
		std::cout << resSeries.second[j] << "+";
	std::cout << resSeries.second[resSeries.second.size() - 1] << "=" << resSeries.first << std::endl;
	std::chrono::duration<double> seriesTime = endSeries - startSeries;
	std::cout << "Series work time: " << seriesTime.count() << " s" << std::endl;
	std::cout << std::endl;

	std::chrono::time_point<std::chrono::high_resolution_clock> startParallel = std::chrono::high_resolution_clock::now();
	std::pair<int, std::vector<int>> resParallel = findParallel(N, k);
	std::chrono::time_point<std::chrono::high_resolution_clock> endParallel = std::chrono::high_resolution_clock::now();
	
	std::cout << "Parallel result: ";
	for (int j = 0;j < resParallel.second.size() - 1;j++)
		std::cout << resParallel.second[j] << "+";
	std::cout << resParallel.second[resParallel.second.size() - 1] << "=" << resParallel.first << std::endl;
	std::chrono::duration<double> parallelTime = endParallel - startParallel;
	std::cout << "Parallel work time: " << parallelTime.count() << " s" << std::endl;
	std::cout << std::endl;

	if (compareResults(resSeries,resParallel))
		std::cout << "Compare results: OK" << std::endl;
	else
		std::cout << "Compare results: wrong" << std::endl;

	std::cout << "Speedup: " <<  seriesTime.count()/parallelTime.count();
	return 0;
}


std::pair<int, std::vector<int>> findSeqence(int N, int k) {
	std::pair<int, std::vector<int>> result;
	int checkedEnd = 0;
	while (true) {
		int start = checkedEnd;
		int end = BATCH_SIZE + checkedEnd;
		std::vector<int> primesVec;
		findPrimesAtInterval(start, end, primesVec);
		findExtraPrimes(end, k - 1, primesVec);
		if (checkBatch(primesVec, k, N, result))
			break;
		checkedEnd += BATCH_SIZE;
	}
	return result;
}

std::pair<int, std::vector<int>> findParallel(int N, int k) {
	std::pair<int, std::vector<int>> result;
	result.first = INT_MAX;
	#pragma omp parallel
	{
		int checkedEnd = 0;
		int myNum = omp_get_thread_num();
		int threadsNum = omp_get_num_threads();
		std::pair<int, std::vector<int>> threadResult;
		while (checkedEnd < result.first) {
			int start = myNum * BATCH_SIZE + checkedEnd;
			int end = (myNum + 1) * BATCH_SIZE + checkedEnd;
			std::vector<int> primesVec;
			findPrimesAtInterval(start, end, primesVec);
			findExtraPrimes(end, k - 1, primesVec);
			if (checkBatch(primesVec, k, N, threadResult))
				break;
			checkedEnd += threadsNum * BATCH_SIZE;
		}
		#pragma omp critical
		{
			if (threadResult.first < result.first) {
				result = threadResult;
			}
		}
	}
	return result;
}

void findPrimesAtInterval(int start, int end, std::vector<int>& primes) {
	for (int i = start;i < end;i++)
		if (isPrime(i))
			primes.push_back(i);
}
void findExtraPrimes(int start, int k, std::vector<int>& primes) {
	int cnt = 0;
	for (int i = start;cnt < k;i++)
		if (isPrime(i)) {
			primes.push_back(i);
			cnt++;
		}
}

bool checkBatch(std::vector<int>& primes, int k, int N, std::pair<int, std::vector<int>>& result) {
	for (int i = 0;i < primes.size() - k + 1;i++) {
		int sum = 0;
		for (int j = 0;j < k;j++)
			sum += primes[i + j];
		if (sum > N && isPrime(sum)) {
			for (int j = 0;j < k;j++)
				result.second.push_back(primes[i + j]);
			result.first = sum;
			return true;
		}
	}
	return false;
}

bool compareResults(std::pair<int, std::vector<int>> res1, std::pair<int, std::vector<int>> res2) {
	if (res1.first != res2.first)
		return false;
	if (res1.second.size() != res2.second.size())
		return false;
	for (int i = 0;i < res1.second.size();i++)
		if (res1.second[i] != res2.second[i])
			return false;
	return true;
}

bool isPrime(int num) {
	if (num <= 1) return false;
	if (num <= 3) return true;
	if (num % 2 == 0 || num % 3 == 0) return false;
	for (int i = 5; i * i <= num; i += 6)
		if (num % i == 0 || num % (i + 2) == 0) return false;
	return true;
}