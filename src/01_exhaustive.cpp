#include <iostream>
#include <fstream>
#include <string>
#include <vector> //
#include <cmath>
#include <limits> // numeric_limits
#include <algorithm> // next_permutation
#include <iomanip> // setprecision

using namespace std;

struct City{
    int id;
    int x;
    int y;
};

double calculate_distance(const City& c1, const City& c2){ // 求兩點距離
    double dx = c1.x - c2.x;
    double dy = c1.y - c2.y;
    double d = sqrt(dx*dx + dy*dy);
    return d;
}


void tsp_bruteforce(const vector<City>& cities, const string& out_filename){
    int Size = cities.size();
    if(Size < 2){
        cout << "city count < 2, No path." << endl;
        return;
    }

    //初始化索引向量      ///
    vector<int> current_path(Size);   //[0, 1, 2, ..., N-1] //目前路徑
    for(int i = 0; i < Size; i++){
        current_path[i] = i;

    }

    vector<int> best_path(Size); //存最佳路徑

    // 初始化最短距離為 double 的最大可能值(先設為大值，再隨著找到的更小值來取代)
    double min_distance = numeric_limits<double>::max(); //

    // 遍歷所有N!個組合
    do{
        double current_distance = 0.0;

        // 計算城市之間的距離
        for(int i = 0; i < Size; ++i){
            // 取得路徑中的當前城市和下一個城市      //
            const City& current_city = cities[current_path[i]];
            const City& next_city = cities[current_path[(i + 1) % Size]]; // % Size 處理繞回起點(最後i+1=(Size-1)+1=Size; Size%Size=0; 0為起點)  ////
            
            current_distance = current_distance + calculate_distance(current_city, next_city);
        }

        // 檢查是否為最短路徑
        if(current_distance < min_distance){
            min_distance = current_distance;
            best_path = current_path; // 將當前最佳路徑的索引儲存進best_path(向量)
        }

    }while(next_permutation(current_path.begin(), current_path.end()));  // 當還有下一種排列時繼續，否則跳出迴圈  ////<algorithm>


    //輸出
    //開啟檔案
    ofstream outFile(out_filename);
    if(!outFile.is_open()){
        cerr << "Error: Cannot open output file " << out_filename << endl;
        return;
    }

    // 寫入最短距離、最佳路徑
    outFile << "distance: " << fixed << setprecision(3) << min_distance << endl;
    for(int i = 0; i < Size; i++){
        int index = best_path[i];
        outFile << cities[index].id << endl;
    }

    // outFile << cities[best_path_indices[0]].id << std::endl; 
    outFile.close();
    //
    cout << "min distance: " << min_distance << endl;
    cout << "write to file: " << out_filename << endl;
}




int main(int argc, char* argv[]){ //argc: Argument Count(參數數)  argv: Argument Vector(儲存所有參數)
    //check 參數數量
    if(argc != 3){
        cerr << "Example input: " << argv[0] << " <inputFile> <outputFile>" << endl;
        return 1;
    }
    //存取檔名，開啟檔案
    string in_filename = argv[1];
    string out_filename = argv[2];

    ifstream inFile(in_filename);
    if(!inFile.is_open()){//check
        cerr << "Error: Cannot open input file" << in_filename << endl;
        return 1;
    }else{
        cout << "open input file " << in_filename << endl;
    }

    // 讀取檔案中城市的 ID 及座標
    int id_in, x_in, y_in;
    vector<City> cities;
    while(inFile >> id_in >> x_in >> y_in){
        City newCity;
        newCity.id = id_in;
        newCity.x = x_in;
        newCity.y = y_in;

        cities.push_back(newCity); // 推入存放City的 vector cities 中
    }

    inFile.close(); //關閉檔案

    //暴力搜尋
    tsp_bruteforce(cities, out_filename); // City向量, 輸出檔案名


    return 0;
}