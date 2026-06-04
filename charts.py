import matplotlib.pyplot as plt
import numpy as np

threads = [1, 2, 4, 7, 8, 16, 20, 40]

speedup_20000 = [
    1,
    1.8968,
    3.7094,
    5.5155,
    6.1573,
    9.5792,
    10.7340,
    9.9341,
]
speedup_40000 = [
    1.0,
    2.8388,
    5.7852,
    9.4204,
    9.6942,
    12.6563,
    15.3718,
    14.6075,
]

plt.figure(figsize=(8, 6))

p_linear = np.array(threads)
plt.plot(p_linear, p_linear, "k--", label="Linear (S_p = p)")

plt.plot(threads, speedup_20000, "o-", color="green", label="M=N=20000")
plt.plot(threads, speedup_40000, "s-", color="blue", label="M=N=40000")

plt.xlabel("Количество потоков p")
plt.ylabel("Ускорение S_p")
plt.title("Масштабируемость умножения матрицы на вектор")
plt.grid(True, linestyle=":", alpha=0.7)

plt.xlim(0, 42)
plt.ylim(0, 30)

plt.xticks(np.arange(0, 42, 2))
plt.yticks(np.arange(0, 30, 1))

plt.legend()

plt.savefig("speedup_plot.pdf", format="pdf", bbox_inches="tight")
plt.show()
