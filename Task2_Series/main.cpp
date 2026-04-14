#include <iostream>
#include <vector>
#include <deque>
/*
48.     
Найти наименьшее простое число, большее заданного N,
которое является суммой заданного количества k 
последовательно возрастающих простых чисел
*/

bool isPrime(int num) {
	for (int i = 2;i < num/2;i++)
		if (num % i == 0)
			return false;
	return true;
}

bool isPrimesSum(int N,int k, std::deque<int> &hist) {
	for(int i=2;i<N;i++)
		if (isPrime(i)) {
			hist.push_back(i);
			if (hist.size() > k)
				hist.pop_front();
			int sum = 0;
			if(hist.size()==k)
				for (int j = 0;j < k;j++)
					sum += hist[j];
			if (sum == N)
				return true;
		}
	return false;
}

int main() {
	int k = 2;
	int N = 0;
	std::cout << "N:";
	std::cin >> N;
	N++;
	std::cout << "k:";
	std::cin >> k;
	while (true) {
		if (isPrime(N)) {
			std::deque<int> hist;
			if (isPrimesSum(N, k, hist)) {
				for (int j = 0;j < k;j++)
					std::cout << hist[j] << "+";
				std::cout << "=" << N << std::endl;
				break;
			}
		}
		N += 2;
	}
}