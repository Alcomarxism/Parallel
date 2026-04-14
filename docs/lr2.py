import matplotlib.pyplot as plt
import numpy as np

N=[10**i for i in range(1,10)]
k=[3,15,99]
speedup=np.array([[0.05,0.06,0.05,0.18,0.92,2.75,3.5,3.77,4.07],
         [0.08,0.06,0.06,0.07,0.34,1.66,3.11,3.47,3.63],
         [0.09,0.16,0.09,0.1,0.12,0.41,2.27,3.32,3.61],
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
