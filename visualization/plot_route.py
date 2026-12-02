import matplotlib.pyplot as plt
import sys
import os

def read_point(filename):
    coords = {}
    with open(filename, 'r') as f:
        for line in f:
            parts = line.split()
            if len(parts) >= 3:
                try:
                    pid = int(parts[0])
                    x = float(parts[1])
                    y = float(parts[2])
                    coords[pid] = (x, y)
                except ValueError:
                    continue
    return coords

def read_ans(filename):
    path = []
    with open(filename, 'r') as f:
        lines = f.readlines()
        for line in lines:
            line = line.strip()
            # 只讀取純數字的行 (自動跳過 "mean distance" 等文字)
            if line.isdigit():
                path.append(int(line))
    return path

def main():
    if len(sys.argv) < 4:
        print("Usage: python plot_route.py <point_file> <ans_file> <output_image>")
        sys.exit(1)

    point_file = sys.argv[1]
    ans_file = sys.argv[2]
    output_file = sys.argv[3]

    if not os.path.exists(point_file) or not os.path.exists(ans_file):
        print("Error: File not found.")
        sys.exit(1)

    coords = read_point(point_file)
    path = read_ans(ans_file)

    if not path:
        print(f"Error: No path found in '{ans_file}'.")
        sys.exit(1)

    # 準備繪圖數據
    x_vals = []
    y_vals = []
    
    for pid in path:
        if pid in coords:
            x_vals.append(coords[pid][0])
            y_vals.append(coords[pid][1])

    # 確保封閉迴圈 (連回起點)
    if path[0] != path[-1]:
        x_vals.append(x_vals[0])
        y_vals.append(y_vals[0])

    # --- 畫圖 ---
    plt.figure(figsize=(8, 8))
    
    # 畫線 (路徑)
    plt.plot(x_vals, y_vals, 'b-', linewidth=1.5, label='Route')
    
    # 畫點 (城市) - 紅點
    for pid, (x, y) in coords.items():
        plt.plot(x, y, 'ro', markersize=6)
        # 如果點比較少 (例如 < 100)，標出 ID
        if len(coords) < 100:
            plt.text(x, y, str(pid), fontsize=9, ha='right', va='bottom')


    plt.title(f"TSP Route Visualization\n({os.path.basename(ans_file)})")
    plt.xlabel("X Coordinate")
    plt.ylabel("Y Coordinate")
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.6)
    
    plt.savefig(output_file, dpi=150)
    print(f"Successfully saved plot to {output_file}")

if __name__ == "__main__":
    main()
