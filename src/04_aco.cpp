#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <iomanip>   // (setprecision)
#include <algorithm> // (find, rotate, reverse)
#include <random>    // 亂數產生器 (mt19937)
#include <limits>
#include <ctime>     // (設定亂數種子)
#include <string>

using namespace std;

// 定義城市的座標 
struct Point{
    int id;
    double x, y;
};

// 定義一隻螞蟻的狀態
struct Ant{
    vector<int> tour;      // 路徑順序
    vector<bool> visited;  // 城市拜訪狀態
    double tour_length;    // 路徑的總長度
};

// --- 全域參數 ---
int RUN_TIMES = 30;
long long MAX_EVALUATIONS = 0; // 評估次數上限 (10000 * N)
int POPULATION_SIZE = 10;      // 螞蟻數量

double ALPHA = 1.0;  // 費洛蒙重要性 (Alpha)
double BETA = 2.0;   // 啟發式因子重要性 (Beta)
double RHO = 0.5;    // 費洛蒙揮發率 (Evaporation Rate)
double Q = 100.0;    // 費洛蒙常數 // 螞蟻留下的費洛蒙量 = Q / 路徑長度。


int N; // 城市總數
vector<Point> cities;

// 矩陣資料
vector<vector<double>> distMatrix;       // 距離矩陣
vector<vector<double>> pheromoneMatrix;  // 費洛蒙矩陣：記錄路徑上的費洛蒙濃度
vector<vector<double>> heuristicMatrix;  // 啟發式矩陣：預存 (1/距離)^Beta

// 亂數引擎
// mt19937 是 Mersenne Twister 演算法，比傳統 rand() 隨機性更好、週期更長。 // time(0) 是種子，確保每次執行程式時，亂數序列都不一樣。
mt19937 rng(time(0)); 


// --- 基礎工具函式 ---
// 歐幾里得距離
double calculateDistance(Point p1, Point p2){
    return sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2));
}

// 讀取point檔案
bool readInput(string filename){
    ifstream infile(filename);
    if(!infile){
        cout << "Error: Cannot open file " << filename << endl;
        return false;
    }
    cities.clear();
    int id;
    double x, y;
    // 檔案格式：ID X Y
    while(infile >> id >> x >> y){
        cities.push_back({id, x, y});
    }
    infile.close();

    N = cities.size(); //城市總數
    return true;
}

// 建立&預先計算矩陣
void buildMatrices(){
    // 初始化二維陣列大小: N x N
    distMatrix.assign(N, vector<double>(N));
    heuristicMatrix.assign(N, vector<double>(N));
    pheromoneMatrix.assign(N, vector<double>(N, 1.0)); // 費洛蒙也要在這裡分配記憶體
    
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            if(i == j){
                distMatrix[i][j] = 0;
                heuristicMatrix[i][j] = 0;
            }else{
                // 計算城市間距離
                distMatrix[i][j] = calculateDistance(cities[i], cities[j]);
                
                // 計算 (1/距離)^Beta  //pow
                heuristicMatrix[i][j] = pow(1.0 / distMatrix[i][j], BETA);
            }
        }
    }
}

// 初始化費洛蒙 (Reset) // 每 Run 皆須重置
void initPheromones(){
    for(int i=0; i<N; i++){
        fill(pheromoneMatrix[i].begin(), pheromoneMatrix[i].end(), 1.0); // 設為1.0 (!=0，代公式有問題)
    }
}

/// 計算從 current 到所有鄰居的移動機率，並回傳總機率 sum_prob
double computeTransitionProbs(int current, const vector<bool>& visited, vector<double>& probs){
    double sum_prob = 0.0;
    
    // 如果 Alpha 是 1.0 (預設值)，不需要呼叫 pow(tau, 1.0)，直接用 tau 比較快。
    bool isAlphaOne = (abs(ALPHA - 1.0) < 1e-9); // 浮點數的運算可能有極小的誤差

    for(int next = 0; next < N; next++){
        if(!visited[next]){ // 只看沒去過的城市
            double tau = pheromoneMatrix[current][next]; // 費洛蒙濃度
            double eta_pow_beta = heuristicMatrix[current][next]; // 取用算好的啟發值
            
            double p; 
            // 機率公式 P = (費洛蒙^Alpha) * (距離倒數^Beta)
            if(isAlphaOne) p = tau * eta_pow_beta;
            else           p = pow(tau, ALPHA) * eta_pow_beta;
            
            probs[next] = p;
            sum_prob += p;
        } else {
            probs[next] = 0.0;
        }
    }
    return sum_prob;
}

/// 輪盤賭選擇 根據機率陣列選擇下一個城市
int rouletteSelection(const vector<double>& probs, double sum_prob, const vector<bool>& visited){
    if(sum_prob == 0.0){
         // 如果所有機率都是 0，隨機選一個沒去過的
        for(int i = 0; i < N; i++){
            if(!visited[i]) return i;
        }
        return -1; // Should not happen
    }

    // 產生一個 0 到 sum_prob 之間的隨機數 r
    uniform_real_distribution<double> real_dist(0.0, sum_prob);
    double r = real_dist(rng);
    
    // 累加機率，看 r 落在哪個區間
    double current_sum = 0.0;
    for(int i = 0; i < N; i++){
        if(!visited[i]){
            current_sum += probs[i];
            if(r <= current_sum){ // 找到！
                return i;
            }
        }
    }
    
    // 如果跑完迴圈還沒選到 (浮點數誤差)，選最後一個沒去過的
    for(int i = N - 1; i >= 0; i--){
        if(!visited[i]) return i;
    }
    return -1;
}

/// 建構螞蟻路徑 
void constructAntPath(Ant &ant){
    // 重置該隻螞蟻的狀態
    ant.tour.clear();
    ant.visited.assign(N, false); // 全部標記為未訪問
    ant.tour_length = 0.0;

    // 隨機選擇一個城市當起點
    uniform_int_distribution<int> dist(0, N - 1); // 要一個整數，範圍是從 0 到 N-1（均勻分佈）
    int start_node = dist(rng);
    
    // 記錄起點
    ant.tour.push_back(start_node);
    ant.visited[start_node] = true;
    int current_node = start_node;

    // 用來重複使用的機率陣列
    vector<double> probs(N); 

    // 開始走訪剩下的 N-1 個城市
    for(int step = 1; step < N; step++){
        // 1 計算機率
        double sum_prob = computeTransitionProbs(current_node, ant.visited, probs);

        // 2 輪盤選擇
        int next_node = rouletteSelection(probs, sum_prob, ant.visited);
        
        // 3 移動螞蟻
        ant.visited[next_node] = true;
        ant.tour.push_back(next_node);
        ant.tour_length += distMatrix[current_node][next_node]; // 累加距離
        current_node = next_node;
    }
    
    // 最後：從終點回到起點，形成一個迴圈
    ant.tour_length += distMatrix[current_node][start_node];
}

/// 費洛蒙揮發
void evaporatePheromones(){
    /// 揮發(Evaporation)    // 讓所有路徑上的費洛蒙變淡，防止演算法過早收斂，而卡在局部最佳解。
    // 公式：新費洛蒙 = 舊費洛蒙 * (1-揮發率)
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            pheromoneMatrix[i][j] *= (1.0 - RHO);
        }
    }
}

/// 費洛蒙沉積
void depositPheromones(const vector<Ant> &colony){
    /// 沉積(Deposition)    // 路徑越短，Q/length變大，留下的費洛蒙越多。
    for(const Ant &ant : colony){  ////
        double delta = Q / ant.tour_length; // 費洛蒙增量
        
        for(int k = 0; k < ant.tour.size(); k++){
            int u = ant.tour[k];
            int v = ant.tour[(k + 1) % N]; // 取模運算處理「最後一點連回起點」
            
            // 雙向更新 (因為是無向圖，A到B 和 B到A 是一樣的) ////
            pheromoneMatrix[u][v] += delta;
            pheromoneMatrix[v][u] += delta;
        }
    }
}

/// ACO 主流程
void solveACO(int run, double &run_best_length, vector<int> &run_best_tour){
    initPheromones(); // 每個 Run 都要重置費洛蒙

    run_best_length = numeric_limits<double>::max(); 
    long long eval_count = 0;

    /// 直到評估次數用完
    while(eval_count < MAX_EVALUATIONS){
        vector<Ant> colony(POPULATION_SIZE); // 存放一群螞蟻

        // 讓多隻螞蟻(Population) 分別去找路
        for(int k = 0; k < POPULATION_SIZE; k++){
            if(eval_count >= MAX_EVALUATIONS) break; // 超過次數就停
            
            constructAntPath(colony[k]); // 呼叫建構路徑函式
            eval_count++;

            // 檢查這隻螞蟻有無更好的路
            if(colony[k].tour_length < run_best_length){
                run_best_length = colony[k].tour_length;
                run_best_tour = colony[k].tour; ///
            }
        }
        
        // 所有螞蟻走完後，更新費洛蒙 (揮發+沉積)
        evaporatePheromones();
        depositPheromones(colony);
    }
}

// 輸出與存檔
void saveResult(string outFilename, double meanDist, double bestDist, vector<int> bestPath){
    ofstream outFile(outFilename);
    if(!outFile){
        cout << "Warning: Could not create output file " << outFilename << endl;
    }

    // 調整路徑順序 
    if(!bestPath.empty()){
        // 找 ID 1
        auto it = find(bestPath.begin(), bestPath.end(), 0); 
        if(it != bestPath.end()){
            rotate(bestPath.begin(), it, bestPath.end());
        }
        
        // 輸出的順序 :看第二個點的 ID 是不是比最後一個點大。
        if(bestPath.size() > 2 && cities[bestPath[1]].id > cities[bestPath.back()].id){
             reverse(bestPath.begin() + 1, bestPath.end());
        }
    }

    // 螢幕輸出
    cout << "\n---------------- Result ----------------" << endl;
    cout << "Output file: " << outFilename << endl;
    cout << "mean distance: " << fixed << setprecision(3) << meanDist << endl;
    cout << "distance: " << bestDist << endl;
    cout << "Best path ID sequence (First few):" << endl;
    for(size_t i = 0; i < min((size_t)10, bestPath.size()); i++){ // 只印前10個//
        cout << cities[bestPath[i]].id << " ";
    }
    cout << "..." << endl;

    // 檔案輸出
    if(outFile){
        outFile << "mean distance: " << fixed << setprecision(3) << meanDist << endl;
        outFile << "distance: " << bestDist << endl;
        for(int idx : bestPath){
            outFile << cities[idx].id << endl;
        }
        outFile.close();
        cout << "Saved to " << outFilename << " successfully." << endl;
    }
}


//主程式
int main(int argc, char* argv[]){
    string filename;
    string outputFilename = "ans_aco.txt";

    // 1處理 Command Line 參數  // 格式: ./tsp_aco <dataset> <output> <runs> <evals> <pop> <alpha> <beta> <rho> <Q>
    if(argc >= 2){
        filename = argv[1];
        if(argc >= 3){
            outputFilename = argv[2];
        }else{
            // 自動產生檔名
            size_t found = filename.find("dt");
            if(found != string::npos){
                string dtName = filename.substr(found, 3);
                outputFilename = "ans_" + dtName + "_aco.txt";
            }
        }
    }else{
        // 使用者沒輸入參數
        cout << "Usage: " << argv[0] << " <dataset> [output] [runs] [evals] [pop] [alpha] [beta] [rho] [Q]" << endl;
        cout << "Enter file path: ";
        cin >> filename;
    }

    // 讀取參數
    if(argc >= 4) RUN_TIMES = stoi(argv[3]);
    if(argc >= 5) MAX_EVALUATIONS = stoll(argv[4]);
    if(argc >= 6) POPULATION_SIZE = stoi(argv[5]);
    if(argc >= 7) ALPHA = stod(argv[6]);
    if(argc >= 8) BETA = stod(argv[7]);
    if(argc >= 9) RHO = stod(argv[8]);
    if(argc >= 10) Q = stod(argv[9]);

    // 2讀取資料
    if(!readInput(filename)) return 1;

    // 預設評估次數
    if(MAX_EVALUATIONS == 0){
        MAX_EVALUATIONS = (long long)10000 * N;
    }

    // 3建立並預算矩陣
    buildMatrices();

    // 顯示目前的設定
    cout << "ACO Configuration (Optimized):" << endl;
    cout << "  File: " << filename << " (N=" << N << ")" << endl;
    cout << "  Runs: " << RUN_TIMES << endl;
    cout << "  Max Evals per Run: " << MAX_EVALUATIONS << endl;
    cout << "  Pop: " << POPULATION_SIZE << ", A: " << ALPHA << ", B: " << BETA << ", R: " << RHO << ", Q: " << Q << endl;
    cout << "----------------------------------------" << endl;

    // 用來統計 30 次 Run 的結果
    double sum_best_lengths = 0.0;
    double global_best_length = numeric_limits<double>::max();
    vector<int> global_best_tour;

    // 4開始執行
    for(int run = 0; run < RUN_TIMES; run++){//重複 RUN_TIMES 次
        
        double run_best_length;
        vector<int> run_best_tour;
        
        /// 呼叫封裝好的主邏輯
        solveACO(run, run_best_length, run_best_tour);

        // 統計這次 Run 的結果
        sum_best_lengths += run_best_length;
        
        // 和歷史最佳紀錄比較
        if(run_best_length < global_best_length){
            global_best_length = run_best_length;
            global_best_tour = run_best_tour;
        }
        
        // 顯示進度
        cout << "Run " << run + 1 << "/" << RUN_TIMES << " completed. Best: " << run_best_length << endl;
    }

    // 5輸出最終結果
    saveResult(outputFilename, sum_best_lengths / RUN_TIMES, global_best_length, global_best_tour);
                                // meanDist
    return 0;
}