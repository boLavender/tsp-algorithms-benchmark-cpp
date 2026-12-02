import matplotlib.pyplot as plt
import matplotlib.animation as animation
import sys

# 讀取城市座標
def read_points(filename):
    cities = []
    with open(filename, 'r') as f:
        for line in f:
            parts = line.split()
            if len(parts) >= 3:
                cities.append((float(parts[1]), float(parts[2])))
    return cities

# 讀取動畫紀錄檔 (C++ 輸出的)
def read_anim_log(filename):
    frames = []
    with open(filename, 'r') as f:
        for line in f:
            if line.startswith("ITER"):
                parts = line.split()
                # parts[0]=ITER, parts[1]=IterNum, parts[2:]=coords
                iter_num = int(parts[1])
                coords = []
                for i in range(2, len(parts), 2):
                    coords.append((float(parts[i]), float(parts[i+1])))
                frames.append((iter_num, coords))
    return frames

# 主程式
if len(sys.argv) < 3:
    print("Usage: python make_gif.py <point.txt> <anim_log.txt> [output.gif]")
    sys.exit(1)

point_file = sys.argv[1]
anim_file = sys.argv[2]
output_file = sys.argv[3] if len(sys.argv) > 3 else "result.gif"

cities = read_points(point_file)
frames = read_anim_log(anim_file)

if not frames:
    print("Error: No animation frames found.")
    sys.exit(1)

# 設定繪圖
fig, ax = plt.subplots(figsize=(8, 8))
city_x = [c[0] for c in cities]
city_y = [c[1] for c in cities]

def update(frame_idx):
    ax.clear()
    iter_num, neurons = frames[frame_idx]
    
    # 畫城市
    ax.scatter(city_x, city_y, c='red', marker='o', s=30, label='Cities')
    
    # 畫神經元連線 (橡皮筋)
    nx = [n[0] for n in neurons]
    ny = [n[1] for n in neurons]
    # 連回起點
    nx.append(nx[0])
    ny.append(ny[0])
    
    ax.plot(nx, ny, c='blue', alpha=0.7, linewidth=1, label='Elastic Net')
    ax.scatter(nx[:-1], ny[:-1], c='blue', s=5, alpha=0.5)
    
    ax.set_title(f"Elastic Net Iteration: {iter_num}")
    ax.legend()
    return ax,

print(f"Generating GIF with {len(frames)} frames...")
ani = animation.FuncAnimation(fig, update, frames=len(frames), interval=100)
ani.save(output_file, writer='pillow')
print(f"Saved to {output_file}")
