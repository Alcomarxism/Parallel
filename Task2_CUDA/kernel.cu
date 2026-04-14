#include <iostream>
#include <vector>
#include <chrono>
#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include <thrust/device_vector.h>

#define BATCH_SIZE 65536
#define SHARED_MEM_SIZE 2048
#define BLOCK_SIZE 256
#define BATCH_OVERLAP 4096
#define BASE_PRIMES_LIMIT (int)sqrt(INT_MAX) + 1

void findBasePrimes(std::vector<int>& basePrimes) {
	std::vector<bool> basePrimesMarks(BASE_PRIMES_LIMIT, true);
	basePrimesMarks[0] = basePrimesMarks[1] = false;
	for (int p = 2; p * p < BASE_PRIMES_LIMIT; p++) {
		if (basePrimesMarks[p]) {
			for (int i = p * p; i < BASE_PRIMES_LIMIT; i += p)
				basePrimesMarks[i] = false;
		}
	}
	for (int i = 0;i < basePrimesMarks.size();i++)
		if (basePrimesMarks[i])
			basePrimes.push_back(i);
}

bool isPrimeCPU(std::vector<int>& basePrimes,int num) {
	for (int p : basePrimes) {
		if (p * p > num) 
			break;
		if (num % p == 0)
			return false;
	}
	return true;
}

__device__ bool isPrimeGPU(const int* __restrict__ basePrimes,int basePrimesSize,int num) {
	for (int i = 0;i < basePrimesSize;i++) {
		int p = basePrimes[i];
		if (p * p > num)
			break;
		if (num % p == 0) 
			return false;
	}
	return true;
}

bool checkAndSaveResult(std::vector<int>& basePrimes, int sum, int histIdx, int k, std::pair<int, std::vector<int>>& result) {
	if (sum < INT_MAX) {
		int cnt = 0;
		result.second.resize(k);
		result.first = sum;
		for (int i = histIdx;cnt < k;i++)
			if (isPrimeCPU(basePrimes, i)) {
				result.second[cnt] = i;
				cnt++;
			}
		return true;
	}
	return false;
}


void primesMarkerCPU(std::vector<int>& basePrimes, std::vector<bool>& primesMarks, int start,int batchSize) {
	primesMarks.assign(BATCH_SIZE, true);
	if (start == 0)
		primesMarks[0] = primesMarks[1] = false;
	for (int p : basePrimes) {
		if (p * p >= start+ batchSize) break;
		int firstMultiple = (start + p - 1) / p * p;
		if (firstMultiple < p * p)
			firstMultiple = p * p;
		for (int j = firstMultiple; j < start+ batchSize; j += p) {
			primesMarks[j - start] = false;
		}
	}
}

__global__ void primesMarkerGPU(const int* __restrict__ basePrimes, int basePrimesSize, bool* primesMarks, int start) {
	__shared__ bool s_marks[SHARED_MEM_SIZE];
	int blockStart = start + blockIdx.x * SHARED_MEM_SIZE;
	for (int i = threadIdx.x; i < SHARED_MEM_SIZE; i += blockDim.x) {
		s_marks[i] = true;
	}
	if (blockStart == 0)
		s_marks[0] = s_marks[1] = false;
	__syncthreads();
	for (int i = threadIdx.x; i < basePrimesSize; i += blockDim.x) {
		int p = basePrimes[i];
		if (p * p >= (blockStart + SHARED_MEM_SIZE)) break;
		int firstMultiple = (blockStart + p - 1) / p * p;
		if (firstMultiple < p * p)
			firstMultiple = p * p;
		for (int j = firstMultiple; j < blockStart + SHARED_MEM_SIZE; j += p) {
			s_marks[j - blockStart] = false;
		}
	}
	__syncthreads();
	for (int i = threadIdx.x; i < SHARED_MEM_SIZE; i += blockDim.x) {
		primesMarks[blockIdx.x * SHARED_MEM_SIZE + i] = s_marks[i];
	}
}
void checkBatchCPU(std::vector<int>& basePrimes, std::vector<bool>& primesMarks,int start,int batchSize, int k, int N,int& histIdx,int &res) {
	for (int i = 0;i < batchSize;i++) {
		if (!primesMarks[i])
			continue;
		int sum = i+start;
		int cnt = 1;
		for (int j = i + 1;j < batchSize && cnt < k;j++)
			if (primesMarks[j]) {
				sum += (start + j);
				cnt++;
			}
		if (cnt==k && sum > N && isPrimeCPU(basePrimes,sum)) {
			res = sum<res?sum:res;
			histIdx =i+start<histIdx?i+start:histIdx;
			break;
		}
	}
}

__global__ void checkBatchGPU(const int* __restrict__ basePrimes, int basePrimesSize, bool* primesMarks, int start, int batchSize, int k, int N, int* histIdx, int* res) {
	int idx = blockIdx.x * blockDim.x + threadIdx.x;
	if (idx >= batchSize || !primesMarks[idx])
		return;
	int sum = idx + start;
	int cnt = 1;
	for (int i = idx + 1;i < batchSize && cnt < k;i++)
		if (primesMarks[i]) {
			sum += (start + i);
			cnt++;
		}
	if (cnt == k && sum > N && isPrimeGPU(basePrimes, basePrimesSize, sum)) {
		atomicMin(histIdx, start + idx);
		atomicMin(res, sum);
	}
}


std::pair<int, std::vector<int>> findCPU(int N, int k) {
	std::pair<int, std::vector<int>> result;
	int sum = INT_MAX;
	int histIdx = INT_MAX;

	std::vector<int> basePrimes;
	findBasePrimes(basePrimes);
	int checkedEnd = 0;
	std::vector<bool> primesMarks(BATCH_SIZE);
	while (true) {
		primesMarkerCPU(basePrimes, primesMarks,checkedEnd,BATCH_SIZE);
		checkBatchCPU(basePrimes, primesMarks, checkedEnd,BATCH_SIZE, k, N, histIdx, sum);
		if(checkAndSaveResult(basePrimes,sum,histIdx,k,result))
			break;
		checkedEnd += BATCH_SIZE - BATCH_OVERLAP;
	}
	return result;
}


std::pair<int, std::vector<int>> findGPU(int N, int k) {
	std::pair<int, std::vector<int>> resultCPU;
	int sumCPU = INT_MAX;
	int hitstIdxCPU = INT_MAX;
	int* sumGPU;
	int* hitstIdxGPU;
	cudaMalloc(&sumGPU, sizeof(int));
	cudaMalloc(&hitstIdxGPU, sizeof(int));
	cudaMemcpy(sumGPU, &sumCPU, sizeof(int), cudaMemcpyHostToDevice);
	cudaMemcpy(hitstIdxGPU, &hitstIdxCPU, sizeof(int), cudaMemcpyHostToDevice);

	std::vector<int> basePrimesCPU;
	findBasePrimes(basePrimesCPU);
	thrust::device_vector<int> basePrimesGPU(basePrimesCPU.size());
	thrust::copy(basePrimesCPU.begin() , basePrimesCPU.end(), basePrimesGPU.begin());
	int checkedEnd = 0;		
	thrust::device_vector<bool> primesMarksGPU(BATCH_SIZE);
	int* basePrimesRawPointer = thrust::raw_pointer_cast(basePrimesGPU.data());
	bool* primesMarksRawPointer = thrust::raw_pointer_cast(primesMarksGPU.data());
	while (true) {
		primesMarkerGPU << <(BATCH_SIZE + SHARED_MEM_SIZE - 1) / SHARED_MEM_SIZE, BLOCK_SIZE >> > (basePrimesRawPointer, basePrimesGPU.size(),primesMarksRawPointer, checkedEnd);
		checkBatchGPU << < (BATCH_SIZE + BLOCK_SIZE - 1) / BLOCK_SIZE, BLOCK_SIZE >> > (basePrimesRawPointer, basePrimesGPU.size(), primesMarksRawPointer, checkedEnd, BATCH_SIZE, k, N, hitstIdxGPU, sumGPU);
		cudaMemcpy(&sumCPU, sumGPU, sizeof(int), cudaMemcpyDeviceToHost);
		cudaMemcpy(&hitstIdxCPU, hitstIdxGPU, sizeof(int), cudaMemcpyDeviceToHost);
		if (checkAndSaveResult(basePrimesCPU, sumCPU, hitstIdxCPU,k, resultCPU))
			break;
		checkedEnd += BATCH_SIZE - BATCH_OVERLAP;
	}
	cudaFree(sumGPU); 
	cudaFree(hitstIdxGPU);
	return resultCPU;
}


bool compareResults(std::pair<int, std::vector<int>> res1, std::pair<int, std::vector<int>> res2);

int main()
{
	cudaSetDevice(0);
	int k;
	int N;
	std::cout << "N:";
	std::cin >> N;
	std::cout << "k:";
	std::cin >> k;

	std::chrono::time_point<std::chrono::high_resolution_clock> startCPU = std::chrono::high_resolution_clock::now();
	std::pair<int, std::vector<int>> resCPU = findCPU(N, k);
	std::chrono::time_point<std::chrono::high_resolution_clock> endCPU = std::chrono::high_resolution_clock::now();

	std::cout << "CPU result: ";
	for (int j = 0;j < resCPU.second.size() - 1;j++)
		std::cout << resCPU.second[j] << "+";
	std::cout << resCPU.second[resCPU.second.size() - 1] << "=" << resCPU.first << std::endl;
	std::chrono::duration<double> seriesTime = endCPU - startCPU;
	std::cout << "CPU work time: " << seriesTime.count() << " s" << std::endl;
	std::cout << std::endl;

	std::chrono::time_point<std::chrono::high_resolution_clock> startGPU = std::chrono::high_resolution_clock::now();
	std::pair<int, std::vector<int>> resGPU = findGPU(N, k);
	std::chrono::time_point<std::chrono::high_resolution_clock> endGPU = std::chrono::high_resolution_clock::now();

	std::cout << "GPU result: ";
	for (int j = 0;j < resGPU.second.size() - 1;j++)
		std::cout << resGPU.second[j] << "+";
	std::cout << resGPU.second[resGPU.second.size() - 1] << "=" << resGPU.first << std::endl;
	std::chrono::duration<double> parallelTime = endGPU - startGPU;
	std::cout << "GPU work time: " << parallelTime.count() << " s" << std::endl;
	std::cout << std::endl;

	if (compareResults(resCPU, resGPU))
		std::cout << "Compare results: OK" << std::endl;
	else
		std::cout << "Compare results: wrong" << std::endl;

	std::cout << "Speedup: " << seriesTime.count() / parallelTime.count();
	cudaDeviceReset();
	return 0;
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
