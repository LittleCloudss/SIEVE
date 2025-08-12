# 读取 workload2.txt 文件并计算统计数据，然后绘制并保存为 track.png
import matplotlib.pyplot as plt
import numpy as np

params = {
    "axes.labelsize": 24,
    "axes.titlesize": 24,
    "font.size": 24,
    "xtick.labelsize": 24,
    "ytick.labelsize": 24,
    "lines.linewidth": 2,
    "legend.fontsize": 24,
    "legend.handlelength": 2,
    "legend.borderaxespad": 0.2,
    "figure.figsize": [12, 8],
}
plt.rcParams.update(params)

# 文件路径
file_path = 'workload1.txt'

# 初始化数据列表
blocknums = []



# 读取文件数据
with open(file_path, 'r') as file:
    for line in file:
        parts = line.strip().split()
        if len(parts) >= 2:  # 确保至少有两列数据
            blocknums.append(int(parts[1]))  # 第二列是 blocknum

# 转换为 NumPy 数组
blocknums = np.array(blocknums)

# 分桶（binning），定义桶的数量
bins = 5000  # 将 blocknum 分成 50 个区间
hist, bin_edges = np.histogram(blocknums, bins=bins)

# 获取每个区间的中心点
bin_centers = (bin_edges[:-1] + bin_edges[1:]) / 2

# 绘制柱状图
# plt.figure(figsize=(12, 6))
plt.bar(bin_centers, hist, width=(bin_edges[1] - bin_edges[0]), color='blue', alpha=0.7)
plt.title("Workload1 Object Access Frequency(Binned)")
plt.xlabel("Object Number")
plt.ylabel("Access Count")
plt.grid(True)

# 保存结果到 track.png
output_path = "track1.pdf"
plt.savefig(output_path)
plt.close()
