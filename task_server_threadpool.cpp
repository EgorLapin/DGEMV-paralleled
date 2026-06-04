#include <iostream>
#include <thread>
#include <queue>
#include <unordered_map>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <random>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <iomanip>
#include <vector>

template <typename T>
class TaskServer
{
public:
    void start(size_t num_threads = std::thread::hardware_concurrency())
    {
        if (!workers.empty())
            return;
        stopped = false;
        for (size_t i = 0; i < num_threads; ++i)
        {
            workers.emplace_back([this]()
                                 {
                while (true) {
                    std::packaged_task<T()> task;
                    {
                        std::unique_lock lock(mtx);
                        cv.wait(lock, [this] { return !tasks.empty() || stopped; });
                        if (stopped && tasks.empty()) break;
                        task = std::move(tasks.front());
                        tasks.pop();
                    }
                    task();
                } });
        }
    }

    void stop()
    {
        {
            std::lock_guard lock(mtx);
            stopped = true;
        }
        cv.notify_all();
        for (auto &worker : workers)
        {
            if (worker.joinable())
                worker.join();
        }
        workers.clear();
    }

    size_t add_task(std::packaged_task<T()> task)
    {
        std::lock_guard lock(mtx);
        size_t id = next_id++;
        auto fut = task.get_future();
        results.emplace(id, std::move(fut));
        tasks.push(std::move(task));
        cv.notify_one();
        return id;
    }

    T request_result(size_t id)
    {
        std::future<T> fut;
        {
            std::lock_guard lock(mtx);
            auto it = results.find(id);
            if (it == results.end())
                throw std::runtime_error("Такого id нету");
            fut = std::move(it->second);
            results.erase(it);
        }
        return fut.get();
    }

    ~TaskServer()
    {
        if (!workers.empty())
            stop();
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::packaged_task<T()>> tasks;
    std::unordered_map<size_t, std::future<T>> results;
    size_t next_id = 0;
    std::mutex mtx;
    std::condition_variable cv;
    bool stopped = false;
};

double random_double(double min, double max)
{
    static thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_real_distribution<double> dist(min, max);
    return dist(gen);
}

void client_sin(TaskServer<double> &server, int N, const std::string &filename)
{
    std::vector<size_t> ids;
    std::vector<double> args;
    for (int i = 0; i < N; ++i)
    {
        double arg = random_double(-10.0, 10.0);
        args.push_back(arg);
        auto task = std::packaged_task<double()>([arg]() -> double
                                                 { return std::sin(arg); });
        ids.push_back(server.add_task(std::move(task)));
    }

    std::ofstream fout(filename);
    fout << std::fixed << std::setprecision(10);
    for (int i = 0; i < N; ++i)
    {
        double res = server.request_result(ids[i]);
        fout << "sin " << args[i] << " " << res << "\n";
    }
}

void client_sqrt(TaskServer<double> &server, int N, const std::string &filename)
{
    std::vector<size_t> ids;
    std::vector<double> args;
    for (int i = 0; i < N; ++i)
    {
        double arg = random_double(0.0, 100.0);
        args.push_back(arg);
        auto task = std::packaged_task<double()>([arg]() -> double
                                                 { return std::sqrt(arg); });
        ids.push_back(server.add_task(std::move(task)));
    }

    std::ofstream fout(filename);
    fout << std::fixed << std::setprecision(10);
    for (int i = 0; i < N; ++i)
    {
        double res = server.request_result(ids[i]);
        fout << "sqrt " << args[i] << " " << res << "\n";
    }
}

void client_pow(TaskServer<double> &server, int N, const std::string &filename)
{
    std::vector<size_t> ids;
    std::vector<std::pair<double, double>> args;
    for (int i = 0; i < N; ++i)
    {
        double base = random_double(0.1, 5.0);
        double exp = random_double(0.1, 3.0);
        args.emplace_back(base, exp);
        auto task = std::packaged_task<double()>([base, exp]() -> double
                                                 { return std::pow(base, exp); });
        ids.push_back(server.add_task(std::move(task)));
    }

    std::ofstream fout(filename);
    fout << std::fixed << std::setprecision(10);
    for (int i = 0; i < N; ++i)
    {
        double res = server.request_result(ids[i]);
        fout << "pow " << args[i].first << " " << args[i].second << " " << res << "\n";
    }
}

void test_results(const std::string &filename)
{
    std::ifstream fin(filename);
    std::string line;
    int errors = 0;
    while (std::getline(fin, line))
    {
        std::istringstream iss(line);
        std::string func;
        iss >> func;
        if (func == "sin")
        {
            double arg, res;
            iss >> arg >> res;
            double expected = std::sin(arg);
            if (std::abs(res - expected) > 1e-8)
            {
                ++errors;
                std::cerr << "Ошибка в sin(" << arg << "): получилось " << res << " ожидалось " << expected << "\n";
            }
        }
        else if (func == "sqrt")
        {
            double arg, res;
            iss >> arg >> res;
            double expected = std::sqrt(arg);
            if (std::abs(res - expected) > 1e-8)
            {
                ++errors;
                std::cerr << "Ошибка в sqrt(" << arg << "): получилось " << res << " ожидалось " << expected << "\n";
            }
        }
        else if (func == "pow")
        {
            double base, exp, res;
            iss >> base >> exp >> res;
            double expected = std::pow(base, exp);
            if (std::abs(res - expected) > 1e-8)
            {
                ++errors;
                std::cerr << "Ошибка в pow(" << base << ", " << exp << "): получилось " << res << " ожидалось " << expected << "\n";
            }
        }
    }
    if (errors == 0)
        std::cout << "Всё верно " << filename << "\n";
    else
        std::cout << errors << " есть ошибки " << filename << "\n";
}

int main(int argc, char *argv[])
{
    int N = 100;
    if (argc > 1)
        N = std::stoi(argv[1]);
    if (N < 5 || N > 10000)
    {
        std::cerr << "N: от 5 до 10000\n";
        return 1;
    }

    TaskServer<double> server;
    server.start();

    std::jthread t1(client_sin, std::ref(server), N, "results_sin.txt");
    std::jthread t2(client_sqrt, std::ref(server), N, "results_sqrt.txt");
    std::jthread t3(client_pow, std::ref(server), N, "results_pow.txt");

    t1.join();
    t2.join();
    t3.join();
    server.stop();

    std::cout << "Проверка результатов:\n";
    test_results("results_sin.txt");
    test_results("results_sqrt.txt");
    test_results("results_pow.txt");

    return 0;
}