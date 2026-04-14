import matplotlib.pyplot as plt
import numpy as np

N=[10**i for i in range(1,10)]
k=[3,15,99]
speedup=np.array([[0.0001,0.1,0.11,0.36,2.06,3.35,3.61,3.72,3.8],
         [0.14,0.18,0.13,0.16,1.83,2.08,3.59,3.64,3.5],
         [0.17,0.24,0.19,0.35,0.36,1.79,3.81,3.61,3.49]
         ])

for d in speedup:
    plt.semilogx(N,d)
plt.legend(k)
plt.xlabel("N")
plt.ylabel("Ускорение")
plt.grid()
plt.show()

speedupT=speedup.transpose()
for d in speedupT:
    plt.semilogx(k,d)
plt.legend(N)
plt.xlabel("k")
plt.ylabel("Ускорение")
plt.grid()
plt.show()
