#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <limits>
#include <string>

using namespace std;

// 存城市座標
struct Point{
    int id;
    double x, y;
};

// 全域變數，方便 DP 存取
int N; // 城市數量
vector<Point> cities;
vector<vector<double>> distMatrix; // 距離矩陣
double dp[1 << 16][16]; // DP 表格   //把二進位的1 向左推16格(2^16)，預留了2^16種狀態(State) //dp[狀態mask][最後停留的城市]
int parent[1 << 16][16]; // 記錄路徑：parent[mask][curr] = prev_city

const double INF = 1e9; //// 無限大

// 計算兩點之間的距離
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
    //格式: ID X Y
    while(infile >> id >> x >> y){
        cities.push_back({id, x, y});
    }
    infile.close();

    N = cities.size();//city數
    return true;
}

// 建立距離矩陣
void buildDistanceMatrix(){
    distMatrix.assign(N, vector<double>(N)); ////動態建立二維陣列，有 N 列(Rows),每一列都要放長度為N的小數陣列
    for(int i = 0; i < N; i++){
        for(int j = 0; j < N; j++){
            distMatrix[i][j] = calculateDistance(cities[i], cities[j]);
        }
    }
}

// DP
void solveDP(){
    int max_mask = (1 << N); //將1推N位

    // 初始化 DP 表格
    for(int mask = 0; mask < max_mask; mask++){ //讓mask跑完所有可能的組合
        for(int i = 0; i < N; i++){
            dp[mask][i] = INF;
        }
    }

    // 設定起點
    dp[1][0] = 0;

    // 開始填表
    for(int mask = 1; mask < max_mask; mask++){
        for(int u = 0; u < N; u++){ // u 是「上一步所在的城市」
            if(!((mask >> u) & 1)) continue; //如果 mask 裡沒有 u(對應0)，代表沒去過 u，不合法，跳過
            if(dp[mask][u] == INF) continue;

            for(int v = 0; v < N; v++){ // v 是「下一步要去的城市」
                if((mask >> v) & 1) continue; // v 已經去過

                int new_mask = mask | (1 << v); //原本的 mask + 把 v 標記為去過 (1)
                double new_dist = dp[mask][u] + distMatrix[u][v]; //目前走到 u 的最短距離 + (u 到 v 的距離)
                
                if(new_dist < dp[new_mask][v]){ //找到更短路徑
                    dp[new_mask][v] = new_dist;
                    parent[new_mask][v] = u; // 紀錄是從 u 走到 v
                }
            }
        }
    }
}

// 輸出 接收一個檔名作為參數，同時輸出到螢幕與檔案
void printSolution(string outputFilename){
    double min_dist = INF;
    int last_city = -1;
    int full_mask = (1 << N) - 1; //所有城市都去過，ex.11111   (N 個 1

    // 找回起點的最短距離 檢查所有可能的最後一站i 找總和小的
    for(int i = 1; i < N; i++){
        double current_dist = dp[full_mask][i] + distMatrix[i][0];//距離=(走完所有城市停在 i 的距離) + (從 i 回到起點 0 的距離)
        if(current_dist < min_dist){
            min_dist = current_dist;
            last_city = i;
        }
    }

    // 回溯路徑
    vector<int> path;
    int curr = last_city;
    int curr_mask = full_mask;

    // 從終點倒推回起點
    while(curr != 0){
        path.push_back(cities[curr].id); 
        int temp = curr;
        curr = parent[curr_mask][curr]; 
        curr_mask = curr_mask ^ (1 << temp); // 把 curr(temp) 從狀態中移除 (標記回未訪問) XOR，來回到上一步的狀態
    }
    path.push_back(cities[0].id); // 加入起點

    // 反轉路徑
    reverse(path.begin(), path.end()); ///

    // 修正順序
    if(path.size() > 2 && path[1] > path.back()){
        reverse(path.begin() + 1, path.end());
    }

    

    // 檔案輸出串流
    ofstream outFile(outputFilename);
    if(!outFile){
        cout << "Warning: Could not create output file " << outputFilename << endl;
    }

    // cout and outFile
    cout << "---------------- Result ----------------" << endl;
    cout << "Output file: " << outputFilename << endl;
    
    // 輸出距離
    cout << "distance: " << fixed << setprecision(3) << min_dist << endl;
    if(outFile) outFile << "distance: " << fixed << setprecision(3) << min_dist << endl;

    // 輸出路徑
    for(int id : path){
        cout << id << endl;           // 印在螢幕
        if(outFile) outFile << id << endl; // 寫入檔案
    }

    // 關閉檔案
    if(outFile){
        outFile.close();
        cout << "Saved to " << outputFilename << " successfully." << endl;
    }
}

int main(int argc, char* argv[]){
    string filename;
    string outputFilename = "ans_dp.txt"; // 預設

    // Command Line 輸入
    if(argc > 1){
        filename = argv[1];
        
        // 尋找輸入檔名中是否包含 "dt"
        size_t found = filename.find("dt"); //if找不到 回傳 string::npos
        if(found != string::npos){
            // 擷取 "dt1", "dt2" 等字串 (假設長度為 3)
            string dtName = filename.substr(found, 3);// 從 found 位置開始，往後抓 3 個字
            // 組合新檔名：ans_dt1_dp.txt
            outputFilename = "ans_" + dtName + "_dp.txt";
        }
    }else{
        cout << "Need enter file path (e.g., dataset/dt1/point.txt): ";
        cin >> filename;
    }

    // 1讀取
    if(!readInput(filename)){
        return 1;
    }

    // 檢查資料量
    if(N > 20){
        cout << "Warning: Too many cities (" << N << ") for DP" << endl;
        return 0;
    }

    // 2建表
    buildDistanceMatrix();

    // 3計算
    solveDP();

    // 4輸出
    printSolution(outputFilename);

    return 0;
}