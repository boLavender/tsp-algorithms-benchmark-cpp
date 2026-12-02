#define _USE_MATH_DEFINES // 定義數學常數 (必須放在最上面，解決 Visual Studio 找不到 M_PI 的問題)

#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <string>
#include <limits>
#include <random> // (用於產生雜訊)
#include <ctime>  // (用於設定亂數種子)

// 如果編譯器還是找不到 M_PI，手動定義圓周率
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

// 代表城市
struct Point{
    int id;
    double x, y;
};

/// 神經元結構
struct Neuron{
    double x, y;
};

// 全域參數
int RUN_TIMES = 30;
int MAX_ITER = 3500;     // 最大迭代次數 (模擬的時間長度)

// Alpha (引力): 城市把神經元「拉過去」的力量。 
double ALPHA = 0.25;    
// Beta (彈力): 神經元之間「互相拉扯」的力量。
double BETA = 2.0;      
// Decay (冷卻/退火)
double DECAY = 0.98;    

int M_FACTOR = 3;       // 神經元數量倍率

// 初始半徑：決定橡皮筋一開始丟下去時有多大。
double INIT_RADIUS = 0.5; 

//全域變數
int N; // 城市數量
int M; // 神經元數量
vector<Point> cities;     // 城市座標(固定不動)
vector<Neuron> neurons;   /// 神經元座標(會移動)

// 亂數引擎
mt19937 rng(time(0));

// 用來輸出gif
ofstream animFile;

//數學輔助
// 計算 神經元 到 城市 的距離平方，物理運算中常常省略開根號以加速///
double distSq(Neuron p1, Point p2){
    return pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2);
}

// 讀取 point.txt 檔案
bool readInput(string filename){
    ifstream infile(filename);
    if(!infile){
        cout << "Error: Cannot open file " << filename << endl;
        return false;
    }
    cities.clear();
    int id;
    double x, y;
    while (infile >> id >> x >> y){
        cities.push_back({id, x, y});
    }
    infile.close();
    
    N = cities.size();
    M = N * M_FACTOR; // 神經元要比城市多，才能形成平滑的圓圈
    return true;
}

// == 初始化函式 ==  /////
void initNeurons(){ // 決定橡皮筋一開始長什麼樣子
    neurons.clear();
    neurons.resize(M);
    
    // 1.算出地圖的中心點 (Center of Gravity) 
    double cx = 0, cy = 0;
    for(const auto& c : cities){
        cx += c.x;
        cy += c.y;
    }
    cx /= N;
    cy /= N;

    // 2.設定微小雜訊分布 (-0.1 ~ 0.1)
    // 目的是打破對稱性，確保30Run結果不會一模一樣。 // 不會影響城市位置，只是讓橡皮筋起跑時稍微歪一點點。
    uniform_real_distribution<double> noise_dist(-0.1, 0.1);

    // 3. 排列神經元成一個圓圈
    for(int j = 0; j < M; j++){
        // 計算角度 theta (0 ~ 2*PI)
        double theta = 2.0 * M_PI * j / M;
        
        // 產生雜訊
        double noiseX = noise_dist(rng); 
        double noiseY = noise_dist(rng);

        // 公式：中心點 + 半徑偏移 + 雜訊
        /// 用 .x .y
        neurons[j].x = cx + INIT_RADIUS * cos(theta) + noiseX;
        neurons[j].y = cy + INIT_RADIUS * sin(theta) + noiseY;
    }
}

// 紀錄動畫影格 (給 Python 畫 GIF 用)
void saveAnimationFrame(int iter){
    if(!animFile.is_open()) return;
    animFile << "ITER " << iter;
    for(const auto& node : neurons){
        /// 用 .x .y
        animFile << " " << node.x << " " << node.y;
    }
    animFile << endl;
}

// 負責計算高斯分佈和引力
void computeAttraction(double K, vector<Neuron>& forces){
    
    // 每個城市(i) 都會試圖把所有神經元(j) 拉向自己
    for(int i = 0; i < N; i++){
        double sum_w = 0.0;
        vector<double> w_ij(M);
        
        // 計算權重：距離越近，拉力越強 (高斯函數)
        for(int j = 0; j < M; j++){
            double d2 = distSq(neurons[j], cities[i]);
            double val = exp(-d2 / (2 * K * K)); // 高斯分布公式
            w_ij[j] = val;
            sum_w += val;
        }
        
        // 正規化並累加拉力
        for(int j = 0; j < M; j++){
            // normalized_w 確保一個城市對所有神經元的總拉力固定，不會無限吸
            double normalized_w = w_ij[j] / (sum_w + 1e-9); 
            
            // 根據 Alpha 參數計算移動向量
            /// 用 .x .y 並累加到 forces
            forces[j].x += ALPHA * normalized_w * (cities[i].x - neurons[j].x);
            forces[j].y += ALPHA * normalized_w * (cities[i].y - neurons[j].y);
        }
    }
}

// 負責計算鄰居拉扯的彈力
void computeElasticity(double K, vector<Neuron>& forces){
    
    // 每個神經元(j) 都被它的鄰居(prev, next) 拉著，不想分開太遠
    for(int j = 0; j < M; j++){
        int prev = (j - 1 + M) % M; // 上一個鄰居 (處理邊界循環)
        int next = (j + 1) % M;     // 下一個鄰居
        
        // 根據 Beta 參數計算拉力 (向鄰居靠攏)
        /// 用 .x .y 並累加到 forces
        forces[j].x += BETA * K * (neurons[next].x + neurons[prev].x - 2 * neurons[j].x);
        forces[j].y += BETA * K * (neurons[next].y + neurons[prev].y - 2 * neurons[j].y);
    }
}

// == Elastic Net ==
double solveElasticNet(int max_iter, string animFilename){/////
    // if傳入檔名，就開啟檔案準備寫入動畫資料
    if(!animFilename.empty()){
        animFile.open(animFilename);
    }

    // 1.計算初始溫度 K (影響範圍)
    // 一開始 K 很大，每個城市都能吸引到很遠的神經元。 隨著 K 變小，只能吸引到附近的。
    double max_dist = 0;
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            // 找地圖上最遠的兩個城市距離
            double d = sqrt(pow(cities[i].x - cities[j].x, 2) + pow(cities[i].y - cities[j].y, 2));
            if(d > max_dist) max_dist = d;
        }
    }
    double K = max_dist * 0.2; // 經驗法則：初始 K 設為最大距離的 20% ////
    
    initNeurons(); // 初始化橡皮筋位置////

    // 開始迭代 (時間流動)
    for(int iter = 0; iter < max_iter; iter++){
        
        // 每 10 次迭代紀錄一次位置
        if(iter % 10 == 0 || iter == max_iter - 1){
            saveAnimationFrame(iter);
        }

        // 如果溫度太低 (K < 0.01)，代表橡皮筋已經硬化定型了，提早結束
        if(K < 0.01) break;

        /// forces 用來記錄每個神經元這一輪要移動多少 (dx, dy)
        vector<Neuron> forces(M, {0.0, 0.0});

        // 一&二 算引力 彈力
        computeAttraction(K, forces);
        computeElasticity(K, forces);

        // 三：更新位置 ---
        for(int j = 0; j < M; j++){
            ///
            neurons[j].x += forces[j].x;
            neurons[j].y += forces[j].y;
        }

        // 四：Cooling ---
        K *= DECAY; // 讓影響範圍稍微變小
    }
    
    if(animFile.is_open()) animFile.close();


    // === 路徑解碼 (Decoding) ===
    // 演算法跑完後，神經元會包住城市。我們需要找出「哪一個神經元對應哪一個城市」。
    // 方法：對每個城市，找離它最近的那個神經元。
    vector<pair<int, int>> city_neuron_map; // 存對應關係 <神經元索引, 城市索引>
    
    for(int i=0; i<N; i++){
        double min_d = 1e9;
        int best_neuron = -1;
        
        // 掃描所有神經元，找最近的
        for(int j=0; j<M; j++){
            double d = distSq(neurons[j], cities[i]);
            if(d < min_d){ 
                min_d = d; 
                best_neuron = j; 
            }
        }
        city_neuron_map.push_back({best_neuron, i}); 
    }
    
    // 根據神經元的順序 (0, 1, 2...) 來排序城市，這就是最終路徑！
    sort(city_neuron_map.begin(), city_neuron_map.end());
    
    // 計算這條路徑的總長度
    double total_dist = 0;
    for(size_t k = 0; k < city_neuron_map.size(); k++){
        int u_idx = city_neuron_map[k].second;
        int v_idx = city_neuron_map[(k + 1) % N].second; // 回到起點
        
        total_dist += sqrt(pow(cities[u_idx].x - cities[v_idx].x, 2) + 
                           pow(cities[u_idx].y - cities[v_idx].y, 2));
    }
    
    return total_dist;
}

// 取得最佳路徑的 ID
vector<int> getBestPath(){
    vector<pair<int, int>> city_neuron_map; 
    for(int i=0; i<N; i++){
        double min_d = 1e9;
        int best_neuron = -1;
        for(int j=0; j<M; j++){
            double d = distSq(neurons[j], cities[i]);
            if(d < min_d) { min_d = d; best_neuron = j; }
        }
        city_neuron_map.push_back({best_neuron, i}); 
    }
    sort(city_neuron_map.begin(), city_neuron_map.end());
    
    vector<int> path;
    for(auto p : city_neuron_map){
        path.push_back(cities[p.second].id); // 存入城市 ID
    }
    return path;
}


//主程式
int main(int argc, char* argv[]){
    string filename;
    string outputFilename = "ans_en.txt";
    string animFilename = "anim_log.txt";

    // 處理 Command Line 參數
    if(argc >= 2){
        filename = argv[1];
        
        // 產生輸出檔名 (例如 ans_dt4_en.txt)
        size_t found = filename.find("dt");
        if(found != string::npos){
            string dtName = filename.substr(found, 3);
            outputFilename = "ans_" + dtName + "_en.txt";
            animFilename = "anim_" + dtName + ".txt";
        }
        if(argc >= 3) outputFilename = argv[2];
    }else{
        cout << "Usage: " << argv[0] << " <dataset> [output] [runs] [iter] [alpha] [beta] [decay] [radius]" << endl;
        cout << "Example: " << argv[0] << " dataset/dt4/point.txt ans.txt 30 10000 1.0 0.05 0.99" << endl;
        return 0;
    }

    // 讀取參數
    if(argc >= 4) RUN_TIMES = stoi(argv[3]);
    if(argc >= 5) MAX_ITER = stoi(argv[4]);
    if(argc >= 6) ALPHA = stod(argv[5]);
    if(argc >= 7) BETA = stod(argv[6]);
    if(argc >= 8) DECAY = stod(argv[7]);
    if(argc >= 9) INIT_RADIUS = stod(argv[8]);

    // 讀取地圖資料
    if(!readInput(filename)) return 1;

    // 顯示目前的設定
    cout << "Elastic Net Configuration:" << endl;
    cout << "  File: " << filename << " (N=" << N << ", M=" << M << ")" << endl;
    cout << "  Runs: " << RUN_TIMES << ", Max Iter: " << MAX_ITER << endl;
    cout << "  Alpha: " << ALPHA << ", Beta: " << BETA << ", Decay: " << DECAY << endl;
    cout << "  Radius: " << INIT_RADIUS << (argc < 9 ? " (Default)" : " (User Defined)") << endl;
    cout << "----------------------------------------" << endl;

    // 變數統計結果
    double sum_best = 0;
    double global_best_dist = 1e9;
    vector<int> global_best_path;

    // 執行 30 次 Run
    for(int run = 0; run < RUN_TIMES; run++){
        // 只有第一次 Run 才輸出動畫檔
        string currentAnimFile = (run == 0) ? animFilename : "";
        
        double d = solveElasticNet(MAX_ITER, currentAnimFile);//
        
        sum_best += d;
        if(d < global_best_dist){
            global_best_dist = d;
            global_best_path = getBestPath();///
        }
        cout << "Run " << run + 1 << "/" << RUN_TIMES << " Dist: " << d << endl;
    }

    // 輸出最終結果到檔案
    ofstream outFile(outputFilename);
    cout << "\n---------------- Result ----------------" << endl;
    cout << "Output file: " << outputFilename << endl;
    cout << "Mean: " << fixed << setprecision(3) << sum_best / RUN_TIMES << endl;
    cout << "Best: " << global_best_dist << endl;
    
    if(outFile){
        outFile << "mean distance: " << fixed << setprecision(3) << sum_best / RUN_TIMES << endl;
        outFile << "distance: " << global_best_dist << endl;
        
        // 整理路徑順序 (讓 ID 1 在第一個)
        if(!global_best_path.empty()){
            auto it = find(global_best_path.begin(), global_best_path.end(), 1);
            if(it != global_best_path.end()){
                rotate(global_best_path.begin(), it, global_best_path.end());
            }
            for(int id : global_best_path){
                outFile << id << endl;
            }
        }
    }
    
    cout << "Saved ans to " << outputFilename << " successfully." << endl;
    cout << "Saved animation log to " << animFilename << " successfully." << endl;

    return 0;
}