//
// Created by andrew on 12/24/25.
//

#pragma once
#include <memory>
#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
class PageRank {
public:
    struct Node {
        std::vector<int> neighbors;
        int number = -1;
        double pageRank = -1;
        double pageRankNew = -1;
    };
    PageRank(const std::string& filename, int noThreads,double d,int maxIter) : noThreads(noThreads),d(d),maxIter(maxIter) {
        this->loadGraph(filename);
    }
    void calculatePageRank();
private:
    std::vector<Node> nodes;
    std::mutex nodesMutex;
    int noThreads;
    double d;
    int maxIter;
    double tol = 1e-6;
    std::tuple<int,int> graphInfo;
    std::vector<std::thread> threads;

    [[nodiscard]] int getGraphInfo(const std::string &filename,const std::string& keyword) const;
    void loadGraph(const std::string& filename);
    void loadGraphParallel(const std::string& filename,int start,int end);
    void calculatePageRankParallel(int start,int end);


};

