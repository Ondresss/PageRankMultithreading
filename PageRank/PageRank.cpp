//
// Created by andrew on 12/24/25.
//

#include "PageRank.h"

#include <iostream>

int PageRank::getGraphInfo(const std::string &filename,const std::string& keyword) const {
    std::ifstream ifile(filename);
    if (!ifile.is_open()) {
        throw std::runtime_error("Cannot open file");
    }
    std::string line;
    while (std::getline(ifile, line)) {
        std::size_t pos = line.find(keyword);
        if (pos != std::string::npos) {
            pos += keyword.length();
            std::size_t end = line.find(' ', pos);
            std::string num = line.substr(pos, end - pos);
            int N = std::stoi(num);
            ifile.close();
            return N;
        }
    }
    ifile.close();
    throw std::runtime_error("Number of nodes wasn't specified");
}


void PageRank::loadGraph(const std::string &filename) {
    try {
        int noNodes = this->getGraphInfo(filename,"Nodes: ");
        int noEdges = this->getGraphInfo(filename,"Edges: ");
        this->graphInfo = std::make_tuple(noNodes,noEdges);
        std::cout << "Number of nodes and edges: " << std::get<0>(this->graphInfo) << ","  << std::get<1>(this->graphInfo) << std::endl;
        this->nodes.resize(std::get<0>(this->graphInfo)+1);

        int chunk = (noEdges + this->noThreads - 1) / this->noThreads;

        for (int i = 0; i < this->noThreads; ++i) {
            int start = i * chunk;
            int end = std::min(start + chunk, noEdges);
            this->threads.emplace_back(&PageRank::loadGraphParallel, this, filename,start, end);
        }

        for (int i = 0; i < this->noThreads; ++i) {
            this->threads[i].join();
        }

    }catch (std::exception &e) {
        std::cerr << e.what() << std::endl;
        std::exit(1);
    }
}

void PageRank::loadGraphParallel(const std::string& filename, int startEdge, int endEdge) {

    int currentEdge = 0;
    std::ifstream ifile(filename);
    if (!ifile.is_open()) {
        std::cerr << "Cannot open file\n";
        return;
    }

    std::string line;
    while (std::getline(ifile, line)) {
        if (line.empty() || line[0] == '#') continue;

        if (currentEdge < startEdge) { currentEdge++; continue; }
        if (currentEdge > endEdge) break;

        std::stringstream ss(line);
        int nodeFirst, nodeLast;
        std::string n;

        std::getline(ss, n, '\t');
        nodeFirst = std::stoi(n);

        std::getline(ss, n, '\t');
        nodeLast = std::stoi(n);

        Node neighborNode;
        neighborNode.number = nodeLast;
        neighborNode.pageRank = -1;
        neighborNode.pageRankNew = -1;

        Node currentNode;
        currentNode.number = nodeFirst;
        currentNode.pageRank = -1;
        currentNode.pageRankNew = -1;

        this->nodesMutex.lock();

        if (this->nodes.at(nodeLast).number == -1) {
            this->nodes.at(nodeLast) = neighborNode;
        }
        if (this->nodes.at(nodeFirst).number != -1) {
            this->nodes.at(nodeFirst).neighbors.push_back(nodeLast);
        } else {
            this->nodes.at(nodeFirst) = currentNode;
            this->nodes.at(nodeFirst).neighbors.push_back(nodeLast);
        }

        this->nodesMutex.unlock();

        currentEdge++;
    }
}

void PageRank::calculatePageRank() {
    const auto& [N, E] = this->graphInfo;

    // 1) inicializace
    for (auto &node : this->nodes) {
        node.pageRank = 1.0 / N;
        node.pageRankNew = 1.0 / N;
    }

    bool converged = false;
    int iter = 0;

    while (!converged && iter < this->maxIter) {
        iter++;

        int chunk = (N + this->noThreads - 1) / this->noThreads;
        this->threads.clear();

        for (int i = 0; i < this->noThreads; ++i) {
            int start = i * chunk;
            int end = std::min(start + chunk, N);
            this->threads.emplace_back(&PageRank::calculatePageRankParallel, this, start, end);
        }

        for (auto &t : this->threads) t.join();
        converged = true;
        for (int i = 0; i < N; i++) {
            if (std::abs(this->nodes[i].pageRankNew - this->nodes[i].pageRank) > tol) {
                converged = false;
            }
            this->nodes[i].pageRank = this->nodes[i].pageRankNew;
        }
    }
    std::cout << "PageRank ended after " << iter << " iterations." << std::endl;

    std::vector<std::pair<int, double>> prList;
    for (int i = 0; i < nodes.size(); i++) {
        prList.push_back({i, nodes[i].pageRank});
    }

    std::sort(prList.begin(), prList.end(),
              [](auto &a, auto &b){ return a.second > b.second; });

    std::cout << "Top 10 nodes with PageRank" << std::endl;
    for (int i = 0; i < 10 && i < prList.size(); i++) {
        std::cout << "Node " << prList[i].first << " PR = " << prList[i].second << std::endl;
    }


}



void PageRank::calculatePageRankParallel(int start, int end) {
    int N = std::get<0>(this->graphInfo);
    for (int i = start; i <= end; ++i) {
        this->nodes.at(i).pageRankNew = (1.0 - d) / N;
    }

    for (int i = start; i < end; ++i) {
        double share = (d * this->nodes.at(i).pageRank) / this->nodes.at(i).neighbors.size();

        for (int u : this->nodes.at(i).neighbors) {
            auto& node = this->nodes.at(u);
            std::lock_guard<std::mutex> guard(this->nodesMutex);
            node.pageRankNew+= share;
        }
    }

}

