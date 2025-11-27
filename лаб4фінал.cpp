// Морозовська Юлія, К-24, варіант 7, компілятор MSVC

#include <iostream>
#include <vector>
#include <string>
#include <fstream>      
#include <sstream>      
#include <thread>        
#include <mutex>        
#include <chrono>        
#include <random>        
#include <iomanip>      
#include <stdexcept>    
#include <functional>   

using namespace std;

const long NUM_OPERATIONS = 1000000;

class ThreadSafeData 
{
private:
    int fields[3] = { 0, 0, 0 };

    mutable mutex m0;
    mutable mutex m1;
    mutable mutex m2;

    mutex& get_mutex(int index) const 
    {
        if (index == 0) return m0;
        if (index == 1) return m1;
        if (index == 2) return m2;
        throw out_of_range("Invalid field index");
    }

public:

    void set(int index, int value) 
    {
        mutex& m = get_mutex(index);
        lock_guard<mutex> lock(m);
        fields[index] = value;
    }

    int get(int index) const 
    {
        mutex& m = get_mutex(index);
        lock_guard<mutex> lock(m);
        return fields[index];
    }

    operator string() const 
    {
        scoped_lock lock(m0, m1, m2);

        stringstream ss;
        ss << "Field 0: " << fields[0]
            << ", Field 1: " << fields[1]
            << ", Field 2: " << fields[2];
        return ss.str();
    }
};


void generate_file(const string& filename, const vector<double>& weights, long num_operations) 
    {
    ofstream file(filename);
    if (!file) {
        cerr << "Error creating file " << filename << endl;
        return;
    }

    random_device rd;
    mt19937 gen(rd());
    discrete_distribution<int> dist(weights.begin(), weights.end());

    for (long i = 0; i < num_operations; ++i) 
    {
        int op = dist(gen);
        switch (op) {
        case 0: file << "read 0\n"; break;
        case 1: file << "write 0 1\n"; break;
        case 2: file << "read 1\n"; break;
        case 3: file << "write 1 1\n"; break;
        case 4: file << "read 2\n"; break;
        case 5: file << "write 2 1\n"; break;
        case 6: file << "string\n"; break;
        }
    }
}

vector<string> read_commands(const string& filename) 
{
    vector<string> commands;
    ifstream file(filename);
    string line;
    while (getline(file, line)) {
        if (!line.empty()) {
            commands.push_back(line);
        }
    }
    return commands;
}

void worker_thread_func(ThreadSafeData& data, const vector<string>& commands) 
{
    volatile int read_val;
    string string_val;

    for (const auto& cmd : commands) 
    {
        stringstream ss(cmd);
        string op;
        ss >> op;

        if (op == "read") 
        {
            int index;
            ss >> index;
            read_val = data.get(index);
        }
        else if (op == "write") 
        {
            int index, value;
            ss >> index >> value;
            data.set(index, value);
        }
        else if (op == "string") 
        {
            string_val = data;
        }
    }
}

double run_test(const string& scenario_name, int num_threads) 
{
    ThreadSafeData data;
    vector<thread> threads;

    vector<vector<string>> thread_commands(num_threads);
    for (int i = 0; i < num_threads; ++i) 
    {
        string filename = scenario_name + "_" + to_string(i + 1) + ".txt";
        thread_commands[i] = read_commands(filename);
    }

    auto start = chrono::high_resolution_clock::now();

    for (int i = 0; i < num_threads; ++i) 
    {
        threads.emplace_back(worker_thread_func, ref(data), ref(thread_commands[i]));
    }

    for (auto& t : threads) 
    {
        t.join();
    }

    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> ms = end - start;

    return ms.count();
}

int main() {
    cout << "Generating test files for " << NUM_OPERATIONS << " operations" << endl;

    vector<double> weights_optimized = { 5.0, 5.0, 30.0, 5.0, 24.0, 1.0, 30.0 };
    generate_file("optimized1.txt", weights_optimized, NUM_OPERATIONS);
    generate_file("optimized2.txt", weights_optimized, NUM_OPERATIONS);
    generate_file("optimized3.txt", weights_optimized, NUM_OPERATIONS);

    vector<double> weights_uniform = { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };
    generate_file("uniform1.txt", weights_uniform, NUM_OPERATIONS);
    generate_file("uniform2.txt", weights_uniform, NUM_OPERATIONS);
    generate_file("uniform3.txt", weights_uniform, NUM_OPERATIONS);

    vector<double> weights_pessimized = { 1.0, 0.0, 49.0, 49.0, 1.0, 0.0, 0.0 };
    generate_file("pessimized1.txt", weights_pessimized, NUM_OPERATIONS);
    generate_file("pessimized2.txt", weights_pessimized, NUM_OPERATIONS);
    generate_file("pessimized3.txt", weights_pessimized, NUM_OPERATIONS);

    cout << "Running benchmarks" << endl;

    double results[3][3];

    results[0][0] = run_test("optimized", 1);
    results[1][0] = run_test("uniform", 1);
    results[2][0] = run_test("pessimized", 1);

    results[0][1] = run_test("optimized", 2);
    results[1][1] = run_test("uniform", 2);
    results[2][1] = run_test("pessimized", 2);

    results[0][2] = run_test("optimized", 3);
    results[1][2] = run_test("uniform", 3);
    results[2][2] = run_test("pessimized", 3);

    cout << "\nResults (ms):\n";
    for (int t = 0; t < 3; ++t) 
    {
       cout << (t + 1) << " thread: \n"
            << "Optimized " << results[0][t] << "; \n" 
            << "Uniform " << results[1][t] << "; \n"
            << "Pessimized " << results[2][t] << endl;
    }
    return 0;
}