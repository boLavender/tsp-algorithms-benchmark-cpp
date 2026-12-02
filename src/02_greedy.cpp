#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <limits> // numeric_limits
#include <iomanip> // setprecision

using namespace std;

struct City{
    int id;
    int x;
    int y;
};

// 計算城市之間距離
double calculate_distance(const City& c1, const City& c2){
    double dx = c1.x - c2.x;
    double dy = c1.y - c2.y;
    double d = sqrt(dx*dx + dy*dy);
    return d;
}

//貪婪 & 輸出
void tsp_greedy(const vector<City>& cities, const string& output_filename){
    int Size = cities.size();
    if(Size < 2){
        cout << "City count < 2, No path possible." << endl;
        return;
    }


    double final_min_distance = numeric_limits<double>::max();
    vector<int> final_best_path;

    // 嘗試每一個城市為起點(嘗試所有可能的起點)
    for(int start_index = 0; start_index < Size; start_index++){ // 0到N-1
        // 儲存城市狀態，已造訪的設為true
        vector<bool> city_isVisited(Size, false);  ///(初始為false)

        // 儲存找到的路徑
        vector<int> current_path;

        int current_index = start_index; // 設置 current_index 為 當前起點 start_index
        city_isVisited[current_index] = true; //當前城市設為已到達(true)
        current_path.push_back(current_index);

        double current_total_distance = 0.0;
        // 從 N-1 個城市開始選擇 (已選定第一個城市，剩下Size-1個)   ///
        for(int count = 0; count < Size-1; count++){  
            
            double min_dist = numeric_limits<double>::max(); ///
            int next_index = -1; // 用於儲存下一個最近城市的索引

            // 尋找下一個最近且尚未造訪的城市
            for(int i = 0; i < Size; i++){
                // 檢查: 尚未造訪=false, !false == true, 條件成立
                if(!city_isVisited[i]){
                    // 計算從當前城市到其他城市的距離
                    double dist = calculate_distance(cities[current_index], cities[i]);
                    
                    // 貪婪選擇：如果發現更近的距離，則更新
                    if(dist < min_dist){   //////
                        min_dist = dist;
                        next_index = i;
                    }
                }
            }
        
            // 更新路徑和距離
            if(next_index != -1){ // 找到下個最近點
                current_total_distance += min_dist;
                current_index = next_index; //更新 current 為 next_index
                city_isVisited[current_index] = true; //已造訪
                current_path.push_back(current_index);
            }else{//Size=1時，找不到第二個城市
                cerr << "Error: Cannot find the next city" << endl;
                return;
            }
        }

        // 路徑回到起點 (起點城市: cities[start_index])
        current_total_distance += calculate_distance(cities[current_index], cities[start_index]);


        // 求整體的最佳結果
        // 每種起點會有一種距離(current_total_distance)和路徑(current_path)，找到更小距離則更新 final_min_distance 和 final_best_path
        if(current_total_distance < final_min_distance){
            final_min_distance = current_total_distance;
            final_best_path = current_path; 
        }

    }

    
    

    // 輸出到檔案
    ofstream outFile(output_filename);
    if(!outFile.is_open()){
        cerr << "Error: Cannot open output file" << output_filename << endl;
        return;
    }

    // 寫入最短距離
    outFile << "distance: " << fixed << setprecision(3) << final_min_distance << endl;

    // 寫入最佳路徑
    for(int i = 0; i < final_best_path.size(); i++){
        // 使用索引取出 City ID
        int index = final_best_path[i];
        outFile << cities[index].id << endl;
    }
    
    outFile.close(); // 關檔
    //輸出訊息
    cout << "Greedy search completed." << endl;
    cout << "Total distance: " << final_min_distance << endl; 
    cout << "Result written to file: " << output_filename << endl; 
}



int main(int argc, char* argv[]){
    // 檢查參數數量
    if(argc != 3){
        cerr << "Example input: " << argv[0] << " <InputFile> <ouputFile>" << endl;
        return 1;
    }

    // 取得檔名
    string in_filename = argv[1];
    string out_filename = argv[2];

    // 開啟輸入檔案
    ifstream inFile(in_filename);
    if(!inFile.is_open()){
        cerr << "Error: Cannot open input file" << in_filename << endl;
        return 1;
    }
    // 讀取城市資訊
    vector<City> cities;
    int ID, x_input, y_input;
    while(inFile >> ID >> x_input >> y_input){
        City newCity;
        newCity.id = ID;
        newCity.x = x_input;
        newCity.y = y_input;

        cities.push_back(newCity);
    }
    inFile.close(); //關檔

    // 執行貪婪策略
    tsp_greedy(cities, out_filename);

    return 0;
}