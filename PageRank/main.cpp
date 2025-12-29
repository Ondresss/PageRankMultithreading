#include <iostream>
#include "PageRank.h"
int main() {
    PageRank pageRank("../web-BerkStan.txt",4,0.85,10);
    pageRank.calculatePageRank();
    return 0;
}