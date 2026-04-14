import matplotlib.pyplot as plt
import numpy as np

N=[10**i for i in range(1,10)]
k=[3,15,99]
speedup=np.array([[1.67,1.49,1.12,1.91,2.01,10.27,36.99,84.37,104.02],
         [1.44,1.45,1.47,1.53,1.87,10.22,34.05,107.84,137.14],
         [1.27,1.37,1.34,1.18,1.51,6,43.59,78.29,171.67],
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
